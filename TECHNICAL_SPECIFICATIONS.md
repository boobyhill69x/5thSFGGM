# Technical Specifications - Flight Simulation System

## Physics Model

### Aerodynamics Equations

#### Lift Force
```
L = 0.5 * ρ * V² * S * CL

Where:
  L  = Lift force (Newtons)
  ρ  = Air density (kg/m³)
  V  = Airspeed (m/s)
  S  = Wing area (m²)
  CL = Lift coefficient (dimensionless)
```

#### Drag Force
```
D = 0.5 * ρ * V² * S * CD

CD = CD0 + CDi
CD0 = Parasitic drag coefficient
CDi = CL² / (π * e * AR)  [Induced drag]

Where:
  e  = Oswald efficiency factor (0.7-0.85)
  AR = Aspect ratio (b²/S)
```

#### Lift Coefficient Model
```
Pre-stall (α < αstall):
  CL = CLα * α
  CLα = Lift curve slope (~5.5 per radian for typical aircraft)

Post-stall (α > αstall):
  CL = CLmax * exp(-(α - αstall) / 8)
  Exponential decay after stall
```

#### Angle of Attack Calculation
```
α = arctan(Vvertical / Vhorizontal)

More precisely:
α = arccos(forward · velocity_normalized)
Sign determined by up · velocity_normalized
```

### Air Density Model
```
ρ(h) = ρ0 * exp(-h / H)

Where:
  ρ0 = 1.225 kg/m³ (sea level)
  h  = Altitude (meters)
  H  = Scale height (~8500m)
```

### Engine Thrust Model

#### Altitude Effect
```
Thrust(h) = Thrust0 * ρ(h) / ρ0

For optimal altitude:
Thrust(h) = Thrust0 * (1 - |h - hopt| / hopt * (1 - ε))

Where:
  hopt = Optimal altitude
  ε    = Efficiency at optimal altitude
```

#### Airspeed Effect (Turbofan)
```
For V < 300 knots:
  Thrust_factor = 1.0

For 300 < V < 500 knots:
  Thrust_factor = 1.0 - (V - 300) / 200 * 0.15

For V > 500 knots:
  Thrust_factor = 0.85
```

#### Afterburner
```
Thrust_AB = Military_Thrust + (Max_Thrust - Military_Thrust) * AB_fraction
AB_fraction = (Throttle - 1.0) * 2.0  [for throttle 1.0-1.5]

Fuel_consumption_AB = Fuel_base * 2.5
```

### Thrust Vectoring

#### Nozzle Deflection
```
Vectored_Direction = Rotate(Thrust_Direction, pitch_angle, yaw_angle)

Pitch rotation (around lateral axis):
  x' = x * cos(θ) + y * sin(θ)
  y' = -x * sin(θ) + y * cos(θ)

Yaw rotation (around vertical axis):
  x' = x * cos(ψ) - z * sin(ψ)
  z' = x * sin(ψ) + z * cos(ψ)
```

#### Thrust Efficiency Loss
```
Total_deflection = √(pitch² + yaw²)
Max_deflection = √(pitch_max² + yaw_max²)

Efficiency_loss = (Total_deflection / Max_deflection) * (1 - Base_efficiency)
Thrust_actual = Thrust_base * (1 - Efficiency_loss)
```

### Control Surfaces

#### Force Generation
```
F = q * S * CL
CL = 2π * δ * η

Where:
  q = Dynamic pressure = 0.5 * ρ * V²
  S = Surface area
  δ = Deflection angle (radians)
  η = Effectiveness coefficient
```

#### Torque Generation
```
τ = F * L

Where:
  L = Moment arm (distance from center of mass)

For roll (ailerons):
  τx = F_left * L - F_right * L

For pitch (elevators):
  τy = F * L

For yaw (rudder):
  τz = F * L
```

### Physics Integration

#### Velocity Update (Euler Integration)
```
a = ΣF / m
v(t+Δt) = v(t) + a * Δt

Where:
  ΣF = Lift + Drag + Thrust + Gravity
```

#### Position Update
```
p(t+Δt) = p(t) + v(t) * Δt
```

#### Angular Velocity Update
```
α_angular = τ / I
ω(t+Δt) = ω(t) + α_angular * Δt

Where:
  I = Moment of inertia tensor
  Simplified: I = [Ix, Iy, Iz]
  Ix = m * k_x  (roll axis)
  Iy = m * k_y  (pitch axis)
  Iz = m * k_z  (yaw axis)
```

#### Rotation Update
```
θ(t+Δt) = θ(t) + ω(t) * Δt

With angular damping:
ω(t+Δt) = ω(t+Δt) * 0.98
```

## Component Data Structures

### WingSection
```cpp
class WingSection {
    float span;           // Meters
    float rootChord;      // Meters
    float tipChord;       // Meters
    float liftMultiplier; // 0-1+
    float dragMultiplier; // 0-1+
    float stallAngle;     // Degrees
    vector position;      // Relative to wing root
    float dihedral;       // Degrees (upward angle)
    float sweep;          // Degrees (backward angle)
    float twist;          // Degrees (washout)

    float Area = 0.5 * (rootChord + tipChord) * span;
    float AspectRatio = span² / Area;
    float MeanChord = (rootChord + tipChord) / 2;
}
```

### Aircraft State
```cpp
struct FlightState {
    // Position and orientation
    vector position;        // World coordinates (m)
    vector rotation;        // Euler angles (deg): [pitch, yaw, roll]

    // Linear motion
    vector velocity;        // m/s
    float airspeed;         // m/s
    float groundspeed;      // m/s

    // Angular motion
    vector angularVelocity; // rad/s: [roll_rate, pitch_rate, yaw_rate]

    // Aerodynamic state
    float angleOfAttack;    // degrees
    float sideslipAngle;    // degrees
    float dynamicPressure;  // Pa

    // Performance
    float altitude;         // m
    float verticalSpeed;    // m/s
    float gForce;           // g
}
```

## Performance Characteristics

### Typical Values by Aircraft Type

#### Fighter Jet (F-16 style)
```
Mass:              9,500 kg
Wing Area:         27.9 m²
Wing Loading:      340 kg/m²
Thrust:            127,000 N
T/W Ratio:         1.36
Max Speed:         650 m/s (Mach 2.0)
Stall Speed:       80 m/s
Service Ceiling:   15,000 m
Max G-Load:        9g
```

#### VTOL Fighter (F-35B style)
```
Mass:              14,500 kg
Wing Area:         42.7 m²
Wing Loading:      340 kg/m²
Thrust:            191,000 N
T/W Ratio:         1.34
Max Speed:         556 m/s (Mach 1.6)
Stall Speed:       85 m/s
Service Ceiling:   15,000 m
VTOL Thrust:       180,000 N
```

#### Commercial Jet (737 style)
```
Mass:              42,000 kg
Wing Area:         122 m²
Wing Loading:      344 kg/m²
Thrust:            240,000 N (2x120kN)
T/W Ratio:         0.58
Cruise Speed:      231 m/s (Mach 0.78)
Stall Speed:       70 m/s
Service Ceiling:   12,500 m
```

### Stall Speeds by Configuration

#### Clean (no flaps)
```
Vstall = √(2 * W / (ρ * S * CLmax))

Fighter (CLmax = 1.8):     ~80 m/s
Airliner (CLmax = 1.5):    ~90 m/s
Light aircraft (CLmax = 1.5): ~35 m/s
```

#### Landing Configuration (flaps extended)
```
CLmax increased by 40-80%
Vstall reduced by 15-30%
```

## Control Authority

### Pitch Control (Elevators)
```
Pitch acceleration = Elevator_torque / Iy

Typical values:
  Δδe = ±30° (deflection range)
  Rate = 50°/s (deflection rate)
  Pitch_rate = 15-30°/s (sustained)
  Time_to_90° = 3-6 seconds
```

### Roll Control (Ailerons)
```
Roll acceleration = Aileron_torque / Ix

Typical values:
  Δδa = ±25° (deflection range)
  Rate = 60-70°/s (deflection rate)
  Roll_rate = 180-360°/s (sustained)
  Time_to_360° = 1-2 seconds
```

### Yaw Control (Rudder)
```
Yaw acceleration = Rudder_torque / Iz

Typical values:
  Δδr = ±30° (deflection range)
  Rate = 40-50°/s (deflection rate)
  Yaw_rate = 10-20°/s (sustained)
```

## Stability Derivatives

### Static Stability
```
Cmα < 0  (Pitch stability)
Cnβ > 0  (Directional stability)
Clβ < 0  (Lateral stability)

Where:
  Cmα = ∂Cm/∂α (pitch moment due to AoA)
  Cnβ = ∂Cn/∂β (yaw moment due to sideslip)
  Clβ = ∂Cl/∂β (roll moment due to sideslip)
```

### Dynamic Stability
```
Damping ratios:
  Pitch: ζ ≈ 0.3-0.7 (short period)
  Roll:  ζ ≈ 0.8-1.0 (well damped)
  Yaw:   ζ ≈ 0.1-0.3 (dutch roll)
```

## Computational Performance

### Update Frequencies
```
Physics integration:  60 Hz (every frame at 60 FPS)
Control updates:      60 Hz
Input processing:     60 Hz
Aerodynamics:         60 Hz
```

### Computational Complexity
```
FlightPhysicsComponent:      O(n) where n = number of surfaces
  - Per frame: ~100 floating point operations
  - Includes: 6 force calculations, 3 torque calculations

WingComponent:               O(m) where m = number of sections
  - Per section: ~50 operations

ControlSurfaceComponent:     O(1)
  - Per surface: ~30 operations

Total per frame:             ~500-1000 operations
Estimated CPU time:          0.05-0.1 ms per aircraft
```

## Coordinate Systems

### World Space
```
X: East
Y: Up
Z: North
Origin: Sea level at (0, 0, 0)
```

### Aircraft Body Space
```
X: Forward (nose direction)
Y: Right (right wing)
Z: Down (towards ground)
Origin: Center of mass
```

### Transformations
```
World to Body:
  Rotate by -yaw, -pitch, -roll

Body to World:
  Rotate by roll, pitch, yaw
```

## Validation

### Test Cases

#### Level Flight Test
```
Given:
  Altitude = 5000m
  Speed = 250 m/s
  AoA = 2°

Expected:
  Lift = Weight (balanced)
  Vertical_acceleration ≈ 0
  Altitude_change < 10m over 60s
```

#### Stall Test
```
Given:
  Initial_speed = 250 m/s
  Pitch_up to AoA = 20° (post-stall)

Expected:
  Lift_loss > 40%
  Nose_drop (pitch down moment)
  Speed_decay until stall recovery
```

#### VTOL Hover Test
```
Given:
  Throttle = 65%
  VTOL_mode = true
  Nozzle_angle = 90°

Expected:
  Vertical_thrust ≈ Weight
  Altitude_change < 2m over 30s
  Position_drift < 5m over 30s
```

## Configuration Limits

### Safe Ranges
```
Mass:              500 - 200,000 kg
Wing Area:         10 - 500 m²
Thrust:            5,000 - 1,000,000 N
Drag Coefficient:  0.015 - 0.050
Lift Coefficient:  0.8 - 2.5
Stall Angle:       10 - 25 degrees
Max Speed:         50 - 800 m/s
Service Ceiling:   1,000 - 25,000 m
```

### Recommended Ratios
```
Thrust-to-Weight:
  Fighters:         1.0 - 1.5
  Transports:       0.25 - 0.35
  General aviation: 0.15 - 0.25

Wing Loading:
  Fighters:         300 - 450 kg/m²
  Transports:       500 - 700 kg/m²
  General aviation: 50 - 150 kg/m²

Aspect Ratio:
  High performance: 2.5 - 4.0
  Transports:       7.0 - 12.0
  General aviation: 6.0 - 8.0
```

## Known Limitations

1. **Compressibility**: No transonic drag rise modeling
2. **Ground Effect**: Not currently implemented
3. **Wake Turbulence**: Not modeled
4. **Propeller Effects**: Simplified for turboprops
5. **Supersonic Flight**: Drag model simplified above Mach 1
6. **Control Coupling**: Simplified cross-coupling effects
7. **Flexible Structures**: Rigid body assumption

## Future Enhancements

Potential additions:
- Ground effect modeling
- Compressibility effects (Mach number dependent)
- Propeller wash effects
- Wake vortex simulation
- Flexible wing dynamics
- Advanced FCS (Fly-by-wire) simulation
- Weather effects (wind, turbulence)
- Icing effects
- Structural load limits
- Landing gear dynamics

---

## References

### Aerodynamics
- Anderson, J.D. "Introduction to Flight" (8th Ed.)
- McCormick, B.W. "Aerodynamics, Aeronautics, and Flight Mechanics"

### Flight Dynamics
- Stevens, B.L. & Lewis, F.L. "Aircraft Control and Simulation"
- Etkin, B. & Reid, L.D. "Dynamics of Flight"

### Engine Performance
- Mattingly, J.D. "Elements of Propulsion"
- Cumpsty, N. "Jet Propulsion" (3rd Ed.)

---

**Last Updated**: 2025-11-12
**Version**: 1.0.0
