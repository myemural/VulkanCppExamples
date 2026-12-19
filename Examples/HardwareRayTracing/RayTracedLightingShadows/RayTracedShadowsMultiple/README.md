# Ray Traced Hard Shadows with Multiple Light Sources and Instance Masks

**Code Name:** RayTracedShadowsMultiple

## Description

In this example, a directional light, multiple point lights and multiple moving spotlights cast hard shadows with shadow rays. The closest hit shader traces one shadow ray for each light that reaches the light hit point; rays towards point and spotlights are limited with the distance to the light. Light indicators get an instance mask which the shadow rays cull, because the lights are inside them.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/RayTracedShadowsMultiple.png?raw=true)

## Controls

| Input   | Action                                                     |
|---------|------------------------------------------------------------|
| W/A/S/D | Move the camera                                            |
| Mouse   | Look around with the camera                                |
| Esc     | Close the window                                           |

## Application Parameters

### Settings

| Parameter / Key                | Type              | Usage in Code                   | Description                         | Default Value |
|--------------------------------|-------------------|---------------------------------|-------------------------------------|---------------|
| AppSettings.ClearColor         | VkClearColorValue | AppSettings::ClearColor         | Background color of the screen      |               |
| AppSettings.MouseSensitivity   | float             | AppSettings::MouseSensitivity   | Mouse sensitivity value             |               |
| AppSettings.CameraSpeed        | float             | AppSettings::CameraSpeed        | Speed of the camera                 |               |

## Learning Objectives

- Tracing one shadow ray for each light from the light buffer in the closest hit shader
- Limiting the shadow rays with the distance to point lights and spotlights
- Skipping the shadow rays of the lights which can't contribute
- Excluding objects from the shadow rays with instance masks and the cull mask of the ray

## Shader Status

| Shader Type                                                                                | Status             | Notes                |
|--------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/RayTracedShadowsMultiple/glsl) | :white_check_mark: |                      |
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
