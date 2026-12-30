# Stochastic Light Selection for Many Shadowed Lights

**Code Name:** StochasticLightSelection

## Description

In this example, many lanterns and colored area lights on the walls light a large room. Every sample first selects one light by its flux, then a triangle of the light by its flux and then a point on the triangle, so the cost of a pixel doesn’t grow with the light count.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/StochasticLightSelection.png?raw=true)

## Controls

| Input   | Action                                 |
|---------|----------------------------------------|
| W/A/S/D | Move the camera                        |
| Mouse   | Look around with the camera            |
| Esc     | Close the window                       |
| R       | Doubles the samples per pixel (max 64) |
| F       | Halve the samples per pixel (min 1)    |

## Application Parameters

### Settings

| Parameter / Key                | Type              | Usage in Code                   | Description                         | Default Value |
|--------------------------------|-------------------|---------------------------------|-------------------------------------|---------------|
| AppSettings.ClearColor         | VkClearColorValue | AppSettings::ClearColor         | Background color of the screen      |               |
| AppSettings.MouseSensitivity   | float             | AppSettings::MouseSensitivity   | Mouse sensitivity value             |               |
| AppSettings.CameraSpeed        | float             | AppSettings::CameraSpeed        | Speed of the camera                 |               |

## Learning Objectives

- Selecting one light for every sample by its flux with an alias table, instead of sampling every light
- Combining the probabilities of the light, triangle and point selections into one area density
- Using the same flux pass for the mesh lights and the area lights
- Keeping the cost of a pixel constant (one shadow ray for each sample) while the light count grows

## Shader Status

| Shader Type                                                                                | Status             | Notes                |
|--------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/StochasticLightSelection/glsl) | :white_check_mark: |                      |
| HLSL                                                                                       | :x:                | Will be implemented. |
| Slang                                                                                      | :x:                | Will be implemented. |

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
