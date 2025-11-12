// ThrustVectoringComponent.c
// F-35 style thrust vectoring system with VTOL capability

enum ThrustVectoringMode
{
	DISABLED,
	FLIGHT_MODE, // Standard flight with limited vectoring
	VTOL_MODE, // Vertical takeoff and landing mode
	TRANSITION_MODE // Transitioning between modes
}

enum NozzleType
{
	SINGLE_NOZZLE, // F-35B style single rotating nozzle
	DUAL_NOZZLE, // Twin engine with vectoring
	THREE_BEARING_SWIVEL // Advanced 3BSD nozzle
}

class ThrustVectoringComponent : ScriptComponent
{
	// Configuration
	[Attribute("1", UIWidgets.ComboBox, "Nozzle type", "", ParamEnumArray.FromEnum(NozzleType))]
	protected NozzleType m_eNozzleType;

	[Attribute("95", UIWidgets.EditBox, "Maximum pitch deflection in degrees (for VTOL)")]
	protected float m_fMaxPitchDeflection;

	[Attribute("20", UIWidgets.EditBox, "Maximum yaw deflection in degrees")]
	protected float m_fMaxYawDeflection;

	[Attribute("30", UIWidgets.EditBox, "Deflection rate in degrees per second")]
	protected float m_fDeflectionRate;

	[Attribute("1", UIWidgets.CheckBox, "Enable VTOL capability")]
	protected bool m_bVTOLCapable;

	[Attribute("80", UIWidgets.EditBox, "VTOL transition speed in km/h")]
	protected float m_fVTOLTransitionSpeed;

	[Attribute("0.8", UIWidgets.EditBox, "Thrust efficiency when vectored (0-1)")]
	protected float m_fVectoringEfficiency;

	[Attribute("0 0 0", UIWidgets.EditBox, "Nozzle position relative to center of mass")]
	protected vector m_vNozzlePosition;

	// State
	protected ThrustVectoringMode m_eCurrentMode;
	protected float m_fCurrentPitchAngle; // Current nozzle pitch angle (0 = aft, 90 = down)
	protected float m_fCurrentYawAngle; // Current nozzle yaw angle
	protected float m_fTargetPitchAngle;
	protected float m_fTargetYawAngle;
	protected float m_fTransitionProgress; // 0 to 1 for mode transitions

	// VTOL specific
	protected bool m_bVTOLModeActive;
	protected float m_fLiftFanThrust; // For F-35B style lift fan

	//------------------------------------------------------------------------------------------------
	void ThrustVectoringComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_eCurrentMode = ThrustVectoringMode.FLIGHT_MODE;
		m_fCurrentPitchAngle = 0;
		m_fCurrentYawAngle = 0;
		m_fTargetPitchAngle = 0;
		m_fTargetYawAngle = 0;
		m_fTransitionProgress = 0;
		m_bVTOLModeActive = false;
		m_fLiftFanThrust = 0;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Initialize based on nozzle type
		ConfigureNozzleDefaults();
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureNozzleDefaults()
	{
		switch (m_eNozzleType)
		{
			case NozzleType.SINGLE_NOZZLE:
				// F-35B configuration
				m_fMaxPitchDeflection = 95; // Can rotate almost vertical
				m_fMaxYawDeflection = 20;
				m_fDeflectionRate = 30;
				m_bVTOLCapable = true;
				m_fVectoringEfficiency = 0.85;
				break;

			case NozzleType.DUAL_NOZZLE:
				// Twin engine fighter
				m_fMaxPitchDeflection = 25;
				m_fMaxYawDeflection = 25;
				m_fDeflectionRate = 40;
				m_bVTOLCapable = false;
				m_fVectoringEfficiency = 0.9;
				break;

			case NozzleType.THREE_BEARING_SWIVEL:
				// Advanced thrust vectoring
				m_fMaxPitchDeflection = 30;
				m_fMaxYawDeflection = 30;
				m_fDeflectionRate = 50;
				m_bVTOLCapable = false;
				m_fVectoringEfficiency = 0.95;
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		// Update thrust vectoring angles
		UpdateVectoringAngles(timeSlice);

		// Handle mode transitions
		UpdateModeTransition(timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	void UpdateVectoringAngles(float timeSlice)
	{
		// Smoothly move current angles towards target angles
		float pitchDelta = m_fDeflectionRate * timeSlice;
		float yawDelta = m_fDeflectionRate * timeSlice;

		// Update pitch angle
		if (Math.AbsFloat(m_fTargetPitchAngle - m_fCurrentPitchAngle) < pitchDelta)
		{
			m_fCurrentPitchAngle = m_fTargetPitchAngle;
		}
		else if (m_fTargetPitchAngle > m_fCurrentPitchAngle)
		{
			m_fCurrentPitchAngle += pitchDelta;
		}
		else
		{
			m_fCurrentPitchAngle -= pitchDelta;
		}

		// Update yaw angle
		if (Math.AbsFloat(m_fTargetYawAngle - m_fCurrentYawAngle) < yawDelta)
		{
			m_fCurrentYawAngle = m_fTargetYawAngle;
		}
		else if (m_fTargetYawAngle > m_fCurrentYawAngle)
		{
			m_fCurrentYawAngle += yawDelta;
		}
		else
		{
			m_fCurrentYawAngle -= yawDelta;
		}

		// Clamp angles based on current mode
		ClampAngles();
	}

	//------------------------------------------------------------------------------------------------
	void ClampAngles()
	{
		if (m_eCurrentMode == ThrustVectoringMode.VTOL_MODE || m_eCurrentMode == ThrustVectoringMode.TRANSITION_MODE)
		{
			// VTOL mode allows full deflection
			m_fCurrentPitchAngle = Math.Clamp(m_fCurrentPitchAngle, 0, m_fMaxPitchDeflection);
		}
		else
		{
			// Flight mode has limited deflection
			float flightModeLimit = Math.Min(m_fMaxPitchDeflection, 25);
			m_fCurrentPitchAngle = Math.Clamp(m_fCurrentPitchAngle, -flightModeLimit, flightModeLimit);
		}

		m_fCurrentYawAngle = Math.Clamp(m_fCurrentYawAngle, -m_fMaxYawDeflection, m_fMaxYawDeflection);
	}

	//------------------------------------------------------------------------------------------------
	void UpdateModeTransition(float timeSlice)
	{
		if (m_eCurrentMode == ThrustVectoringMode.TRANSITION_MODE)
		{
			// Progress the transition
			m_fTransitionProgress += timeSlice / 2.0; // 2 second transition

			if (m_fTransitionProgress >= 1.0)
			{
				// Transition complete
				m_fTransitionProgress = 1.0;

				if (m_bVTOLModeActive)
					m_eCurrentMode = ThrustVectoringMode.VTOL_MODE;
				else
					m_eCurrentMode = ThrustVectoringMode.FLIGHT_MODE;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void SetFlightInputs(float pitchInput, float yawInput)
	{
		if (m_eCurrentMode == ThrustVectoringMode.DISABLED)
			return;

		if (m_eCurrentMode == ThrustVectoringMode.VTOL_MODE)
		{
			// VTOL mode: use inputs for precise control
			// Pitch input controls nozzle angle for forward/backward movement
			m_fTargetPitchAngle = 90 - (pitchInput * 15); // 75-90 degrees range

			// Yaw input controls lateral movement
			m_fTargetYawAngle = yawInput * m_fMaxYawDeflection;
		}
		else if (m_eCurrentMode == ThrustVectoringMode.FLIGHT_MODE)
		{
			// Flight mode: subtle vectoring for enhanced maneuverability
			float flightModeLimit = Math.Min(m_fMaxPitchDeflection, 25);
			m_fTargetPitchAngle = pitchInput * flightModeLimit * 0.5; // Reduced input for stability
			m_fTargetYawAngle = yawInput * m_fMaxYawDeflection * 0.7;
		}
	}

	//------------------------------------------------------------------------------------------------
	vector GetVectoredDirection(vector baseDirection, float pitchInput, float yawInput)
	{
		// Apply control inputs
		SetFlightInputs(pitchInput, yawInput);

		// Calculate vectored direction based on nozzle angles
		float pitchRad = m_fCurrentPitchAngle * Math.DEG2RAD;
		float yawRad = m_fCurrentYawAngle * Math.DEG2RAD;

		// Rotate thrust vector by pitch angle (around lateral axis)
		vector pitchRotated = Vector(
			baseDirection[0] * Math.Cos(pitchRad) + baseDirection[1] * Math.Sin(pitchRad),
			-baseDirection[0] * Math.Sin(pitchRad) + baseDirection[1] * Math.Cos(pitchRad),
			baseDirection[2]
		);

		// Rotate by yaw angle (around vertical axis)
		vector vectoredDirection = Vector(
			pitchRotated[0] * Math.Cos(yawRad) - pitchRotated[2] * Math.Sin(yawRad),
			pitchRotated[1],
			pitchRotated[0] * Math.Sin(yawRad) + pitchRotated[2] * Math.Cos(yawRad)
		);

		return vectoredDirection.Normalized();
	}

	//------------------------------------------------------------------------------------------------
	void ToggleVTOLMode(float currentSpeed)
	{
		if (!m_bVTOLCapable)
			return;

		// Check if speed is within transition range
		if (currentSpeed > m_fVTOLTransitionSpeed && !m_bVTOLModeActive)
			return; // Too fast to enter VTOL mode

		// Toggle VTOL mode
		m_bVTOLModeActive = !m_bVTOLModeActive;

		// Start transition
		m_eCurrentMode = ThrustVectoringMode.TRANSITION_MODE;
		m_fTransitionProgress = 0;

		if (m_bVTOLModeActive)
		{
			// Entering VTOL mode - rotate nozzle down
			m_fTargetPitchAngle = 90;
			m_fTargetYawAngle = 0;
		}
		else
		{
			// Exiting VTOL mode - rotate nozzle aft
			m_fTargetPitchAngle = 0;
			m_fTargetYawAngle = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	void ActivateVTOLMode(bool activate)
	{
		if (!m_bVTOLCapable)
			return;

		if (activate == m_bVTOLModeActive)
			return; // Already in desired state

		m_bVTOLModeActive = activate;
		m_eCurrentMode = ThrustVectoringMode.TRANSITION_MODE;
		m_fTransitionProgress = 0;

		if (activate)
		{
			m_fTargetPitchAngle = 90;
		}
		else
		{
			m_fTargetPitchAngle = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	float GetThrustEfficiency()
	{
		// Thrust efficiency decreases with vectoring angle
		float totalDeflection = Math.Sqrt(
			m_fCurrentPitchAngle * m_fCurrentPitchAngle +
			m_fCurrentYawAngle * m_fCurrentYawAngle
		);

		// Calculate efficiency loss
		float maxDeflection = Math.Sqrt(
			m_fMaxPitchDeflection * m_fMaxPitchDeflection +
			m_fMaxYawDeflection * m_fMaxYawDeflection
		);

		float deflectionRatio = totalDeflection / maxDeflection;
		float efficiencyLoss = deflectionRatio * (1.0 - m_fVectoringEfficiency);

		return 1.0 - efficiencyLoss;
	}

	//------------------------------------------------------------------------------------------------
	vector GetTorqueFromVectoring(float thrustMagnitude)
	{
		// Thrust vectoring creates torque around center of mass
		// Simplified calculation
		vector torque = vector.Zero;

		// Pitch vectoring creates pitch torque
		float pitchRad = m_fCurrentPitchAngle * Math.DEG2RAD;
		float pitchComponent = thrustMagnitude * Math.Sin(pitchRad);

		// Distance from CoM to nozzle
		float momentArm = m_vNozzlePosition.Length();

		torque[0] = 0; // Roll (from differential thrust in twin engines)
		torque[1] = pitchComponent * momentArm; // Pitch
		torque[2] = m_fCurrentYawAngle * thrustMagnitude * momentArm * 0.01; // Yaw

		return torque;
	}

	//------------------------------------------------------------------------------------------------
	// VTOL specific methods
	float GetLiftFanThrust()
	{
		// F-35B style lift fan provides additional vertical thrust
		if (!m_bVTOLCapable || !m_bVTOLModeActive)
			return 0;

		// Lift fan provides about 40% of total VTOL thrust
		return m_fLiftFanThrust;
	}

	//------------------------------------------------------------------------------------------------
	void SetLiftFanThrust(float thrust)
	{
		m_fLiftFanThrust = Math.Max(0, thrust);
	}

	//------------------------------------------------------------------------------------------------
	// Getters
	bool IsEnabled() { return m_eCurrentMode != ThrustVectoringMode.DISABLED; }
	bool IsVTOLMode() { return m_bVTOLModeActive; }
	bool IsVTOLCapable() { return m_bVTOLCapable; }
	ThrustVectoringMode GetMode() { return m_eCurrentMode; }
	float GetCurrentPitchAngle() { return m_fCurrentPitchAngle; }
	float GetCurrentYawAngle() { return m_fCurrentYawAngle; }
	float GetTransitionProgress() { return m_fTransitionProgress; }
	NozzleType GetNozzleType() { return m_eNozzleType; }

	//------------------------------------------------------------------------------------------------
	// Setters
	void Enable() { m_eCurrentMode = ThrustVectoringMode.FLIGHT_MODE; }
	void Disable() { m_eCurrentMode = ThrustVectoringMode.DISABLED; }
	void SetVectoringEfficiency(float efficiency) { m_fVectoringEfficiency = Math.Clamp(efficiency, 0, 1); }
	void SetDeflectionRate(float rate) { m_fDeflectionRate = rate; }

	//------------------------------------------------------------------------------------------------
	// Direct control for testing
	void SetNozzleAngles(float pitchAngle, float yawAngle)
	{
		m_fTargetPitchAngle = Math.Clamp(pitchAngle, 0, m_fMaxPitchDeflection);
		m_fTargetYawAngle = Math.Clamp(yawAngle, -m_fMaxYawDeflection, m_fMaxYawDeflection);
	}
}
