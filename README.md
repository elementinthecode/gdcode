# Elements Tools

A standalone Geode mod for Geometry Dash **2.2081** (Geode **5.11.2**).

## Features
- **Input Buffer:** landing-mode jump presses are held until the player lands or the configured window expires. The in-level indicator is automatically shown whenever the feature is enabled.
- **Performance Optimization:** a conservative sprite draw fast-out skips only sprites that cannot contribute visible pixels (zero opacity, zero scale, or empty bounds).
- No FPS bypass and no custom physics tick rate.

## Build
Use Geode SDK 5.11.2 and build for Windows with CMake. GitHub Actions builds the Windows .geode artifact on each push and manual dispatch.

## Notes
This is an initial standalone implementation. Input buffering is intentionally limited to landing-based modes; it does not attempt speculative physics simulation for ship, wave, UFO, or swing.
