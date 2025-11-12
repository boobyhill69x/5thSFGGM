# Advanced Flight Simulation System - Complete Documentation

## Table of Contents
1. [Overview](#overview)
2. [System Architecture](#system-architecture)
3. [Components Reference](#components-reference)
4. [Configuration Guide](#configuration-guide)
5. [Usage Examples](#usage-examples)
6. [Thrust Vectoring & VTOL](#thrust-vectoring--vtol)
7. [Advanced Features](#advanced-features)
8. [Troubleshooting](#troubleshooting)

---

## Overview

This flight simulation system provides a comprehensive, realistic aerodynamics simulation for Arma Reforger. It features:

- **Realistic Physics**: Full aerodynamic calculations including lift, drag, angle of attack
- **Configurable Wings**: Multi-section wings with individual properties
- **Control Surfaces**: Ailerons, elevators, rudders, canards, elevons
- **Thrust Vectoring**: F-35 style thrust vectoring with VTOL capability
- **Engine Simulation**: Multiple engine types with realistic performance curves
- **Modular Design**: Component-based architecture for easy customization

---

## System Architecture

### Component Hierarchy

```
Aircraft Entity
├── FlightPhysicsComponent (Core)
│   ├── Aerodynamics calculations
│   ├── Physics integration
│   └── Force/torque management
│
├── WingComponent (Multiple instances)
│   ├── Wing sections
│   ├── Lift/drag calculations
│   └── Stall characteristics
│
├── ControlSurfaceComponent (Multiple instances)
│   ├── Aileron (Left/Right)
│   ├── Elevator (Left/Right)
│   ├── Rudder
│   ├── Canard (Optional)
│   └── Elevon (Optional)
│
├── EngineComponent
│   ├── Thrust generation
│   ├── Fuel consumption
│   └── Afterburner
│
├── ThrustVectoringComponent (Optional)
│   ├── Nozzle control
│   ├── VTOL mode
│   └── Transition logic
│
├── FlightControlInputComponent
│   ├── User input handling
│   ├── Input smoothing
│   └── Control mode
│
└── AircraftConfiguration
    └── Preset configurations
```

---

## Components Reference

### 1. FlightPhysicsComponent

**Purpose**: Core physics engine handling all aerodynamic calculations and aircraft movement.

**Key Parameters**:
```
Mass: Aircraft mass in kg (affects inertia and G-loads)
WingArea: Total wing area in m² (affects lift generation)
DragCoefficient: Base drag coefficient (0.02-0.05 typical)
MaxLiftCoefficient: Maximum CL before stall (1.2-2.0 typical)
StallAngle: Angle of attack where stall occurs (12-20 degrees)
```

**Functions**:
- `CalculateAerodynamicForces()`: Computes lift and drag
- `CalculateLiftCoefficient(aoa)`: Returns CL based on angle of attack
- `IntegratePhysics()`: Updates position and rotation
- `GetAirspeed()`, `GetAltitude()`, `GetAngleOfAttack()`: Flight data getters

**Physics Model**:
```
Lift = 0.5 * ρ * v² * S * CL
Drag = 0.5 * ρ * v² * S * CD
```

---

### 2. WingComponent

**Purpose**: Represents a wing (or wing section) with configurable aerodynamic properties.

**Key Parameters**:
```
Side: LEFT, RIGHT, CENTER
Type: MAIN_WING, CANARD, HORIZONTAL_STABILIZER, etc.
TotalArea: Wing area in m²
AspectRatio: Wingspan² / Area (affects induced drag)
OswaldEfficiency: Efficiency factor (0.7-0.85 typical)
LiftCurveSlope: CL per radian of AoA (5.5 typical)
```

**Wing Sections**:
Each wing can have multiple sections (root, mid, tip) with:
- Individual span and chord dimensions
- Dihedral angle (upward angle)
- Sweep angle (backward angle)
- Twist/washout (tip AoA difference)
- Custom lift/drag multipliers

**Example Configuration**:
```cpp
WingSection root;
root.m_fSpan = 3.0;           // 3 meters
root.m_fRootChord = 3.0;      // 3 meters at root
root.m_fTipChord = 2.5;       // 2.5 meters at tip
root.m_fDihedral = 2;         // 2 degrees up
root.m_fSweep = 5;            // 5 degrees back
root.m_fTwist = -2;           // 2 degrees washout
```

---

### 3. ControlSurfaceComponent

**Purpose**: Individual control surface (aileron, elevator, rudder) that generates forces and torques.

**Control Surface Types**:
- `AILERON_LEFT` / `AILERON_RIGHT`: Roll control
- `ELEVATOR_LEFT` / `ELEVATOR_RIGHT`: Pitch control
- `RUDDER`: Yaw control
- `CANARD_LEFT` / `CANARD_RIGHT`: Forward pitch control
- `ELEVON_LEFT` / `ELEVON_RIGHT`: Combined pitch/roll (delta wings)

**Key Parameters**:
```
MaxDeflection: Maximum deflection angle in degrees (20-30 typical)
DeflectionRate: Speed of deflection in deg/s (40-70 typical)
Area: Surface area in m² (1.0-2.0 typical)
Effectiveness: Coefficient 0-1 (0.85-0.95 typical)
MomentArm: Distance from CoM in meters (5-7 typical)
Position: 3D position relative to center of mass
```

**Force Calculation**:
```
Force = q * S * CL
CL = 2π * deflection_angle * effectiveness
Torque = Force * MomentArm
```

---

### 4. ThrustVectoringComponent

**Purpose**: F-35 style thrust vectoring with VTOL capability.

**Nozzle Types**:
- `SINGLE_NOZZLE`: F-35B style (VTOL capable, 95° pitch range)
- `DUAL_NOZZLE`: Twin engine (25° pitch/yaw range)
- `THREE_BEARING_SWIVEL`: Advanced 3BSD (30° pitch/yaw range)

**Key Parameters**:
```
MaxPitchDeflection: Max pitch angle in degrees (95 for VTOL)
MaxYawDeflection: Max yaw angle in degrees (20-30)
DeflectionRate: Nozzle rotation speed in deg/s (30-50)
VTOLCapable: Enable VTOL functionality (bool)
VTOLTransitionSpeed: Max speed for VTOL transition (km/h)
VectoringEfficiency: Thrust efficiency when vectored (0.8-0.95)
```

**Operating Modes**:
1. **FLIGHT_MODE**: Standard flight with limited vectoring for maneuverability
2. **VTOL_MODE**: Nozzle at 90°, vertical flight capability
3. **TRANSITION_MODE**: Automatically manages nozzle rotation between modes

**VTOL Operation**:
```cpp
// Entering VTOL mode (nozzle rotates to 90°)
ToggleVTOLMode();

// VTOL mode provides:
// - Vertical thrust for hovering
// - Pitch/yaw vectoring for precise positioning
// - Lift fan simulation (F-35B style)
```

---

### 5. EngineComponent

**Purpose**: Propulsion system with realistic thrust curves and fuel consumption.

**Engine Types**:
- `TURBOFAN`: Modern efficient jet engine
- `TURBOJET`: Pure jet, high-speed optimized
- `TURBOPROP`: Propeller-driven, low-speed efficient
- `RAMJET`: High-speed only (Mach 2+)
- `ROCKET`: Space/missile propulsion

**Key Parameters**:
```
MaxThrust: Maximum thrust with afterburner (N)
MilitaryThrust: Max thrust without afterburner (N)
IdleThrust: Thrust at idle (N)
HasAfterburner: Enable afterburner (bool)
SpoolUpTime: Time to reach full thrust (seconds)
SpoolDownTime: Time to return to idle (seconds)
OptimalAltitude: Best performance altitude (meters)
FuelConsumptionMax: Fuel burn at max thrust (kg/hour)
```

**Thrust Calculation**:
Thrust is affected by:
- **Throttle position** (0-1 normal, 1-1.5 afterburner)
- **Altitude** (air density effect, optimal at configured altitude)
- **Airspeed** (ram air effect for turbojets, negative for turboprops)

**Performance Curves**:
```
Turbofan: Best at subsonic cruise speeds
Turbojet: Better at supersonic speeds
Turboprop: Best at low speeds (< 450 km/h)
Ramjet: Requires Mach 2+ to operate efficiently
```

---

### 6. FlightControlInputComponent

**Purpose**: Handles user input and translates it to control surface commands.

**Control Modes**:
- `ARCADE`: Simplified, responsive controls
- `SIMULATION`: Realistic flight model with inertia
- `HYBRID`: Balance between arcade and simulation

**Key Parameters**:
```
PitchSensitivity: Pitch input multiplier (0.5-2.0)
RollSensitivity: Roll input multiplier (0.5-2.0)
YawSensitivity: Yaw input multiplier (0.5-2.0)
ThrottleSensitivity: Throttle response (0.3-1.0)
Deadzone: Input deadzone radius (0.05-0.15)
InputSmoothing: Smoothing factor 0-1 (higher = smoother)
```

**Input Methods**:
- Keyboard
- Mouse (pitch/roll)
- Joystick/HOTAS
- Gamepad

---

### 7. AircraftConfiguration

**Purpose**: Preset configurations for different aircraft types.

**Available Presets**:
1. **FIGHTER_JET**: F-16/F-18 style multirole fighter
2. **STEALTH_FIGHTER**: F-22 style with thrust vectoring
3. **VTOL_FIGHTER**: F-35B style with VTOL
4. **HEAVY_FIGHTER**: Su-27/F-15 heavy air superiority
5. **ATTACK_AIRCRAFT**: A-10 style ground attack
6. **LIGHT_AIRCRAFT**: Cessna/trainer
7. **COMMERCIAL_JET**: Boeing 737 style
8. **DELTA_WING**: Mirage/Eurofighter style
9. **BOMBER**: B-1/B-2 strategic bomber
10. **CUSTOM**: User-defined configuration

---

## Configuration Guide

### Creating a New Aircraft

#### Step 1: Create Entity Prefab

Create a new `.et` file in `configs/vehicles/`:

```xml
<?xml version="1.0" encoding="utf-8"?>
<EntityTemplate version="2">
	<General>
		<Name>My Custom Fighter</Name>
		<Description>Custom aircraft configuration</Description>
	</General>

	<CustomComponents>
		<!-- Add components here -->
	</CustomComponents>
</EntityTemplate>
```

#### Step 2: Add Core Components

```xml
<FlightPhysicsComponent>
	<Mass>12000</Mass>
	<WingArea>35</WingArea>
	<DragCoefficient>0.023</DragCoefficient>
	<MaxLiftCoefficient>1.7</MaxLiftCoefficient>
	<StallAngle>15</StallAngle>
</FlightPhysicsComponent>

<EngineComponent>
	<Type>TURBOFAN</Type>
	<MaxThrust>150000</MaxThrust>
	<MilitaryThrust>100000</MilitaryThrust>
	<HasAfterburner>true</HasAfterburner>
</EngineComponent>
```

#### Step 3: Configure Wings

```xml
<WingComponent name="MainWingLeft">
	<Side>LEFT</Side>
	<Type>MAIN_WING</Type>
	<TotalArea>17.5</TotalArea>
	<AspectRatio>3.0</AspectRatio>
</WingComponent>

<WingComponent name="MainWingRight">
	<Side>RIGHT</Side>
	<Type>MAIN_WING</Type>
	<TotalArea>17.5</TotalArea>
	<AspectRatio>3.0</AspectRatio>
</WingComponent>
```

#### Step 4: Add Control Surfaces

```xml
<!-- Ailerons -->
<ControlSurfaceComponent name="AileronLeft">
	<Type>AILERON_LEFT</Type>
	<MaxDeflection>25</MaxDeflection>
	<Area>1.0</Area>
	<Position>-6 0 -2</Position>
	<MomentArm>6.0</MomentArm>
</ControlSurfaceComponent>

<!-- Elevators -->
<ControlSurfaceComponent name="ElevatorLeft">
	<Type>ELEVATOR_LEFT</Type>
	<MaxDeflection>30</MaxDeflection>
	<Area>1.3</Area>
	<Position>-3 0 -6</Position>
	<MomentArm>6.5</MomentArm>
</ControlSurfaceComponent>

<!-- Rudder -->
<ControlSurfaceComponent name="Rudder">
	<Type>RUDDER</Type>
	<MaxDeflection>30</MaxDeflection>
	<Area>1.8</Area>
	<Position>0 2 -7</Position>
	<MomentArm>7.0</MomentArm>
</ControlSurfaceComponent>
```

#### Step 5: Add Thrust Vectoring (Optional)

```xml
<ThrustVectoringComponent>
	<NozzleType>SINGLE_NOZZLE</NozzleType>
	<MaxPitchDeflection>95</MaxPitchDeflection>
	<VTOLCapable>true</VTOLCapable>
</ThrustVectoringComponent>
```

---

## Usage Examples

### Basic Flight

```cpp
// Get components
FlightPhysicsComponent physics = GetFlightPhysics();
FlightControlInputComponent input = GetFlightInput();

// Set controls
input.SetPitchInput(0.5);      // Pitch up
input.SetRollInput(-0.3);      // Roll left
input.SetThrottleInput(0.8);   // 80% throttle

// Read flight data
float speed = physics.GetAirspeed();
float altitude = physics.GetAltitude();
float aoa = physics.GetAngleOfAttack();
```

### VTOL Operations

```cpp
ThrustVectoringComponent vectoring = GetThrustVectoring();
FlightControlInputComponent input = GetFlightInput();

// Entering VTOL mode
if (speed < 80) // Below transition speed
{
	input.ToggleVTOLMode();
}

// VTOL hover
input.SetThrottleInput(0.6); // Adjust for hover thrust
input.SetPitchInput(0.1);    // Small forward movement
input.SetYawInput(0.2);      // Turn right

// Exiting VTOL mode
input.SetThrottleInput(0.9); // Increase forward speed
// System automatically transitions when speed > 80 km/h
input.ToggleVTOLMode();
```

### Afterburner Control

```cpp
EngineComponent engine = GetEngine();
FlightControlInputComponent input = GetFlightInput();

// Activate afterburner
input.ToggleAfterburner();

// Check status
if (engine.IsAfterburnerActive())
{
	Print("Afterburner ON");
	Print("Thrust: " + engine.GetActualThrust() + " N");
	Print("Fuel consumption: " + engine.GetFuelConsumption() + " kg/h");
}
```

### Custom Wing Configuration

```cpp
WingComponent wing = GetMainWing();

// Clear default sections
wing.ClearSections();

// Add custom sections
WingSection root = new WingSection();
root.m_fSpan = 4.0;
root.m_fRootChord = 3.5;
root.m_fTipChord = 3.0;
root.m_fDihedral = 3;
root.m_fSweep = 10;
root.m_fTwist = -1;
wing.AddSection(root);

WingSection tip = new WingSection();
tip.m_fSpan = 3.0;
tip.m_fRootChord = 3.0;
tip.m_fTipChord = 1.5;
tip.m_fDihedral = 5;
tip.m_fSweep = 15;
tip.m_fTwist = -3;
wing.AddSection(tip);
```

---

## Thrust Vectoring & VTOL

### F-35B Style VTOL System

The system simulates the F-35B's innovative three-bearing swivel nozzle and lift fan system:

**Components**:
1. **Main Engine Nozzle**: Rotates 95° from horizontal to vertical
2. **Lift Fan** (simulated): Provides forward vertical thrust
3. **Roll Control Nozzles** (simulated): Wingtip reaction control

**Operation Sequence**:

```
1. Approach hover point at < 80 km/h
2. Activate VTOL mode
3. Nozzle rotates to 90° (downward)
4. Lift fan engages
5. Aircraft transitions to hover
6. Use pitch/yaw inputs for positioning
7. Increase throttle and speed to exit VTOL
8. Nozzle rotates back to 0° (aft)
```

**Control in VTOL Mode**:
- **Throttle**: Vertical thrust (hover at ~60%)
- **Pitch**: Forward/backward translation
- **Roll**: Left/right translation
- **Yaw**: Rotation

---

## Advanced Features

### Stall Characteristics

The system models realistic stall behavior:

```
Pre-stall (AoA < StallAngle):
	CL = LiftCurveSlope * AoA (linear)

Post-stall (AoA > StallAngle):
	CL decays exponentially
	Increased drag
	Reduced control authority
```

**Recovery**: Reduce angle of attack below stall angle.

### Induced Drag

Lift-dependent drag is calculated using:

```
CDi = CL² / (π * e * AR)

Where:
	CDi = Induced drag coefficient
	CL = Lift coefficient
	e = Oswald efficiency factor
	AR = Aspect ratio
```

### Compressibility Effects

At high speeds (near Mach 1):
- Drag increases significantly
- Control effectiveness may reduce
- Engine performance affected

### Ground Effect

When flying close to the ground (< wingspan):
- Increased lift
- Reduced induced drag
- More efficient flight

---

## Troubleshooting

### Aircraft Won't Take Off

**Check**:
1. Throttle at 80%+ for takeoff
2. Rotate at appropriate speed (~150 km/h for fighters)
3. Sufficient wing area and lift coefficient
4. Engine thrust adequate for aircraft mass

### Unstable Flight

**Solutions**:
1. Reduce control sensitivity
2. Increase input smoothing (0.8-0.9)
3. Check center of gravity (wing position)
4. Verify control surface moment arms

### VTOL Mode Issues

**Check**:
1. Speed below transition threshold (< 80 km/h)
2. Thrust sufficient for aircraft weight
3. ThrustVectoringComponent configured correctly
4. VTOLCapable = true

### Poor Performance

**Optimize**:
1. Reduce drag coefficient
2. Increase engine thrust
3. Optimize wing design (aspect ratio)
4. Check altitude (should be near optimal altitude)

---

## Performance Tips

### Fuel Efficiency
- Cruise at optimal altitude
- Use ~70-80% throttle for cruise
- Avoid excessive maneuvering
- Disable afterburner during cruise

### Maximum Speed
- Climb to optimal altitude or higher
- Engage afterburner
- Dive for transonic/supersonic speeds
- Reduce angle of attack

### Maximum Maneuverability
- Medium speed (350-450 km/h)
- Altitude 3000-8000m
- Maximum control deflections
- Use thrust vectoring if available

---

## API Quick Reference

### FlightPhysicsComponent
```cpp
void SetPitchInput(float value)        // -1 to 1
void SetRollInput(float value)         // -1 to 1
void SetYawInput(float value)          // -1 to 1
void SetThrottleInput(float value)     // 0 to 1
float GetAirspeed()                    // m/s
float GetAltitude()                    // meters
float GetAngleOfAttack()               // degrees
vector GetVelocity()                   // m/s vector
```

### EngineComponent
```cpp
float GetThrust(throttle, airspeed, altitude)
void SetThrottle(float value)
void ActivateAfterburner()
void DeactivateAfterburner()
bool IsAfterburnerActive()
float GetEngineRPM()
```

### ThrustVectoringComponent
```cpp
void ToggleVTOLMode(float currentSpeed)
void ActivateVTOLMode(bool activate)
bool IsVTOLMode()
float GetCurrentPitchAngle()
float GetThrustEfficiency()
```

### WingComponent
```cpp
void AddSection(WingSection section)
void RemoveSection(int index)
void ConfigureAsMainWing()
void ConfigureAsDeltaWing()
float GetTotalArea()
```

---

## License

MIT License - Free to use and modify

## Support

For issues, questions, or contributions, please refer to the project repository.
