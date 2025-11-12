# Quick Start Guide - Advanced Flight Simulation

## 5-Minute Setup

### 1. Installation

Copy the mod folder to your Arma Reforger mods directory and enable it in Workbench.

### 2. Using Preset Aircraft

Two example aircraft are provided:

**F-35B VTOL Fighter** (`configs/vehicles/F35_VTOL_Fighter.et`):
- Full VTOL capability
- Thrust vectoring
- Stealth characteristics
- Max speed: ~2000 km/h

**F-16 Multirole Fighter** (`configs/vehicles/F16_Fighter.et`):
- Agile dogfighter
- Afterburner equipped
- Excellent maneuverability
- Max speed: ~2340 km/h

### 3. Basic Controls

#### Keyboard Controls (Default)
```
W/S         - Pitch (up/down)
A/D         - Roll (left/right)
Q/E         - Yaw (left/right)
Shift/Ctrl  - Throttle (increase/decrease)
Z           - Toggle afterburner
X           - Toggle VTOL mode (if available)
C           - Toggle thrust reversers
```

#### Mouse Controls
```
Mouse Y     - Pitch
Mouse X     - Roll
```

### 4. First Flight

1. **Start Engine**: Throttle to 10% (idle)
2. **Taxi**: Use throttle and yaw controls
3. **Takeoff**:
   - Full throttle (100%)
   - Speed to 250 km/h
   - Pull back (pitch up)
4. **Climb**: Maintain 15-20° pitch angle
5. **Level Flight**: Release pitch, trim to level
6. **Landing**:
   - Reduce speed to 300 km/h
   - Lower throttle gradually
   - Touch down at ~200 km/h
   - Apply brakes/thrust reversers

### 5. VTOL Operations (F-35B)

#### Vertical Takeoff:
1. Start at 10% throttle
2. Press **X** to activate VTOL mode
3. Wait for nozzle to rotate (2 seconds)
4. Increase throttle to 60-70%
5. Aircraft will hover
6. Pitch forward slightly to gain speed
7. Once above 80 km/h, press **X** again to exit VTOL

#### Vertical Landing:
1. Reduce speed below 100 km/h
2. Press **X** to enter VTOL mode
3. Reduce throttle to 50-60%
4. Use small pitch/yaw inputs to position
5. Reduce throttle slowly to descend
6. Touch down gently

### 6. Afterburner Usage

1. Increase throttle to 100%
2. Press **Z** to engage afterburner
3. Thrust increases by 50-70%
4. Fuel consumption doubles
5. Press **Z** again to disengage

---

## Creating Your First Custom Aircraft

### Option 1: Use a Preset

```xml
<AircraftConfiguration>
	<Preset>FIGHTER_JET</Preset>
</AircraftConfiguration>
```

Available presets:
- FIGHTER_JET (F-16 style)
- VTOL_FIGHTER (F-35B style)
- STEALTH_FIGHTER (F-22 style)
- HEAVY_FIGHTER (F-15 style)
- ATTACK_AIRCRAFT (A-10 style)
- DELTA_WING (Mirage style)
- LIGHT_AIRCRAFT (Cessna style)
- COMMERCIAL_JET (Boeing 737 style)
- BOMBER (B-1 style)

### Option 2: Custom Configuration

Copy an example `.et` file from `configs/vehicles/` and modify:

```xml
<!-- Adjust basic properties -->
<FlightPhysicsComponent>
	<Mass>YOUR_MASS</Mass>
	<WingArea>YOUR_WING_AREA</WingArea>
</FlightPhysicsComponent>

<!-- Adjust engine thrust -->
<EngineComponent>
	<MaxThrust>YOUR_THRUST</MaxThrust>
</EngineComponent>
```

---

## Common Tasks

### Make Aircraft Faster
1. Increase `MaxThrust` in EngineComponent
2. Reduce `DragCoefficient` in FlightPhysicsComponent
3. Add or increase `HasAfterburner`

### Make Aircraft More Maneuverable
1. Increase control surface `DeflectionRate`
2. Increase `MaxDeflection` on control surfaces
3. Add thrust vectoring
4. Reduce aircraft `Mass`

### Add VTOL Capability
```xml
<ThrustVectoringComponent>
	<NozzleType>SINGLE_NOZZLE</NozzleType>
	<MaxPitchDeflection>95</MaxPitchDeflection>
	<VTOLCapable>true</VTOLCapable>
</ThrustVectoringComponent>
```

### Improve Stability
1. Increase `InputSmoothing` (0.8-0.9)
2. Reduce control `Sensitivity` values
3. Increase control surface `MomentArm`
4. Move wings forward (closer to CoM)

---

## Understanding Key Values

### Mass vs. Thrust Ratio
```
Fighter jets:   1.0-1.5 (thrust ≥ weight)
Airliners:      0.25-0.35
Light aircraft: 0.15-0.25
```

Calculate: `Thrust-to-Weight = MaxThrust / (Mass * 9.81)`

### Wing Loading
```
Fighter jets:   300-400 kg/m²
Airliners:      600-700 kg/m²
Light aircraft: 50-100 kg/m²
```

Calculate: `Wing Loading = Mass / WingArea`

### Stall Speed (Approximate)
```
Vstall ≈ √(2 * Mass * 9.81 / (ρ * WingArea * MaxLiftCoefficient))

Where ρ = 1.225 kg/m³ (sea level air density)
```

---

## Troubleshooting Quick Fixes

**Aircraft falls on takeoff**:
- Increase `MaxLiftCoefficient` to 1.8+
- Increase `WingArea`
- Add more throttle

**Aircraft too sensitive**:
- Reduce `PitchSensitivity` and `RollSensitivity` to 0.7
- Increase `InputSmoothing` to 0.9

**VTOL won't activate**:
- Check `VTOLCapable` is `true`
- Ensure speed < 80 km/h
- Verify `MaxPitchDeflection` is 90+

**Engine too weak**:
- Increase `MaxThrust`
- Check `OptimalAltitude` matches flight altitude
- Enable `HasAfterburner`

**Can't turn**:
- Increase aileron/elevator `MaxDeflection` to 30
- Increase `DeflectionRate` to 60+
- Reduce aircraft speed

---

## Next Steps

1. Read full [DOCUMENTATION.md](DOCUMENTATION.md) for detailed information
2. Experiment with different presets
3. Create custom wing configurations
4. Try different engine types
5. Design unique aircraft with mixed control surfaces (elevons, canards)

---

## Tips for Best Results

✓ Start with a preset, then customize
✓ Test changes incrementally
✓ Keep thrust-to-weight ratio above 0.8 for fighters
✓ Use realistic values based on real aircraft
✓ Balance is key - don't make everything max
✓ VTOL requires practice - start with hovering
✓ Afterburner is for acceleration/combat, not cruise

---

## Example Flight Profile

**Fighter Jet Mission**:
```
1. Takeoff: Full throttle, rotate at 250 km/h
2. Climb: 80% throttle, 20° pitch to 10,000m
3. Cruise: 70% throttle, 400 km/h at optimal altitude
4. Combat: Afterburner, aggressive maneuvers, 350-500 km/h
5. Return: 70% throttle, descend at 10° nose-down
6. Landing: Approach at 300 km/h, touch down at 200 km/h
```

**VTOL Mission**:
```
1. Vertical takeoff: 70% throttle in VTOL mode
2. Transition: Pitch forward, gain speed to 100 km/h
3. Exit VTOL: Press X, nozzle returns to aft
4. Normal flight: Standard operations
5. Return: Slow to 80 km/h
6. Enter VTOL: Press X, nozzle rotates down
7. Vertical landing: Reduce throttle slowly to descend
```

---

Happy Flying! 🛩️
