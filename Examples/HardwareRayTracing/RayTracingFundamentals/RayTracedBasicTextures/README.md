# Basic Texturing in Closest-Hit Shaders

**Code Name:** RayTracedBasicTextures

## Description

In this example, diffuse textures are applied to objects in the closest-hit shader with Blinn-Phong shading. The texture coordinate of the hit point is interpolated with the barycentric coordinates, and the diffuse texture of the instance material is sampled from a bindless texture array.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/RayTracedBasicTextures.png?raw=true)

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

- Interpolating texture coordinates of the hit point with barycentric coordinates
- Using a bindless texture array (descriptor indexing) in a closest-hit shader
- Sampling textures with an explicit LOD in ray tracing shaders

## Shader Status

| Shader Type                                                                            | Status             | Notes                |
|----------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/RayTracedBasicTextures/glsl) | :white_check_mark: |                      |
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
