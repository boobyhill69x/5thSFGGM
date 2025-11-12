// FlightPhysicsComponent.c
// Core flight physics component handling aerodynamics and flight mechanics

class FlightPhysicsComponent : ScriptComponent
{
	// Physics constants
	protected const float AIR_DENSITY = 1.225; // kg/m³ at sea level
	protected const float GRAVITY = 9.81; // m/s²

	// Aircraft properties
	[Attribute("2500", UIWidgets.EditBox, "Aircraft mass in kg")]
	protected float m_fMass;

	[Attribute("50", UIWidgets.EditBox, "Wing area in m²")]
	protected float m_fWingArea;

	[Attribute("0.5", UIWidgets.EditBox, "Base drag coefficient")]
	protected float m_fDragCoefficient;

	[Attribute("5.0", UIWidgets.EditBox, "Maximum lift coefficient")]
	protected float m_fMaxLiftCoefficient;

	[Attribute("15", UIWidgets.EditBox, "Stall angle in degrees")]
	protected float m_fStallAngle;

	// Flight state
	protected vector m_vVelocity;
	protected vector m_vAngularVelocity;
	protected vector m_vPosition;
	protected vector m_vRotation; // Euler angles (pitch, yaw, roll)

	// Aerodynamic forces
	protected vector m_vLiftForce;
	protected vector m_vDragForce;
	protected vector m_vThrustForce;
	protected vector m_vGravityForce;

	// Control inputs (from FlightControlInputComponent)
	protected float m_fPitchInput; // -1 to 1
	protected float m_fRollInput; // -1 to 1
	protected float m_fYawInput; // -1 to 1
	protected float m_fThrottleInput; // 0 to 1

	// Component references
	protected ref array<ref WingComponent> m_aWings;
	protected ref array<ref ControlSurfaceComponent> m_aControlSurfaces;
	protected EngineComponent m_Engine;
	protected ThrustVectoringComponent m_ThrustVectoring;

	// Performance data
	protected float m_fAirspeed;
	protected float m_fAngleOfAttack;
	protected float m_fSideslipAngle;
	protected float m_fAltitude;
	protected float m_fVerticalSpeed;

	//------------------------------------------------------------------------------------------------
	void FlightPhysicsComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_aWings = new array<ref WingComponent>;
		m_aControlSurfaces = new array<ref ControlSurfaceComponent>;

		m_vVelocity = vector.Zero;
		m_vAngularVelocity = vector.Zero;
		m_vPosition = vector.Zero;
		m_vRotation = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Initialize component references
		InitializeComponents(owner);

		// Set initial position
		m_vPosition = owner.GetOrigin();
	}

	//------------------------------------------------------------------------------------------------
	void InitializeComponents(IEntity owner)
	{
		// Find all wing components
		array<Managed> components = {};
		owner.FindComponents(WingComponent, components);
		foreach (Managed comp : components)
		{
			WingComponent wing = WingComponent.Cast(comp);
			if (wing)
				m_aWings.Insert(wing);
		}

		// Find all control surface components
		components.Clear();
		owner.FindComponents(ControlSurfaceComponent, components);
		foreach (Managed comp : components)
		{
			ControlSurfaceComponent surface = ControlSurfaceComponent.Cast(comp);
			if (surface)
				m_aControlSurfaces.Insert(surface);
		}

		// Find engine component
		m_Engine = EngineComponent.Cast(owner.FindComponent(EngineComponent));

		// Find thrust vectoring component
		m_ThrustVectoring = ThrustVectoringComponent.Cast(owner.FindComponent(ThrustVectoringComponent));
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		// Update flight state
		UpdateFlightState(timeSlice);

		// Calculate aerodynamic forces
		CalculateAerodynamicForces();

		// Calculate thrust forces
		CalculateThrustForces();

		// Calculate gravity
		CalculateGravityForce();

		// Integrate forces and update physics
		IntegratePhysics(owner, timeSlice);

		// Update control surfaces
		UpdateControlSurfaces(timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	void UpdateFlightState(float timeSlice)
	{
		// Calculate airspeed
		m_fAirspeed = m_vVelocity.Length();

		// Calculate angle of attack (AoA)
		if (m_fAirspeed > 0.1)
		{
			vector forward = GetForwardVector();
			vector velocityNorm = m_vVelocity.Normalized();

			// AoA is angle between forward vector and velocity vector in pitch plane
			float dot = vector.Dot(forward, velocityNorm);
			m_fAngleOfAttack = Math.Acos(Math.Clamp(dot, -1.0, 1.0)) * Math.RAD2DEG;

			// Determine sign of AoA
			vector up = GetUpVector();
			float upDot = vector.Dot(up, velocityNorm);
			if (upDot < 0)
				m_fAngleOfAttack = -m_fAngleOfAttack;
		}
		else
		{
			m_fAngleOfAttack = 0;
		}

		// Calculate sideslip angle
		if (m_fAirspeed > 0.1)
		{
			vector right = GetRightVector();
			vector velocityNorm = m_vVelocity.Normalized();
			float sideDot = vector.Dot(right, velocityNorm);
			m_fSideslipAngle = Math.Asin(Math.Clamp(sideDot, -1.0, 1.0)) * Math.RAD2DEG;
		}
		else
		{
			m_fSideslipAngle = 0;
		}

		// Update altitude and vertical speed
		m_fAltitude = m_vPosition[1];
		m_fVerticalSpeed = m_vVelocity[1];
	}

	//------------------------------------------------------------------------------------------------
	void CalculateAerodynamicForces()
	{
		// Reset forces
		m_vLiftForce = vector.Zero;
		m_vDragForce = vector.Zero;

		if (m_fAirspeed < 0.1)
			return;

		// Calculate dynamic pressure: q = 0.5 * ρ * v²
		float dynamicPressure = 0.5 * GetAirDensity() * m_fAirspeed * m_fAirspeed;

		// Calculate lift coefficient based on angle of attack
		float liftCoeff = CalculateLiftCoefficient(m_fAngleOfAttack);

		// Calculate drag coefficient (includes induced drag)
		float dragCoeff = CalculateDragCoefficient(liftCoeff);

		// Lift force: L = q * S * CL
		float liftMagnitude = dynamicPressure * m_fWingArea * liftCoeff;

		// Drag force: D = q * S * CD
		float dragMagnitude = dynamicPressure * m_fWingArea * dragCoeff;

		// Lift is perpendicular to velocity in the up direction
		vector velocityNorm = m_vVelocity.Normalized();
		vector up = GetUpVector();
		vector liftDirection = vector.Cross(velocityNorm, GetRightVector()).Normalized();
		m_vLiftForce = liftDirection * liftMagnitude;

		// Drag opposes velocity
		m_vDragForce = -velocityNorm * dragMagnitude;

		// Add wing contributions
		foreach (WingComponent wing : m_aWings)
		{
			if (wing)
			{
				vector wingLift, wingDrag;
				wing.CalculateForces(m_fAirspeed, m_fAngleOfAttack, dynamicPressure, wingLift, wingDrag);
				m_vLiftForce += wingLift;
				m_vDragForce += wingDrag;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	float CalculateLiftCoefficient(float aoa)
	{
		// Linear lift coefficient up to stall angle
		// CL = CL_alpha * alpha (in radians)
		float aoaRad = aoa * Math.DEG2RAD;
		float stallRad = m_fStallAngle * Math.DEG2RAD;

		if (Math.AbsFloat(aoa) < m_fStallAngle)
		{
			// Linear region
			return (m_fMaxLiftCoefficient / stallRad) * aoaRad;
		}
		else
		{
			// Post-stall region - significant reduction
			float excessAngle = Math.AbsFloat(aoa) - m_fStallAngle;
			float stalledLift = m_fMaxLiftCoefficient * Math.Exp(-excessAngle / 10.0);
			return Math.Clamp(stalledLift, 0, m_fMaxLiftCoefficient) * (aoa > 0 ? 1 : -1);
		}
	}

	//------------------------------------------------------------------------------------------------
	float CalculateDragCoefficient(float liftCoeff)
	{
		// Total drag = parasitic drag + induced drag
		// CD = CD0 + (CL² / (π * e * AR))
		// Simplified: CD = CD0 + k * CL²

		float inducedDragFactor = 0.05; // Simplified induced drag coefficient
		return m_fDragCoefficient + (inducedDragFactor * liftCoeff * liftCoeff);
	}

	//------------------------------------------------------------------------------------------------
	void CalculateThrustForces()
	{
		m_vThrustForce = vector.Zero;

		if (!m_Engine)
			return;

		// Get thrust magnitude from engine
		float thrustMagnitude = m_Engine.GetThrust(m_fThrottleInput, m_fAirspeed, m_fAltitude);

		// Base thrust direction is forward
		vector thrustDirection = GetForwardVector();

		// Apply thrust vectoring if available
		if (m_ThrustVectoring && m_ThrustVectoring.IsEnabled())
		{
			thrustDirection = m_ThrustVectoring.GetVectoredDirection(thrustDirection, m_fPitchInput, m_fYawInput);
		}

		m_vThrustForce = thrustDirection * thrustMagnitude;
	}

	//------------------------------------------------------------------------------------------------
	void CalculateGravityForce()
	{
		m_vGravityForce = Vector(0, -m_fMass * GRAVITY, 0);
	}

	//------------------------------------------------------------------------------------------------
	void IntegratePhysics(IEntity owner, float timeSlice)
	{
		// Sum all forces
		vector totalForce = m_vLiftForce + m_vDragForce + m_vThrustForce + m_vGravityForce;

		// F = ma -> a = F/m
		vector acceleration = totalForce * (1.0 / m_fMass);

		// Update velocity: v = v + a * dt
		m_vVelocity = m_vVelocity + (acceleration * timeSlice);

		// Update position: p = p + v * dt
		m_vPosition = m_vPosition + (m_vVelocity * timeSlice);

		// Calculate torques from control surfaces
		vector totalTorque = CalculateControlTorques();

		// Calculate moment of inertia (simplified)
		vector momentOfInertia = Vector(m_fMass * 10, m_fMass * 20, m_fMass * 15);

		// Angular acceleration: α = τ / I
		vector angularAcceleration = Vector(
			totalTorque[0] / momentOfInertia[0],
			totalTorque[1] / momentOfInertia[1],
			totalTorque[2] / momentOfInertia[2]
		);

		// Update angular velocity
		m_vAngularVelocity = m_vAngularVelocity + (angularAcceleration * timeSlice);

		// Apply angular damping
		m_vAngularVelocity = m_vAngularVelocity * 0.98;

		// Update rotation
		m_vRotation = m_vRotation + (m_vAngularVelocity * timeSlice * Math.RAD2DEG);

		// Apply to entity
		owner.SetOrigin(m_vPosition);
		owner.SetYawPitchRoll(m_vRotation[1], m_vRotation[0], m_vRotation[2]);

		// Ground collision check (simple)
		if (m_vPosition[1] < 0)
		{
			m_vPosition[1] = 0;
			m_vVelocity[1] = Math.Max(0, m_vVelocity[1]);
		}
	}

	//------------------------------------------------------------------------------------------------
	vector CalculateControlTorques()
	{
		vector torque = vector.Zero;

		// Get torques from all control surfaces
		foreach (ControlSurfaceComponent surface : m_aControlSurfaces)
		{
			if (surface)
			{
				torque += surface.GetTorque(m_fAirspeed, GetAirDensity());
			}
		}

		return torque;
	}

	//------------------------------------------------------------------------------------------------
	void UpdateControlSurfaces(float timeSlice)
	{
		foreach (ControlSurfaceComponent surface : m_aControlSurfaces)
		{
			if (surface)
			{
				surface.Update(timeSlice, m_fPitchInput, m_fRollInput, m_fYawInput);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	float GetAirDensity()
	{
		// Air density decreases with altitude
		// ρ = ρ0 * exp(-h / H) where H ≈ 8500m
		return AIR_DENSITY * Math.Exp(-m_fAltitude / 8500.0);
	}

	//------------------------------------------------------------------------------------------------
	// Direction vectors based on current rotation
	vector GetForwardVector()
	{
		float yaw = m_vRotation[1] * Math.DEG2RAD;
		float pitch = m_vRotation[0] * Math.DEG2RAD;

		return Vector(
			Math.Cos(pitch) * Math.Sin(yaw),
			-Math.Sin(pitch),
			Math.Cos(pitch) * Math.Cos(yaw)
		).Normalized();
	}

	//------------------------------------------------------------------------------------------------
	vector GetUpVector()
	{
		float yaw = m_vRotation[1] * Math.DEG2RAD;
		float pitch = m_vRotation[0] * Math.DEG2RAD;
		float roll = m_vRotation[2] * Math.DEG2RAD;

		return Vector(
			Math.Sin(roll) * Math.Cos(yaw) + Math.Cos(roll) * Math.Sin(pitch) * Math.Sin(yaw),
			Math.Cos(roll) * Math.Cos(pitch),
			Math.Sin(roll) * Math.Sin(yaw) - Math.Cos(roll) * Math.Sin(pitch) * Math.Cos(yaw)
		).Normalized();
	}

	//------------------------------------------------------------------------------------------------
	vector GetRightVector()
	{
		float yaw = m_vRotation[1] * Math.DEG2RAD;

		return Vector(
			Math.Cos(yaw),
			0,
			-Math.Sin(yaw)
		).Normalized();
	}

	//------------------------------------------------------------------------------------------------
	// Setters for control inputs
	void SetPitchInput(float value) { m_fPitchInput = Math.Clamp(value, -1.0, 1.0); }
	void SetRollInput(float value) { m_fRollInput = Math.Clamp(value, -1.0, 1.0); }
	void SetYawInput(float value) { m_fYawInput = Math.Clamp(value, -1.0, 1.0); }
	void SetThrottleInput(float value) { m_fThrottleInput = Math.Clamp(value, 0.0, 1.0); }

	//------------------------------------------------------------------------------------------------
	// Getters for flight data
	float GetAirspeed() { return m_fAirspeed; }
	float GetAngleOfAttack() { return m_fAngleOfAttack; }
	float GetSideslipAngle() { return m_fSideslipAngle; }
	float GetAltitude() { return m_fAltitude; }
	float GetVerticalSpeed() { return m_fVerticalSpeed; }
	vector GetVelocity() { return m_vVelocity; }
	vector GetAngularVelocity() { return m_vAngularVelocity; }
}
