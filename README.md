# Engine Upc

This is a 3D engine written in C++ using DirectX 12. for educational purposes.

## Project structure
The project is structured as follows:
- Source: Contains the source code for the engine.
- Source/dx12: Contains the DirectX 12 specific code for the engine.
- Source/3rParty: Contains vendored third party libraries used by the engine that are not managed by vcpkg.
- Game: Contains the assets for the engine to run
- CMakeLists.txt: Contains the build configuration for the engine

## Getting Started
To build the engine you need to have cmake, a MSVC C++ compiler and vcpkg.

To get started, clone the repository and with the submodules using git:
````
git clone --recurse-submodules https://github.com/E0038/UpcEngine.git
vcpkg install
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=<PATH to VCPKG>\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
````

## Notes

### Camera controls

- **Keyboard**: WASD or Arrow keys to move, Shift to increase speed, Ctrl to look around. "f" to focus on the texture object 
- **Mouse**: scroll wheel to zoom.
- **Gamepad**: Left stick to move, right stick to look around, triggers to zoom in/out.


