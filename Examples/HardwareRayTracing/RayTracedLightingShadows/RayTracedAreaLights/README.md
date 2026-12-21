# Simulating Ray Traced Area Lights with Different Sampling Techniques

**Code Name:** RayTracedAreaLights

## Description

In this example, a room is lit by rectangular and spherical area lights near the walls and on the ceiling. The lights are ordinary scene objects with an emissive material, and closest hit shader estimates the light of each one with Monte Carlo sampling on the triangles of its mesh (no shadows). Sample points come from white noise, a low-discrepancy sequence (R2) or a blue noise texture, and the samples per pixel can be changed to compare the noise of the techniques.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/RayTracedAreaLights.jpg?raw=true)

## Controls

| Input   | Action                                                 |
|---------|--------------------------------------------------------|
| W/A/S/D | Move the camera                                        |
| Mouse   | Look around with the camera                            |
| Esc     | Close the window                                       |
| 1       | White noise sampling                                   |
| 2       | Low-discrepancy (R2) sampling                          |
| 3       | Blue noise sampling                                    |
| R       | Doubles the samplies per pixel for each light (max 64) |
| F       | Halve the samples per pixel for each light (min 1)     |

## Application Parameters

### Settings

| Parameter / Key                | Type              | Usage in Code                   | Description                         | Default Value |
|--------------------------------|-------------------|---------------------------------|-------------------------------------|---------------|
| AppSettings.ClearColor         | VkClearColorValue | AppSettings::ClearColor         | Background color of the screen      |               |
| AppSettings.MouseSensitivity   | float             | AppSettings::MouseSensitivity   | Mouse sensitivity value             |               |
| AppSettings.CameraSpeed        | float             | AppSettings::CameraSpeed        | Speed of the camera                 |               |

## Learning Objectives

- Treating area lights as ordinary scene objects with an emissive material (no light shape parameters)
- Monte Carlo estimation of direct lighting by sampling points on the light surface (area density to solid angle conversation)
- Applying white noise (PCG hash), low-discrepancy (R2 sequence with per-pixel rotation) and blue noise sampling techniques
- Changing samples per pixel (SPP) at runtime and comparing the noise of the techniques

## Shader Status

| Shader Type                                                                           | Status             | Notes                |
|---------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/RayTracedAreaLights/glsl) | :white_check_mark: |                      |
| HLSL                                                                                  | :x:                | Will be implemented. |
| Slang                                                                                 | :x:                | Will be implemented. |

## Theoretical Background

None

## Extensions Used

### Instance

Window system-dependent extensions:
- VK_KHR_surface
- VK_KHR_win32_surface (Windows)

### Device

- VK_KHR_swapchain
- VK_KHR_acceleration_structure
- VK_KHR_ray_tracing_pipeline
- VK_KHR_ray_query
- VK_KHR_deferred_host_operations
