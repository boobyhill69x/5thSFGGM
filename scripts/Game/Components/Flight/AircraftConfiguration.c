// AircraftConfiguration.c
// Preset configurations for different aircraft types

enum AircraftPreset
{
	CUSTOM,
	FIGHTER_JET, // F-16/F-18 style
	STEALTH_FIGHTER, // F-22/F-35 style with thrust vectoring
	VTOL_FIGHTER, // F-35B style VTOL
	HEAVY_FIGHTER, // Su-27/F-15 style
	ATTACK_AIRCRAFT, // A-10/Su-25 style
	LIGHT_AIRCRAFT, // Cessna/trainer style
	COMMERCIAL_JET, // Boeing/Airbus style
	DELTA_WING, // Mirage/Eurofighter style
	BOMBER // B-1/B-2 style
}

//------------------------------------------------------------------------------------------------
// Aircraft configuration data class
class AircraftConfigData
{
	// Basic properties
	string m_sName;
	float m_fMass;
	float m_fWingArea;
	float m_fWingspan;

	// Engine
	EngineType m_eEngineType;
	float m_fMaxThrust;
	float m_fMilitaryThrust;
	bool m_bHasAfterburner;

	// Aerodynamics
	float m_fDragCoefficient;
	float m_fMaxLiftCoefficient;
	float m_fStallAngle;

	// Thrust vectoring
	bool m_bHasThrustVectoring;
	bool m_bVTOLCapable;
	NozzleType m_eNozzleType;

	// Performance
	float m_fMaxSpeed; // m/s
	float m_fCruiseSpeed; // m/s
	float m_fOptimalAltitude; // meters

	//------------------------------------------------------------------------------------------------
	void AircraftConfigData()
	{
		// Default values
		m_sName = "Custom Aircraft";
		m_fMass = 10000;
		m_fWingArea = 40;
		m_fWingspan = 12;
		m_eEngineType = EngineType.TURBOFAN;
		m_fMaxThrust = 100000;
		m_fMilitaryThrust = 75000;
		m_bHasAfterburner = true;
		m_fDragCoefficient = 0.02;
		m_fMaxLiftCoefficient = 1.2;
		m_fStallAngle = 15;
		m_bHasThrustVectoring = false;
		m_bVTOLCapable = false;
		m_eNozzleType = NozzleType.SINGLE_NOZZLE;
		m_fMaxSpeed = 600;
		m_fCruiseSpeed = 250;
		m_fOptimalAltitude = 10000;
	}
}

//------------------------------------------------------------------------------------------------
// Main configuration class
class AircraftConfiguration : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Aircraft preset", "", ParamEnumArray.FromEnum(AircraftPreset))]
	protected AircraftPreset m_ePreset;

	protected ref AircraftConfigData m_ConfigData;

	//------------------------------------------------------------------------------------------------
	void AircraftConfiguration(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_ConfigData = new AircraftConfigData();
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Apply preset configuration
		ApplyPreset(m_ePreset);

		// Configure all flight components based on preset
		ConfigureComponents(owner);
	}

	//------------------------------------------------------------------------------------------------
	void ApplyPreset(AircraftPreset preset)
	{
		switch (preset)
		{
			case AircraftPreset.FIGHTER_JET:
				ConfigureFighterJet();
				break;

			case AircraftPreset.STEALTH_FIGHTER:
				ConfigureStealthFighter();
				break;

			case AircraftPreset.VTOL_FIGHTER:
				ConfigureVTOLFighter();
				break;

			case AircraftPreset.HEAVY_FIGHTER:
				ConfigureHeavyFighter();
				break;

			case AircraftPreset.ATTACK_AIRCRAFT:
				ConfigureAttackAircraft();
				break;

			case AircraftPreset.LIGHT_AIRCRAFT:
				ConfigureLightAircraft();
				break;

			case AircraftPreset.COMMERCIAL_JET:
				ConfigureCommercialJet();
				break;

			case AircraftPreset.DELTA_WING:
				ConfigureDeltaWing();
				break;

			case AircraftPreset.BOMBER:
				ConfigureBomber();
				break;

			case AircraftPreset.CUSTOM:
				// Keep current configuration
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureFighterJet()
	{
		// F-16/F-18 style multirole fighter
		m_ConfigData.m_sName = "Multirole Fighter";
		m_ConfigData.m_fMass = 9500;
		m_ConfigData.m_fWingArea = 27.9;
		m_ConfigData.m_fWingspan = 10.0;

		m_ConfigData.m_eEngineType = EngineType.TURBOFAN;
		m_ConfigData.m_fMaxThrust = 127000;
		m_ConfigData.m_fMilitaryThrust = 79000;
		m_ConfigData.m_bHasAfterburner = true;

		m_ConfigData.m_fDragCoefficient = 0.022;
		m_ConfigData.m_fMaxLiftCoefficient = 1.8;
		m_ConfigData.m_fStallAngle = 15;

		m_ConfigData.m_bHasThrustVectoring = false;
		m_ConfigData.m_bVTOLCapable = false;

		m_ConfigData.m_fMaxSpeed = 650; // ~2100 km/h
		m_ConfigData.m_fCruiseSpeed = 250;
		m_ConfigData.m_fOptimalAltitude = 12000;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureStealthFighter()
	{
		// F-22 style air superiority fighter with thrust vectoring
		m_ConfigData.m_sName = "Stealth Air Superiority Fighter";
		m_ConfigData.m_fMass = 19700;
		m_ConfigData.m_fWingArea = 78.0;
		m_ConfigData.m_fWingspan = 13.6;

		m_ConfigData.m_eEngineType = EngineType.TURBOFAN;
		m_ConfigData.m_fMaxThrust = 312000; // 2x 156kN
		m_ConfigData.m_fMilitaryThrust = 232000;
		m_ConfigData.m_bHasAfterburner = true;

		m_ConfigData.m_fDragCoefficient = 0.018; // Low drag due to stealth design
		m_ConfigData.m_fMaxLiftCoefficient = 1.5;
		m_ConfigData.m_fStallAngle = 16;

		m_ConfigData.m_bHasThrustVectoring = true;
		m_ConfigData.m_bVTOLCapable = false;
		m_ConfigData.m_eNozzleType = NozzleType.DUAL_NOZZLE;

		m_ConfigData.m_fMaxSpeed = 685; // ~2410 km/h (Mach 2)
		m_ConfigData.m_fCruiseSpeed = 278;
		m_ConfigData.m_fOptimalAltitude = 15000;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureVTOLFighter()
	{
		// F-35B style VTOL multirole fighter
		m_ConfigData.m_sName = "VTOL Multirole Fighter";
		m_ConfigData.m_fMass = 14500;
		m_ConfigData.m_fWingArea = 42.7;
		m_ConfigData.m_fWingspan = 10.7;

		m_ConfigData.m_eEngineType = EngineType.TURBOFAN;
		m_ConfigData.m_fMaxThrust = 191000;
		m_ConfigData.m_fMilitaryThrust = 128000;
		m_ConfigData.m_bHasAfterburner = true;

		m_ConfigData.m_fDragCoefficient = 0.021;
		m_ConfigData.m_fMaxLiftCoefficient = 1.6;
		m_ConfigData.m_fStallAngle = 15;

		m_ConfigData.m_bHasThrustVectoring = true;
		m_ConfigData.m_bVTOLCapable = true;
		m_ConfigData.m_eNozzleType = NozzleType.SINGLE_NOZZLE;

		m_ConfigData.m_fMaxSpeed = 556; // ~1960 km/h (Mach 1.6)
		m_ConfigData.m_fCruiseSpeed = 250;
		m_ConfigData.m_fOptimalAltitude = 11000;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureHeavyFighter()
	{
		// Su-27/F-15 style heavy air superiority fighter
		m_ConfigData.m_sName = "Heavy Air Superiority Fighter";
		m_ConfigData.m_fMass = 18400;
		m_ConfigData.m_fWingArea = 62.0;
		m_ConfigData.m_fWingspan = 14.7;

		m_ConfigData.m_eEngineType = EngineType.TURBOFAN;
		m_ConfigData.m_fMaxThrust = 294000; // 2x 147kN
		m_ConfigData.m_fMilitaryThrust = 224000;
		m_ConfigData.m_bHasAfterburner = true;

		m_ConfigData.m_fDragCoefficient = 0.025;
		m_ConfigData.m_fMaxLiftCoefficient = 1.7;
		m_ConfigData.m_fStallAngle = 16;

		m_ConfigData.m_bHasThrustVectoring = false;
		m_ConfigData.m_bVTOLCapable = false;

		m_ConfigData.m_fMaxSpeed = 695; // ~2500 km/h (Mach 2.5)
		m_ConfigData.m_fCruiseSpeed = 264;
		m_ConfigData.m_fOptimalAltitude = 13000;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureAttackAircraft()
	{
		// A-10/Su-25 style ground attack aircraft
		m_ConfigData.m_sName = "Ground Attack Aircraft";
		m_ConfigData.m_fMass = 11300;
		m_ConfigData.m_fWingArea = 47.0;
		m_ConfigData.m_fWingspan = 17.5;

		m_ConfigData.m_eEngineType = EngineType.TURBOFAN;
		m_ConfigData.m_fMaxThrust = 81600; // 2x 40.8kN
		m_ConfigData.m_fMilitaryThrust = 81600; // No afterburner
		m_ConfigData.m_bHasAfterburner = false;

		m_ConfigData.m_fDragCoefficient = 0.032; // Higher drag due to weapons/armor
		m_ConfigData.m_fMaxLiftCoefficient = 1.4;
		m_ConfigData.m_fStallAngle = 14;

		m_ConfigData.m_bHasThrustVectoring = false;
		m_ConfigData.m_bVTOLCapable = false;

		m_ConfigData.m_fMaxSpeed = 183; // ~660 km/h (subsonic)
		m_ConfigData.m_fCruiseSpeed = 139;
		m_ConfigData.m_fOptimalAltitude = 3000; // Low altitude operations
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureLightAircraft()
	{
		// Cessna/trainer style light aircraft
		m_ConfigData.m_sName = "Light Aircraft";
		m_ConfigData.m_fMass = 1200;
		m_ConfigData.m_fWingArea = 16.2;
		m_ConfigData.m_fWingspan = 11.0;

		m_ConfigData.m_eEngineType = EngineType.TURBOPROP;
		m_ConfigData.m_fMaxThrust = 15000;
		m_ConfigData.m_fMilitaryThrust = 15000;
		m_ConfigData.m_bHasAfterburner = false;

		m_ConfigData.m_fDragCoefficient = 0.035;
		m_ConfigData.m_fMaxLiftCoefficient = 1.5;
		m_ConfigData.m_fStallAngle = 12;

		m_ConfigData.m_bHasThrustVectoring = false;
		m_ConfigData.m_bVTOLCapable = false;

		m_ConfigData.m_fMaxSpeed = 78; // ~280 km/h
		m_ConfigData.m_fCruiseSpeed = 61;
		m_ConfigData.m_fOptimalAltitude = 3000;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureCommercialJet()
	{
		// Boeing 737/Airbus A320 style commercial aircraft
		m_ConfigData.m_sName = "Commercial Jet";
		m_ConfigData.m_fMass = 42000;
		m_ConfigData.m_fWingArea = 122.0;
		m_ConfigData.m_fWingspan = 34.3;

		m_ConfigData.m_eEngineType = EngineType.TURBOFAN;
		m_ConfigData.m_fMaxThrust = 240000; // 2x 120kN
		m_ConfigData.m_fMilitaryThrust = 240000;
		m_ConfigData.m_bHasAfterburner = false;

		m_ConfigData.m_fDragCoefficient = 0.024;
		m_ConfigData.m_fMaxLiftCoefficient = 2.2; // High lift devices
		m_ConfigData.m_fStallAngle = 14;

		m_ConfigData.m_bHasThrustVectoring = false;
		m_ConfigData.m_bVTOLCapable = false;

		m_ConfigData.m_fMaxSpeed = 257; // ~925 km/h (Mach 0.82)
		m_ConfigData.m_fCruiseSpeed = 231;
		m_ConfigData.m_fOptimalAltitude = 12000;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureDeltaWing()
	{
		// Mirage/Eurofighter style delta wing fighter
		m_ConfigData.m_sName = "Delta Wing Fighter";
		m_ConfigData.m_fMass = 9850;
		m_ConfigData.m_fWingArea = 46.0;
		m_ConfigData.m_fWingspan = 9.0;

		m_ConfigData.m_eEngineType = EngineType.TURBOJET;
		m_ConfigData.m_fMaxThrust = 142000; // 2x 71kN
		m_ConfigData.m_fMilitaryThrust = 95000;
		m_ConfigData.m_bHasAfterburner = true;

		m_ConfigData.m_fDragCoefficient = 0.020;
		m_ConfigData.m_fMaxLiftCoefficient = 1.4;
		m_ConfigData.m_fStallAngle = 18; // Delta wings have higher stall angles

		m_ConfigData.m_bHasThrustVectoring = false;
		m_ConfigData.m_bVTOLCapable = false;

		m_ConfigData.m_fMaxSpeed = 667; // ~2400 km/h (Mach 2.2)
		m_ConfigData.m_fCruiseSpeed = 250;
		m_ConfigData.m_fOptimalAltitude = 13500;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureBomber()
	{
		// B-1/B-2 style strategic bomber
		m_ConfigData.m_sName = "Strategic Bomber";
		m_ConfigData.m_fMass = 87000;
		m_ConfigData.m_fWingArea = 181.0;
		m_ConfigData.m_fWingspan = 41.8;

		m_ConfigData.m_eEngineType = EngineType.TURBOFAN;
		m_ConfigData.m_fMaxThrust = 544000; // 4x 136kN
		m_ConfigData.m_fMilitaryThrust = 544000; // No afterburner
		m_ConfigData.m_bHasAfterburner = false;

		m_ConfigData.m_fDragCoefficient = 0.019; // Low drag design
		m_ConfigData.m_fMaxLiftCoefficient = 1.3;
		m_ConfigData.m_fStallAngle = 15;

		m_ConfigData.m_bHasThrustVectoring = false;
		m_ConfigData.m_bVTOLCapable = false;

		m_ConfigData.m_fMaxSpeed = 389; // ~1400 km/h (subsonic)
		m_ConfigData.m_fCruiseSpeed = 278;
		m_ConfigData.m_fOptimalAltitude = 15000;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureComponents(IEntity owner)
	{
		// Configure flight physics
		FlightPhysicsComponent physics = FlightPhysicsComponent.Cast(owner.FindComponent(FlightPhysicsComponent));
		if (physics)
		{
			// Set values using reflection or direct access
			// Note: In actual implementation, you'd need to set these through the component's attributes
		}

		// Configure engine
		EngineComponent engine = EngineComponent.Cast(owner.FindComponent(EngineComponent));
		if (engine)
		{
			engine.SetMaxThrust(m_ConfigData.m_fMaxThrust);
			engine.SetMilitaryThrust(m_ConfigData.m_fMilitaryThrust);
			engine.SetOptimalAltitude(m_ConfigData.m_fOptimalAltitude);
		}

		// Configure thrust vectoring
		ThrustVectoringComponent thrustVectoring = ThrustVectoringComponent.Cast(owner.FindComponent(ThrustVectoringComponent));
		if (thrustVectoring)
		{
			if (m_ConfigData.m_bHasThrustVectoring)
			{
				thrustVectoring.Enable();
			}
			else
			{
				thrustVectoring.Disable();
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Getters
	AircraftConfigData GetConfigData() { return m_ConfigData; }
	AircraftPreset GetPreset() { return m_ePreset; }

	//------------------------------------------------------------------------------------------------
	// Setters
	void SetPreset(AircraftPreset preset)
	{
		m_ePreset = preset;
		ApplyPreset(preset);
	}
}
