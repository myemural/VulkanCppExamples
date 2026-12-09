# Alpha-Tested Cutout Transparency with Any-Hit Shaders

**Code Name:** AnyHitCutout

## Description

In this example, the material that has opacity map is rendered with alpha-tested cutout transparency by an any-hit shader. The transparent geometry is not marked as opaque in the BLAS, so the any-hit shader is invoked for its hits; it reads the opacity texture and ignores the hits below the alpha cutout, so the rays continue through the holes.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/AnyHitCutout.png?raw=true)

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

- Building non-opaque geometries so the any-hit shader is invoked for their hits
- Adding an any-hit shader to a triangle hit group together with the closest-hit shader
- Alpha testing with an opacity texture using `ignoreIntersectionEXT` in the any-hit shader

## Shader Status

| Shader Type                                                                  | Status             | Notes                |
|------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/AnyHitCutout/glsl) | :white_check_mark: |                      |
| HLSL                                                                         | :x:                | Will be implemented. |
| Slang                                                                        | :x:                | Will be implemented. |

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
