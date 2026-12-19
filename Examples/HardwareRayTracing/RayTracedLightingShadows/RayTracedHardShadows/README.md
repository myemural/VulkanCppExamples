# Ray Traced Hard Shadows with Directional Light

**Code Name:** RayTracedHardShadows

## Description

In this example, hard shadows of a directional light are created with shadow rays. The closest hit shader traces a second ray from the hit point towards the light; the ray stops at the first hit and skips the closest hit shaders, and a separate miss shader reports that the light is visible.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/RayTracedHardShadows.png?raw=true)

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

- Tracing shadow rays from the closest hit shader (ray recursion depth 2)
- Using `gl_RayFlagsTerminateOnFirstHitEXT` and `gl_RayFlagsSkipClosestHitShaderEXT` ray flags for visibility tests
- Adding a second miss shader for the shadow rays and selecting it with the miss index
- Using a separate payload location for the shadow rays
- Avoiding self-intersection by offsetting the ray origin along the geometric normal

## Shader Status

| Shader Type                                                                            | Status             | Notes                |
|----------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/RayTracedHardShadows/glsl) | :white_check_mark: |                      |
| HLSL                                                                                   | :x:                | Will be implemented. |
| Slang                                                                                  | :x:                | Will be implemented. |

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
