# Emissive Mesh Lights with Flux-Weighted Triangle

**Code Name:** EmissiveMeshLights

## Description

In this example, models with emissive textures light placed in a closed room. A compute pass finds the flux of every triangle, then a triangle of an emitter is selected uniformly or by its flux with an alias table.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/EmissiveMeshLights.png?raw=true)

## Controls

| Input   | Action                                                                               |
|---------|--------------------------------------------------------------------------------------|
| W/A/S/D | Move the camera                                                                      |
| Mouse   | Look around with the camera                                                          |
| Esc     | Close the window                                                                     |
| 1       | Uniform triangle selection                                                           |
| 2       | Triangle selection by flux (alias table)                                             |
| B       | Turn the bilateral filter on/off                                                     |
| R       | Doubles the samples per pixel for each light (max 64)                                |
| F       | Halve the samples per pixel for each light (min 1)                                   |

## Application Parameters

### Settings

| Parameter / Key                | Type              | Usage in Code                   | Description                         | Default Value |
|--------------------------------|-------------------|---------------------------------|-------------------------------------|---------------|
| AppSettings.ClearColor         | VkClearColorValue | AppSettings::ClearColor         | Background color of the screen      |               |
| AppSettings.MouseSensitivity   | float             | AppSettings::MouseSensitivity   | Mouse sensitivity value             |               |
| AppSettings.CameraSpeed        | float             | AppSettings::CameraSpeed        | Speed of the camera                 |               |

## Learning Objectives

- Finding the emitters of a scene with a compute pass (flux of every triangle, zero flux triangles are skipped)
- Approximating the average of an emissive texture over a triangle
- Building an alias table on the CPU (Vose's method) and selecting a triangle in O(1) on the CPU
- Comparing uniform and flux-weighted triangle selection at the same sample count

## Shader Status

| Shader Type                                                                          | Status             | Notes                |
|--------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/EmissiveMeshLights/glsl) | :white_check_mark: |                      |
| HLSL                                                                                 | :x:                | Will be implemented. |
| Slang                                                                                | :x:                | Will be implemented. |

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
