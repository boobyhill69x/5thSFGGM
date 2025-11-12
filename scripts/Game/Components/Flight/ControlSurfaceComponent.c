// ControlSurfaceComponent.c
// Individual control surface component for ailerons, elevators, rudders

enum ControlSurfaceType
{
	AILERON_LEFT,
	AILERON_RIGHT,
	ELEVATOR_LEFT,
	ELEVATOR_RIGHT,
	RUDDER,
	CANARD_LEFT,
	CANARD_RIGHT,
	ELEVON_LEFT,
	ELEVON_RIGHT
}

class ControlSurfaceComponent : ScriptComponent
{
	// Configuration
	[Attribute("0", UIWidgets.ComboBox, "Control surface type", "", ParamEnumArray.FromEnum(ControlSurfaceType))]
	protected ControlSurfaceType m_eType;

	[Attribute("25", UIWidgets.EditBox, "Maximum deflection angle in degrees")]
	protected float m_fMaxDeflection;

	[Attribute("45", UIWidgets.EditBox, "Deflection rate in degrees per second")]
	protected float m_fDeflectionRate;

	[Attribute("1.0", UIWidgets.EditBox, "Surface area in m²")]
	protected float m_fArea;

	[Attribute("1.0", UIWidgets.EditBox, "Effectiveness coefficient (0-1)")]
	protected float m_fEffectiveness;

	[Attribute("0 0 0", UIWidgets.EditBox, "Position relative to center of mass")]
	protected vector m_vPosition;

	[Attribute("5.0", UIWidgets.EditBox, "Moment arm length in meters")]
	protected float m_fMomentArm;

	// State
	protected float m_fCurrentDeflection; // Current deflection angle in degrees
	protected float m_fTargetDeflection; // Target deflection angle in degrees

	// Calculated forces
	protected vector m_vForce;
	protected vector m_vTorque;

	//------------------------------------------------------------------------------------------------
	void ControlSurfaceComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_fCurrentDeflection = 0;
		m_fTargetDeflection = 0;
		m_vForce = vector.Zero;
		m_vTorque = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Initialize based on type
		InitializeSurfaceDefaults();
	}

	//------------------------------------------------------------------------------------------------
	void InitializeSurfaceDefaults()
	{
		// Set default parameters based on surface type
		switch (m_eType)
		{
			case ControlSurfaceType.AILERON_LEFT:
			case ControlSurfaceType.AILERON_RIGHT:
				if (m_fMaxDeflection == 25)
					m_fMaxDeflection = 25;
				if (m_fDeflectionRate == 45)
					m_fDeflectionRate = 60;
				break;

			case ControlSurfaceType.ELEVATOR_LEFT:
			case ControlSurfaceType.ELEVATOR_RIGHT:
				if (m_fMaxDeflection == 25)
					m_fMaxDeflection = 30;
				if (m_fDeflectionRate == 45)
					m_fDeflectionRate = 50;
				break;

			case ControlSurfaceType.RUDDER:
				if (m_fMaxDeflection == 25)
					m_fMaxDeflection = 30;
				if (m_fDeflectionRate == 45)
					m_fDeflectionRate = 40;
				break;

			case ControlSurfaceType.CANARD_LEFT:
			case ControlSurfaceType.CANARD_RIGHT:
				if (m_fMaxDeflection == 25)
					m_fMaxDeflection = 35;
				if (m_fDeflectionRate == 45)
					m_fDeflectionRate = 70;
				break;

			case ControlSurfaceType.ELEVON_LEFT:
			case ControlSurfaceType.ELEVON_RIGHT:
				if (m_fMaxDeflection == 25)
					m_fMaxDeflection = 30;
				if (m_fDeflectionRate == 45)
					m_fDeflectionRate = 55;
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Update(float timeSlice, float pitchInput, float rollInput, float yawInput)
	{
		// Calculate target deflection based on control inputs and surface type
		CalculateTargetDeflection(pitchInput, rollInput, yawInput);

		// Smoothly move current deflection towards target
		float deflectionDelta = m_fDeflectionRate * timeSlice;

		if (Math.AbsFloat(m_fTargetDeflection - m_fCurrentDeflection) < deflectionDelta)
		{
			m_fCurrentDeflection = m_fTargetDeflection;
		}
		else if (m_fTargetDeflection > m_fCurrentDeflection)
		{
			m_fCurrentDeflection += deflectionDelta;
		}
		else
		{
			m_fCurrentDeflection -= deflectionDelta;
		}

		// Clamp to max deflection
		m_fCurrentDeflection = Math.Clamp(m_fCurrentDeflection, -m_fMaxDeflection, m_fMaxDeflection);
	}

	//------------------------------------------------------------------------------------------------
	void CalculateTargetDeflection(float pitchInput, float rollInput, float yawInput)
	{
		switch (m_eType)
		{
			case ControlSurfaceType.AILERON_LEFT:
				// Left aileron: positive roll input = deflect up (negative deflection)
				m_fTargetDeflection = -rollInput * m_fMaxDeflection;
				break;

			case ControlSurfaceType.AILERON_RIGHT:
				// Right aileron: positive roll input = deflect down (positive deflection)
				m_fTargetDeflection = rollInput * m_fMaxDeflection;
				break;

			case ControlSurfaceType.ELEVATOR_LEFT:
			case ControlSurfaceType.ELEVATOR_RIGHT:
				// Elevators: positive pitch input = deflect down (nose up)
				m_fTargetDeflection = -pitchInput * m_fMaxDeflection;
				break;

			case ControlSurfaceType.RUDDER:
				// Rudder: positive yaw input = deflect right
				m_fTargetDeflection = yawInput * m_fMaxDeflection;
				break;

			case ControlSurfaceType.CANARD_LEFT:
			case ControlSurfaceType.CANARD_RIGHT:
				// Canards: same as elevators but opposite direction
				m_fTargetDeflection = pitchInput * m_fMaxDeflection;
				break;

			case ControlSurfaceType.ELEVON_LEFT:
				// Elevons combine pitch and roll
				m_fTargetDeflection = (-pitchInput - rollInput) * m_fMaxDeflection * 0.5;
				break;

			case ControlSurfaceType.ELEVON_RIGHT:
				// Elevons combine pitch and roll
				m_fTargetDeflection = (-pitchInput + rollInput) * m_fMaxDeflection * 0.5;
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	void CalculateForces(float airspeed, float dynamicPressure)
	{
		if (airspeed < 0.1 || m_fCurrentDeflection == 0)
		{
			m_vForce = vector.Zero;
			return;
		}

		// Force generated by control surface: F = q * S * CL
		// CL for control surface ≈ 2π * deflection (in radians)
		float deflectionRad = m_fCurrentDeflection * Math.DEG2RAD;
		float liftCoeff = 2 * Math.PI * deflectionRad * m_fEffectiveness;

		float forceMagnitude = dynamicPressure * m_fArea * liftCoeff;

		// Force direction depends on surface type and deflection
		m_vForce = GetForceDirection() * forceMagnitude;
	}

	//------------------------------------------------------------------------------------------------
	vector GetForceDirection()
	{
		// Simplified force direction based on surface type
		switch (m_eType)
		{
			case ControlSurfaceType.AILERON_LEFT:
			case ControlSurfaceType.AILERON_RIGHT:
				return Vector(0, 1, 0); // Vertical force

			case ControlSurfaceType.ELEVATOR_LEFT:
			case ControlSurfaceType.ELEVATOR_RIGHT:
			case ControlSurfaceType.CANARD_LEFT:
			case ControlSurfaceType.CANARD_RIGHT:
			case ControlSurfaceType.ELEVON_LEFT:
			case ControlSurfaceType.ELEVON_RIGHT:
				return Vector(0, 1, 0); // Vertical force

			case ControlSurfaceType.RUDDER:
				return Vector(1, 0, 0); // Lateral force
		}

		return Vector(0, 1, 0);
	}

	//------------------------------------------------------------------------------------------------
	vector GetTorque(float airspeed, float airDensity)
	{
		if (airspeed < 0.1)
		{
			m_vTorque = vector.Zero;
			return m_vTorque;
		}

		// Calculate dynamic pressure
		float dynamicPressure = 0.5 * airDensity * airspeed * airspeed;

		// Calculate forces
		CalculateForces(airspeed, dynamicPressure);

		// Torque = Force * Moment Arm
		// Direction depends on surface type
		switch (m_eType)
		{
			case ControlSurfaceType.AILERON_LEFT:
				// Generates roll torque (around X-axis)
				m_vTorque = Vector(m_vForce[1] * m_fMomentArm, 0, 0);
				break;

			case ControlSurfaceType.AILERON_RIGHT:
				// Generates roll torque (around X-axis)
				m_vTorque = Vector(-m_vForce[1] * m_fMomentArm, 0, 0);
				break;

			case ControlSurfaceType.ELEVATOR_LEFT:
			case ControlSurfaceType.ELEVATOR_RIGHT:
				// Generates pitch torque (around Y-axis)
				m_vTorque = Vector(0, m_vForce[1] * m_fMomentArm, 0);
				break;

			case ControlSurfaceType.RUDDER:
				// Generates yaw torque (around Z-axis)
				m_vTorque = Vector(0, 0, m_vForce[0] * m_fMomentArm);
				break;

			case ControlSurfaceType.CANARD_LEFT:
			case ControlSurfaceType.CANARD_RIGHT:
				// Generates pitch torque (around Y-axis) - opposite to elevator
				m_vTorque = Vector(0, -m_vForce[1] * m_fMomentArm, 0);
				break;

			case ControlSurfaceType.ELEVON_LEFT:
				// Generates both pitch and roll torque
				float pitchTorque = m_vForce[1] * m_fMomentArm * 0.5;
				float rollTorque = m_vForce[1] * m_fMomentArm * 0.5;
				m_vTorque = Vector(rollTorque, pitchTorque, 0);
				break;

			case ControlSurfaceType.ELEVON_RIGHT:
				// Generates both pitch and roll torque
				float pitchTorque2 = m_vForce[1] * m_fMomentArm * 0.5;
				float rollTorque2 = -m_vForce[1] * m_fMomentArm * 0.5;
				m_vTorque = Vector(rollTorque2, pitchTorque2, 0);
				break;
		}

		return m_vTorque;
	}

	//------------------------------------------------------------------------------------------------
	// Getters
	float GetCurrentDeflection() { return m_fCurrentDeflection; }
	float GetTargetDeflection() { return m_fTargetDeflection; }
	ControlSurfaceType GetSurfaceType() { return m_eType; }
	vector GetForce() { return m_vForce; }
	vector GetTorqueValue() { return m_vTorque; }
	float GetEffectiveness() { return m_fEffectiveness; }

	//------------------------------------------------------------------------------------------------
	// Setters
	void SetEffectiveness(float effectiveness) { m_fEffectiveness = Math.Clamp(effectiveness, 0, 1); }
	void SetMaxDeflection(float maxDeflection) { m_fMaxDeflection = maxDeflection; }
	void SetDeflectionRate(float rate) { m_fDeflectionRate = rate; }

	//------------------------------------------------------------------------------------------------
	// Direct control for testing or advanced uses
	void SetDeflection(float deflection)
	{
		m_fTargetDeflection = Math.Clamp(deflection, -m_fMaxDeflection, m_fMaxDeflection);
		m_fCurrentDeflection = m_fTargetDeflection;
	}
}
