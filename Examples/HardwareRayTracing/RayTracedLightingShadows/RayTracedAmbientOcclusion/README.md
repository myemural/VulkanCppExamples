# Ray Traced Ambient Occlusion with À-Trous Wavelet Filter Denoising

**Code Name:** RayTracedAmbientOcclusion

## Description

In this example, short ambient occlusion rays darken the ambient light in corners and creases, next to the soft shadows of the area lights. Direct light and ambient occlusion are denoised separately with an edge-avoiding a-trous wavelet filter, the bilateral filter is kept flor comparison.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/RayTracedAmbientOcclusion.png?raw=true)

## Controls

| Input   | Action                                                   |
|---------|----------------------------------------------------------|
| W/A/S/D | Move the camera                                          |
| Mouse   | Look around with the camera                              |
| Esc     | Close the window                                         |
| B       | Change the denoiser (off / bilateral / a-trous)          |
| V       | Switch between the final image and the ambient occlusion |
| R       | Doubles the samples per pixel for each light (max 64)    |
| F       | Halve the samples per pixel for each light (min 1)       |

## Application Parameters

### Settings

| Parameter / Key                | Type              | Usage in Code                   | Description                         | Default Value |
|--------------------------------|-------------------|---------------------------------|-------------------------------------|---------------|
| AppSettings.ClearColor         | VkClearColorValue | AppSettings::ClearColor         | Background color of the screen      |               |
| AppSettings.MouseSensitivity   | float             | AppSettings::MouseSensitivity   | Mouse sensitivity value             |               |
| AppSettings.CameraSpeed        | float             | AppSettings::CameraSpeed        | Speed of the camera                 |               |

## Learning Objectives

- Ray traced ambient occlusion: Cosine weighted directions around the normal and short rays (AO radius) that only look for any hit
- Keeping the ambient occlusion apart from the direct light and compositing them after filter
- Edge-avoiding À-Trous wavelet filter: A 5x5 B3 spline kernel applied in several compute passes with growing gaps between the taps (1, 2, 4, 8, 16 pixels)

## Shader Status

| Shader Type                                                                                 | Status             | Notes                |
|---------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/RayTracedAmbientOcclusion/glsl) | :white_check_mark: |                      |
| HLSL                                                                                        | :x:                | Will be implemented. |
| Slang                                                                                       | :x:                | Will be implemented. |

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
