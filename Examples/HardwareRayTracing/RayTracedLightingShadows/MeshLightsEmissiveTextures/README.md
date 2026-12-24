# Mesh Lights with Emissive Textures

**Code Name:** MeshLightsEmissiveTextures

## Description

In this example, models with emissive texture and a TV screen showing an image light a closed room. A compute pass finds the emitting triangles and their flux; points are sampled on the emitters uniformly, by triangle flux with alias table, or by the brightness of the image on the TV screen.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/MeshLightsEmissiveTextures.png?raw=true)

## Controls

| Input   | Action                                                                               |
|---------|--------------------------------------------------------------------------------------|
| W/A/S/D | Move the camera                                                                      |
| Mouse   | Look around with the camera                                                          |
| Esc     | Close the window                                                                     |
| 1       | Uniform triangle selection                                                           |
| 2       | Triangle selection by flux (alias table)                                             |
| 3       | Texture importance sampling on the TV screen (flux selection on the other triangles) |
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
- Importance sampling a texture by walking down its mip chain and mapping the texel to the surface (affine UV mapping)

## Shader Status

| Shader Type                                                                                  | Status             | Notes                |
|----------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/MeshLightsEmissiveTextures/glsl) | :white_check_mark: |                      |
| HLSL                                                                                         | :x:                | Will be implemented. |
| Slang                                                                                        | :x:                | Will be implemented. |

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
