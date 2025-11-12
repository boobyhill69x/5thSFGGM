// FlightControlInputComponent.c
// Handles user input for flight controls

enum FlightControlMode
{
	ARCADE, // Simplified controls
	SIMULATION, // Realistic flight controls
	HYBRID // Mix of both
}

class FlightControlInputComponent : ScriptComponent
{
	// Configuration
	[Attribute("1", UIWidgets.ComboBox, "Control mode", "", ParamEnumArray.FromEnum(FlightControlMode))]
	protected FlightControlMode m_eControlMode;

	[Attribute("1.0", UIWidgets.EditBox, "Pitch sensitivity")]
	protected float m_fPitchSensitivity;

	[Attribute("1.0", UIWidgets.EditBox, "Roll sensitivity")]
	protected float m_fRollSensitivity;

	[Attribute("1.0", UIWidgets.EditBox, "Yaw sensitivity")]
	protected float m_fYawSensitivity;

	[Attribute("0.5", UIWidgets.EditBox, "Throttle sensitivity")]
	protected float m_fThrottleSensitivity;

	[Attribute("1", UIWidgets.CheckBox, "Enable mouse control")]
	protected bool m_bMouseControl;

	[Attribute("1", UIWidgets.CheckBox, "Enable joystick support")]
	protected bool m_bJoystickSupport;

	[Attribute("0.1", UIWidgets.EditBox, "Input deadzone")]
	protected float m_fDeadzone;

	[Attribute("0.9", UIWidgets.EditBox, "Input smoothing (0-1)")]
	protected float m_fInputSmoothing;

	// Input state
	protected float m_fPitchInput; // -1 to 1
	protected float m_fRollInput; // -1 to 1
	protected float m_fYawInput; // -1 to 1
	protected float m_fThrottleInput; // 0 to 1

	// Raw input (before smoothing)
	protected float m_fRawPitchInput;
	protected float m_fRawRollInput;
	protected float m_fRawYawInput;
	protected float m_fRawThrottleInput;

	// Component references
	protected FlightPhysicsComponent m_FlightPhysics;
	protected EngineComponent m_Engine;
	protected ThrustVectoringComponent m_ThrustVectoring;

	// Control state
	protected bool m_bVTOLToggle;
	protected bool m_bAfterburnerToggle;
	protected bool m_bThrustReversersToggle;

	//------------------------------------------------------------------------------------------------
	void FlightControlInputComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_fPitchInput = 0;
		m_fRollInput = 0;
		m_fYawInput = 0;
		m_fThrottleInput = 0;

		m_fRawPitchInput = 0;
		m_fRawRollInput = 0;
		m_fRawYawInput = 0;
		m_fRawThrottleInput = 0.5;

		m_bVTOLToggle = false;
		m_bAfterburnerToggle = false;
		m_bThrustReversersToggle = false;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Get component references
		m_FlightPhysics = FlightPhysicsComponent.Cast(owner.FindComponent(FlightPhysicsComponent));
		m_Engine = EngineComponent.Cast(owner.FindComponent(EngineComponent));
		m_ThrustVectoring = ThrustVectoringComponent.Cast(owner.FindComponent(ThrustVectoringComponent));

		// Initialize throttle
		m_fThrottleInput = 0.5;
		m_fRawThrottleInput = 0.5;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		// Process input
		ProcessInput(timeSlice);

		// Apply smoothing
		ApplyInputSmoothing(timeSlice);

		// Send inputs to flight physics
		UpdateFlightControls();
	}

	//------------------------------------------------------------------------------------------------
	void ProcessInput(float timeSlice)
	{
		// In a real implementation, this would get input from Arma Reforger's input system
		// For now, we provide the interface that would be called by the input system

		// Example input processing (would be called by input actions):
		// m_fRawPitchInput = GetInputValue("FlightPitch");
		// m_fRawRollInput = GetInputValue("FlightRoll");
		// m_fRawYawInput = GetInputValue("FlightYaw");

		// Apply deadzone
		m_fRawPitchInput = ApplyDeadzone(m_fRawPitchInput);
		m_fRawRollInput = ApplyDeadzone(m_fRawRollInput);
		m_fRawYawInput = ApplyDeadzone(m_fRawYawInput);

		// Apply sensitivity
		m_fRawPitchInput *= m_fPitchSensitivity;
		m_fRawRollInput *= m_fRollSensitivity;
		m_fRawYawInput *= m_fYawSensitivity;

		// Clamp inputs
		m_fRawPitchInput = Math.Clamp(m_fRawPitchInput, -1.0, 1.0);
		m_fRawRollInput = Math.Clamp(m_fRawRollInput, -1.0, 1.0);
		m_fRawYawInput = Math.Clamp(m_fRawYawInput, -1.0, 1.0);
		m_fRawThrottleInput = Math.Clamp(m_fRawThrottleInput, 0.0, 1.0);
	}

	//------------------------------------------------------------------------------------------------
	float ApplyDeadzone(float input)
	{
		if (Math.AbsFloat(input) < m_fDeadzone)
			return 0;

		// Rescale input to maintain full range after deadzone
		float sign = input > 0 ? 1 : -1;
		float absInput = Math.AbsFloat(input);
		return sign * ((absInput - m_fDeadzone) / (1.0 - m_fDeadzone));
	}

	//------------------------------------------------------------------------------------------------
	void ApplyInputSmoothing(float timeSlice)
	{
		// Smooth input changes to prevent jerky movements
		float smoothFactor = 1.0 - m_fInputSmoothing;
		float lerpSpeed = 10.0 * smoothFactor * timeSlice;

		// Lerp towards raw input
		m_fPitchInput = Math.Lerp(m_fPitchInput, m_fRawPitchInput, lerpSpeed);
		m_fRollInput = Math.Lerp(m_fRollInput, m_fRawRollInput, lerpSpeed);
		m_fYawInput = Math.Lerp(m_fYawInput, m_fRawYawInput, lerpSpeed);
		m_fThrottleInput = Math.Lerp(m_fThrottleInput, m_fRawThrottleInput, lerpSpeed);
	}

	//------------------------------------------------------------------------------------------------
	void UpdateFlightControls()
	{
		// Send inputs to flight physics component
		if (m_FlightPhysics)
		{
			m_FlightPhysics.SetPitchInput(m_fPitchInput);
			m_FlightPhysics.SetRollInput(m_fRollInput);
			m_FlightPhysics.SetYawInput(m_fYawInput);
			m_FlightPhysics.SetThrottleInput(m_fThrottleInput);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Public input methods (called by input actions)
	void SetPitchInput(float value)
	{
		m_fRawPitchInput = value;
	}

	//------------------------------------------------------------------------------------------------
	void SetRollInput(float value)
	{
		m_fRawRollInput = value;
	}

	//------------------------------------------------------------------------------------------------
	void SetYawInput(float value)
	{
		m_fRawYawInput = value;
	}

	//------------------------------------------------------------------------------------------------
	void SetThrottleInput(float value)
	{
		m_fRawThrottleInput = value;
	}

	//------------------------------------------------------------------------------------------------
	void IncreaseThrottle(float amount)
	{
		m_fRawThrottleInput = Math.Clamp(m_fRawThrottleInput + amount, 0, 1);

		if (m_Engine)
			m_Engine.SetThrottle(m_fRawThrottleInput);
	}

	//------------------------------------------------------------------------------------------------
	void DecreaseThrottle(float amount)
	{
		m_fRawThrottleInput = Math.Clamp(m_fRawThrottleInput - amount, 0, 1);

		if (m_Engine)
			m_Engine.SetThrottle(m_fRawThrottleInput);
	}

	//------------------------------------------------------------------------------------------------
	void SetFullThrottle()
	{
		m_fRawThrottleInput = 1.0;

		if (m_Engine)
			m_Engine.SetThrottle(1.0);
	}

	//------------------------------------------------------------------------------------------------
	void SetIdleThrottle()
	{
		m_fRawThrottleInput = 0.1;

		if (m_Engine)
			m_Engine.SetThrottle(0.1);
	}

	//------------------------------------------------------------------------------------------------
	void ToggleVTOLMode()
	{
		if (m_ThrustVectoring && m_ThrustVectoring.IsVTOLCapable())
		{
			float currentSpeed = 0;
			if (m_FlightPhysics)
				currentSpeed = m_FlightPhysics.GetAirspeed();

			m_ThrustVectoring.ToggleVTOLMode(currentSpeed);
			m_bVTOLToggle = !m_bVTOLToggle;
		}
	}

	//------------------------------------------------------------------------------------------------
	void ToggleAfterburner()
	{
		if (m_Engine && m_Engine.HasAfterburner())
		{
			if (m_bAfterburnerToggle)
			{
				m_Engine.DeactivateAfterburner();
				m_bAfterburnerToggle = false;
			}
			else
			{
				m_Engine.ActivateAfterburner();
				m_bAfterburnerToggle = true;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void ToggleThrustReversers()
	{
		if (m_Engine && m_Engine.HasThrustReversers())
		{
			m_Engine.ToggleThrustReversers();
			m_bThrustReversersToggle = !m_bThrustReversersToggle;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Mouse control methods
	void OnMouseMove(float deltaX, float deltaY)
	{
		if (!m_bMouseControl)
			return;

		// Convert mouse movement to control inputs
		// Negative because mouse up should pitch up (negative pitch in many systems)
		SetPitchInput(-deltaY * 0.1);
		SetRollInput(deltaX * 0.1);
	}

	//------------------------------------------------------------------------------------------------
	// Joystick methods
	void OnJoystickAxis(int axis, float value)
	{
		if (!m_bJoystickSupport)
			return;

		// Map joystick axes to controls
		// This mapping would be configurable
		switch (axis)
		{
			case 0: // X axis
				SetRollInput(value);
				break;
			case 1: // Y axis
				SetPitchInput(-value);
				break;
			case 2: // Z axis (rudder)
				SetYawInput(value);
				break;
			case 3: // Throttle
				SetThrottleInput((value + 1.0) * 0.5); // Convert from -1/1 to 0/1
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Arcade mode helpers
	void SetControlMode(FlightControlMode mode)
	{
		m_eControlMode = mode;

		// Adjust settings based on mode
		switch (mode)
		{
			case FlightControlMode.ARCADE:
				m_fInputSmoothing = 0.5;
				m_fDeadzone = 0.05;
				break;

			case FlightControlMode.SIMULATION:
				m_fInputSmoothing = 0.9;
				m_fDeadzone = 0.1;
				break;

			case FlightControlMode.HYBRID:
				m_fInputSmoothing = 0.7;
				m_fDeadzone = 0.08;
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Getters
	float GetPitchInput() { return m_fPitchInput; }
	float GetRollInput() { return m_fRollInput; }
	float GetYawInput() { return m_fYawInput; }
	float GetThrottleInput() { return m_fThrottleInput; }
	FlightControlMode GetControlMode() { return m_eControlMode; }
	bool IsVTOLModeActive() { return m_bVTOLToggle; }
	bool IsAfterburnerActive() { return m_bAfterburnerToggle; }
	bool AreThrustReversersActive() { return m_bThrustReversersToggle; }

	//------------------------------------------------------------------------------------------------
	// Setters
	void SetPitchSensitivity(float sensitivity) { m_fPitchSensitivity = Math.Max(0, sensitivity); }
	void SetRollSensitivity(float sensitivity) { m_fRollSensitivity = Math.Max(0, sensitivity); }
	void SetYawSensitivity(float sensitivity) { m_fYawSensitivity = Math.Max(0, sensitivity); }
	void SetDeadzone(float deadzone) { m_fDeadzone = Math.Clamp(deadzone, 0, 0.5); }
	void SetInputSmoothing(float smoothing) { m_fInputSmoothing = Math.Clamp(smoothing, 0, 1); }
	void EnableMouseControl(bool enable) { m_bMouseControl = enable; }
	void EnableJoystickSupport(bool enable) { m_bJoystickSupport = enable; }
}
