# waves-opengl

This project presents a real-time, GPU accelerated ocean simulation based on the Tessendorf wave model, implemented in C++ with the help of OpenGL 4.5 Direct State Access. The simulation runs entirely on the GPU by using a multi-stage compute shader pipeline, which consists of the initial Phillips spectrum generation, time evolution, a 2D separable Inverse Fast Fourier Transform, displacement and normal map assembly, and a Jacobian based foam simulation. For rendering, the ocean surface combines normal mapping, cubemap skybox reflections, Schlick Fresnel blending, Blinn-Phong sun specular highlights, and approximated subsurface scattering.

## Simulation parameters

- `L`: World-space size of a single ocean wave patch in meters.
- `windAngleDeg`: Wind propagation direction angle in degrees.
- `windSpeed`: Wind velocity in m/s.
- `amplitude`: Phillips spectrum scaling constant $A$.
- `smallWaveCutoff`: Minimum wavelength threshold in meters used to damp high-frequency waves.
- `seed`: Seed for the random number generator used to create the initial spectrum.
- `timeScale`: Multiplier controlling the speed of simulation time progression.
- `pauseTime`: Boolean flag to pause or resume simulation.
- `choppiness`: Horizontal displacement factor $\lambda$ producing sharper wave crests.
- `heightScale`: Vertical multiplier applied to the final wave height displacement.
- `tileScale`: Number of repeated wave patch tiles along each axis.
- `foamBias`: Jacobian determinant threshold at which foam begins to form.
- `foamStrength`: Intensity multiplier applied to newly generated foam.
- `foamDecay`: Rate per second at which accumulated persistent foam fades out.
- `sunElevationDeg`: Sun elevation angle above the horizon in degrees.
- `sunAzimuthDeg`: Sun compass direction angle around the vertical axis in degrees.
- `sunColor`: RGB color of the directional sunlight.
- `deepColor`: Base RGB color of deep water seen at steep viewing angles.
- `scatterColor`: RGB color used for approximated subsurface scattering near wave crests.
- `specPower`: Blinn-Phong specular exponent controlling the sharpness of sun reflections.
- `specStrength`: Intensity multiplier for the directional sun specular highlight.

## Controls

| Input | Action |
| :--- | :--- |
| **W / S** | Move forward / backward |
| **A / D** | Move left / right |
| **E** | Move up |
| **Q** | Move down |
| **Left Shift** | Speed boost (2.5× movement speed) |
| **Left Mouse Button (hold + drag)** | Look around (yaw and pitch) |
