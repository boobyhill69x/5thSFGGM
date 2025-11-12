// EngineComponent.c
// Aircraft engine/propulsion system component

enum EngineType
{
	TURBOFAN, // Modern jet engine (commercial and military)
	TURBOJET, // Pure jet engine
	TURBOPROP, // Propeller with turbine
	RAMJET, // High-speed engine
	ROCKET, // Rocket propulsion
	HYBRID // Multiple propulsion systems
}

class EngineComponent : ScriptComponent
{
	// Configuration
	[Attribute("0", UIWidgets.ComboBox, "Engine type", "", ParamEnumArray.FromEnum(EngineType))]
	protected EngineType m_eType;

	[Attribute("150000", UIWidgets.EditBox, "Maximum thrust in Newtons")]
	protected float m_fMaxThrust;

	[Attribute("50000", UIWidgets.EditBox, "Military power thrust in Newtons")]
	protected float m_fMilitaryThrust;

	[Attribute("30000", UIWidgets.EditBox, "Idle thrust in Newtons")]
	protected float m_fIdleThrust;

	[Attribute("1", UIWidgets.CheckBox, "Has afterburner")]
	protected bool m_bHasAfterburner;

	[Attribute("2.0", UIWidgets.EditBox, "Spool up time in seconds")]
	protected float m_fSpoolUpTime;

	[Attribute("1.5", UIWidgets.EditBox, "Spool down time in seconds")]
	protected float m_fSpoolDownTime;

	[Attribute("12000", UIWidgets.EditBox, "Optimal altitude in meters")]
	protected float m_fOptimalAltitude;

	[Attribute("0.8", UIWidgets.EditBox, "Thrust efficiency at optimal altitude")]
	protected float m_fOptimalEfficiency;

	[Attribute("900", UIWidgets.EditBox, "Fuel consumption rate kg/hour at max thrust")]
	protected float m_fFuelConsumptionMax;

	[Attribute("1", UIWidgets.CheckBox, "Enable thrust reversers")]
	protected bool m_bHasThrustReversers;

	// State
	protected float m_fCurrentThrottle; // 0 to 1 (0-1 = normal, >1 = afterburner if available)
	protected float m_fTargetThrottle;
	protected float m_fActualThrust; // Current thrust output in Newtons
	protected float m_fEngineRPM; // Engine RPM percentage (0-100)
	protected float m_fFuelConsumption; // Current fuel consumption kg/hour
	protected bool m_bAfterburnerActive;
	protected bool m_bThrustReversersActive;
	protected float m_fEngineTemperature; // Engine temperature (0-1 normalized)

	//------------------------------------------------------------------------------------------------
	void EngineComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_fCurrentThrottle = 0;
		m_fTargetThrottle = 0;
		m_fActualThrust = 0;
		m_fEngineRPM = 0;
		m_fFuelConsumption = 0;
		m_bAfterburnerActive = false;
		m_bThrustReversersActive = false;
		m_fEngineTemperature = 0;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Set engine to idle
		m_fCurrentThrottle = 0.1;
		m_fTargetThrottle = 0.1;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		// Update throttle response
		UpdateThrottle(timeSlice);

		// Update engine temperature
		UpdateEngineTemperature(timeSlice);

		// Update RPM
		UpdateRPM();
	}

	//------------------------------------------------------------------------------------------------
	void UpdateThrottle(float timeSlice)
	{
		// Calculate spool rate based on direction
		float spoolRate;
		if (m_fTargetThrottle > m_fCurrentThrottle)
		{
			spoolRate = 1.0 / m_fSpoolUpTime;
		}
		else
		{
			spoolRate = 1.0 / m_fSpoolDownTime;
		}

		float throttleDelta = spoolRate * timeSlice;

		// Move current throttle towards target
		if (Math.AbsFloat(m_fTargetThrottle - m_fCurrentThrottle) < throttleDelta)
		{
			m_fCurrentThrottle = m_fTargetThrottle;
		}
		else if (m_fTargetThrottle > m_fCurrentThrottle)
		{
			m_fCurrentThrottle += throttleDelta;
		}
		else
		{
			m_fCurrentThrottle -= throttleDelta;
		}

		// Check for afterburner activation
		if (m_bHasAfterburner && m_fCurrentThrottle > 1.0)
		{
			m_bAfterburnerActive = true;
		}
		else
		{
			m_bAfterburnerActive = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	void UpdateEngineTemperature(float timeSlice)
	{
		// Temperature increases with throttle
		float targetTemp = m_fCurrentThrottle * 0.7;

		if (m_bAfterburnerActive)
			targetTemp = 1.0;

		// Temperature changes slowly
		float tempChangeRate = 0.1; // Per second

		if (Math.AbsFloat(targetTemp - m_fEngineTemperature) < tempChangeRate * timeSlice)
		{
			m_fEngineTemperature = targetTemp;
		}
		else if (targetTemp > m_fEngineTemperature)
		{
			m_fEngineTemperature += tempChangeRate * timeSlice;
		}
		else
		{
			m_fEngineTemperature -= tempChangeRate * timeSlice;
		}

		m_fEngineTemperature = Math.Clamp(m_fEngineTemperature, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	void UpdateRPM()
	{
		// RPM is roughly proportional to throttle
		// Idle: 30%, Max: 100%
		m_fEngineRPM = 30 + (m_fCurrentThrottle * 70);

		if (m_bAfterburnerActive)
			m_fEngineRPM = 110; // Overrev with afterburner
	}

	//------------------------------------------------------------------------------------------------
	float GetThrust(float throttleInput, float airspeed, float altitude)
	{
		// Set target throttle
		SetThrottle(throttleInput);

		// Base thrust from throttle
		float baseThrust;

		if (m_bThrustReversersActive)
		{
			// Thrust reversers provide negative thrust
			baseThrust = -m_fMilitaryThrust * 0.5 * m_fCurrentThrottle;
		}
		else if (m_bAfterburnerActive)
		{
			// Afterburner provides thrust between military and max
			float afterburnerFraction = (m_fCurrentThrottle - 1.0) * 2.0; // 0 to 2 range
			baseThrust = m_fMilitaryThrust + ((m_fMaxThrust - m_fMilitaryThrust) * afterburnerFraction);
		}
		else if (m_fCurrentThrottle < 0.1)
		{
			// Idle thrust
			baseThrust = m_fIdleThrust;
		}
		else
		{
			// Normal throttle range (0.1 to 1.0)
			float normalizedThrottle = (m_fCurrentThrottle - 0.1) / 0.9;
			baseThrust = m_fIdleThrust + ((m_fMilitaryThrust - m_fIdleThrust) * normalizedThrottle);
		}

		// Apply altitude effects
		float altitudeFactor = CalculateAltitudeEffect(altitude);

		// Apply airspeed effects (for turbofan/turbojet)
		float airspeedFactor = CalculateAirspeedEffect(airspeed);

		// Calculate actual thrust
		m_fActualThrust = baseThrust * altitudeFactor * airspeedFactor;

		// Calculate fuel consumption
		CalculateFuelConsumption();

		return m_fActualThrust;
	}

	//------------------------------------------------------------------------------------------------
	float CalculateAltitudeEffect(float altitude)
	{
		// Thrust decreases with altitude due to air density
		// Peak efficiency at optimal altitude

		if (m_eType == EngineType.ROCKET)
		{
			// Rockets perform better at high altitude (no air resistance)
			return 1.0 + (altitude / 50000.0) * 0.2;
		}
		else if (m_eType == EngineType.RAMJET)
		{
			// Ramjets need high altitude and speed
			if (altitude < 10000)
				return 0.3; // Poor low-altitude performance
			else
				return Math.Min(1.2, 0.3 + (altitude / 20000.0) * 0.9);
		}

		// For turbofan/turbojet/turboprop
		float altitudeDifference = Math.AbsFloat(altitude - m_fOptimalAltitude);
		float altitudeFactor = 1.0 - (altitudeDifference / m_fOptimalAltitude) * (1.0 - m_fOptimalEfficiency);

		// Sea level gives reasonable thrust
		if (altitude < 1000)
			altitudeFactor = Math.Max(altitudeFactor, 0.9);

		// Very high altitude significantly reduces thrust
		if (altitude > 15000)
		{
			float highAltPenalty = (altitude - 15000) / 15000;
			altitudeFactor *= (1.0 - highAltPenalty * 0.5);
		}

		return Math.Clamp(altitudeFactor, 0.1, 1.2);
	}

	//------------------------------------------------------------------------------------------------
	float CalculateAirspeedEffect(float airspeed)
	{
		// Convert m/s to knots for easier calculation (1 m/s ≈ 1.944 knots)
		float airspeedKnots = airspeed * 1.944;

		switch (m_eType)
		{
			case EngineType.TURBOFAN:
				// Turbofans are efficient at subsonic speeds
				if (airspeedKnots < 300)
					return 1.0;
				else if (airspeedKnots < 500)
					return 1.0 - ((airspeedKnots - 300) / 200) * 0.15; // Slight decrease
				else
					return 0.85;

			case EngineType.TURBOJET:
				// Turbojets perform better at high speed
				if (airspeedKnots < 200)
					return 0.8;
				else if (airspeedKnots < 600)
					return 0.8 + ((airspeedKnots - 200) / 400) * 0.3;
				else
					return 1.1;

			case EngineType.TURBOPROP:
				// Turboprops are best at low speeds
				if (airspeedKnots < 250)
					return 1.0;
				else
					return 1.0 - ((airspeedKnots - 250) / 250) * 0.4;

			case EngineType.RAMJET:
				// Ramjets need very high speed
				if (airspeedKnots < 500)
					return 0.1; // Can't operate
				else if (airspeedKnots < 1000)
					return ((airspeedKnots - 500) / 500) * 0.9;
				else
					return Math.Min(1.5, 0.9 + ((airspeedKnots - 1000) / 1000) * 0.6);

			case EngineType.ROCKET:
				// Rockets are unaffected by airspeed
				return 1.0;
		}

		return 1.0;
	}

	//------------------------------------------------------------------------------------------------
	void CalculateFuelConsumption()
	{
		// Fuel consumption scales with thrust output
		float thrustRatio = m_fActualThrust / m_fMaxThrust;

		if (m_bAfterburnerActive)
		{
			// Afterburner consumes significantly more fuel
			m_fFuelConsumption = m_fFuelConsumptionMax * thrustRatio * 2.5;
		}
		else
		{
			m_fFuelConsumption = m_fFuelConsumptionMax * thrustRatio;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Control methods
	void SetThrottle(float throttle)
	{
		if (m_bHasAfterburner)
		{
			// Allow throttle > 1 for afterburner
			m_fTargetThrottle = Math.Clamp(throttle, 0, 1.5);
		}
		else
		{
			m_fTargetThrottle = Math.Clamp(throttle, 0, 1.0);
		}
	}

	//------------------------------------------------------------------------------------------------
	void IncreaseThrottle(float amount)
	{
		SetThrottle(m_fTargetThrottle + amount);
	}

	//------------------------------------------------------------------------------------------------
	void DecreaseThrottle(float amount)
	{
		SetThrottle(m_fTargetThrottle - amount);
	}

	//------------------------------------------------------------------------------------------------
	void ActivateAfterburner()
	{
		if (m_bHasAfterburner)
		{
			m_fTargetThrottle = 1.5;
		}
	}

	//------------------------------------------------------------------------------------------------
	void DeactivateAfterburner()
	{
		if (m_fTargetThrottle > 1.0)
		{
			m_fTargetThrottle = 1.0;
		}
	}

	//------------------------------------------------------------------------------------------------
	void ToggleThrustReversers()
	{
		if (m_bHasThrustReversers)
		{
			m_bThrustReversersActive = !m_bThrustReversersActive;
		}
	}

	//------------------------------------------------------------------------------------------------
	void SetThrustReversers(bool active)
	{
		if (m_bHasThrustReversers)
		{
			m_bThrustReversersActive = active;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Getters
	float GetCurrentThrottle() { return m_fCurrentThrottle; }
	float GetTargetThrottle() { return m_fTargetThrottle; }
	float GetActualThrust() { return m_fActualThrust; }
	float GetEngineRPM() { return m_fEngineRPM; }
	float GetFuelConsumption() { return m_fFuelConsumption; }
	float GetEngineTemperature() { return m_fEngineTemperature; }
	bool IsAfterburnerActive() { return m_bAfterburnerActive; }
	bool AreThrustReversersActive() { return m_bThrustReversersActive; }
	bool HasAfterburner() { return m_bHasAfterburner; }
	bool HasThrustReversers() { return m_bHasThrustReversers; }
	EngineType GetEngineType() { return m_eType; }
	float GetMaxThrust() { return m_fMaxThrust; }

	//------------------------------------------------------------------------------------------------
	// Setters
	void SetMaxThrust(float thrust) { m_fMaxThrust = Math.Max(0, thrust); }
	void SetMilitaryThrust(float thrust) { m_fMilitaryThrust = Math.Max(0, thrust); }
	void SetOptimalAltitude(float altitude) { m_fOptimalAltitude = altitude; }
}
