# Ray Traced Lighting with Multiple Light Sources

**Code Name:** RayTracedMultipleLight

## Description

In this example, a scene with a directional light, four point lights and two moving spot lights is lit deterministically in the closest hit shader. Lights are kept in a storage buffer and each light type applies its own direction, distance attenuation and cone falloff, without shadows.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/RayTracedMultipleLight.png?raw=true)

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

- Evaluating multiple lights in a loop in the closest hit shader with Cook-Torrance BRDF in Vulkan ray tracing pipeline
- Showing lights with emissive scene objects (emissive color material component)

## Shader Status

| Shader Type                                                                              | Status             | Notes                |
|------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/RayTracedMultipleLight/glsl) | :white_check_mark: |                      |
| HLSL                                                                                     | :x:                | Will be implemented. |
| Slang                                                                                    | :x:                | Will be implemented. |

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
