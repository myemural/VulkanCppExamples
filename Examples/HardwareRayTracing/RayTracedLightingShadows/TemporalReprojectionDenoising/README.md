# Temporal Reprojection Denoising

**Code Name:** TemporalReprojectionDenoising

## Description

In this example, the history of every pixel is kept while the camera, the pillar and the lights move. The hit point is reprojected into the previous frame, the history is validated with depth and normal, clamped to the current neighborhood and blended with the new samples, then an a-trous wavelet filter removes the rest.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/TemporalReprojectionDenoising.png?raw=true)

## Controls

| Input   | Action                                                   |
|---------|----------------------------------------------------------|
| W/A/S/D | Move the camera                                          |
| Mouse   | Look around with the camera                              |
| Esc     | Close the window                                         |
| T       | Turn the temporal reprojection on/off                    |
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

- Motion of every pixel: Previous position of the hit point from the previous object transform, projected with the previous view-projection matrix
- Reprojection with bilinear interpolation of the history and disocclusion detection with the hit distance and the normal
- Temporal accumulation with a history length per pixel and an exponential moving average after the length limit
- Neighborhood min/max clamp of the history against ghosting of the moving shadows and lights

## Shader Status

| Shader Type                                                                                     | Status             | Notes                |
|-------------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/TemporalReprojectionDenoising/glsl) | :white_check_mark: |                      |
| HLSL                                                                                            | :x:                | Will be implemented. |
| Slang                                                                                           | :x:                | Will be implemented. |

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
