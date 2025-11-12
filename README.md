# Advanced Flight Simulation for Arma Reforger

A comprehensive flight simulation system for Arma Reforger featuring realistic aerodynamics, configurable control surfaces, and advanced features like thrust vectoring.

## Features

- **Realistic Aerodynamics**: Full lift, drag, and force calculations
- **Configurable Wing Sections**: Define custom wing configurations
- **Control Surfaces**: Ailerons, elevators, rudders with realistic behavior
- **Thrust Vectoring**: F-35 style thrust vectoring for VTOL and enhanced maneuverability
- **Modular Architecture**: Component-based system for easy customization
- **Multi-Aircraft Support**: Configure different aircraft with unique characteristics

## Components

### Core Components

- **FlightPhysicsComponent**: Handles aerodynamics calculations and physics integration
- **WingComponent**: Manages wing sections with configurable properties
- **ControlSurfaceComponent**: Individual control surface (aileron, elevator, rudder)
- **ThrustVectoringComponent**: Advanced thrust vectoring system
- **EngineComponent**: Propulsion and power management
- **FlightControlInputComponent**: User input handling

## Installation

1. Copy this mod to your Arma Reforger mods directory
2. Enable the mod in Arma Reforger Workbench
3. Use the provided entity prefabs or create your own

## Configuration

### Aircraft Setup

See `configs/vehicles/` for example aircraft configurations.

### Wing Configuration

Wings can be configured with multiple sections:
- Root, mid, tip sections with different properties
- Individual lift and drag coefficients
- Stall characteristics

### Control Surfaces

Each control surface can be configured with:
- Maximum deflection angles
- Deflection rate
- Effectiveness coefficient
- Position on aircraft

### Thrust Vectoring

Configure thrust vectoring with:
- Maximum pitch/yaw angles
- Transition speed
- VTOL mode support

## Usage

Detailed usage instructions and examples can be found in the individual component files.

## License

MIT License - See LICENSE file for details
