# 3D Fluid Simulation

https://github.com/user-attachments/assets/63172b61-91ec-4b6a-b451-2434f10b8db2

https://github.com/user-attachments/assets/1f2253f3-4dde-46fc-85c1-3d5a6eed27f2

A real-time 3D water simulation written in C++ and Direct3D 11. Hundreds of thousands of particles are simulated on the GPU (SPH, using HLSL compute shaders) and drawn as a smooth, see-through water surface. The beach scene has a pirate ship you can drive that floats on the water and leaves a foam wake.

## Run it

You need Windows, a GPU that supports Direct3D 11, and Visual Studio with the C++ tools and CMake.

```
build.bat run
```

For the beach scene with the ship:

```
build\3d_fluid_simulation.exe --beach
```

For a plain tank of water (more particles = finer water):

```
build\3d_fluid_simulation.exe --particles 200000 --spacing 0.05
```

## Controls (beach scene)

- W / S: ship forward / reverse
- A / D: steer
- Left / Right arrow: move the wave paddle
- Mouse drag: orbit, scroll: zoom
- R: reset
