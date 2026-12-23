# Soft Shadows from Area Lights with Progressive Accumulation and Bilateral Filter Denoising

**Code Name:** SoftShadowsAreaLights

## Description

In this example, rectangle area lights cast soft shadows with a shadow ray for each light sample. Frames are averaged in an accumulation image while nothing moves, and a bilateral filter guided by the normal, depth and albedo of the primary hits removes the remaining noise.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/SoftShadowsAreaLights.png?raw=true)

## Controls

| Input   | Action                                                                       |
|---------|------------------------------------------------------------------------------|
| W/A/S/D | Move the camera                                                              |
| Mouse   | Look around with the camera                                                  |
| Esc     | Close the window                                                             |
| Space   | Resume/pause the animation (accumulation continues only while nothing moves) |
| B       | Turn the bilateral filter on/off                                             |
| R       | Doubles the samples per pixel for each light (max 64)                        |
| F       | Halve the samples per pixel for each light (min 1)                           |

## Application Parameters

### Settings

| Parameter / Key                | Type              | Usage in Code                   | Description                         | Default Value |
|--------------------------------|-------------------|---------------------------------|-------------------------------------|---------------|
| AppSettings.ClearColor         | VkClearColorValue | AppSettings::ClearColor         | Background color of the screen      |               |
| AppSettings.MouseSensitivity   | float             | AppSettings::MouseSensitivity   | Mouse sensitivity value             |               |
| AppSettings.CameraSpeed        | float             | AppSettings::CameraSpeed        | Speed of the camera                 |               |

## Learning Objectives

- Soft shadows from area lights: A shadow ray to every sampled light point, stopped just before the light surface
- Writing the transforms of moving emissive objects into a per-frame buffer
- Progressive accumulation: Running average of the frames in an RGBA32F image and resetting it when the camera, an object or the settings change
- Changing the blue noise samples in every frame (R2 sequence in fixed point) so the accumulated frames add new sample points
- Joint bilateral filter in a compute shader: Spatial Gaussian, depth and normal weights, albedo demodulation and a radius that shrinks with the accumulated frame count

## Shader Status

| Shader Type                                                                             | Status             | Notes                |
|-----------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/SoftShadowsAreaLights/glsl) | :white_check_mark: |                      |
| HLSL                                                                                    | :x:                | Will be implemented. |
| Slang                                                                                   | :x:                | Will be implemented. |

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
