# Building Scenes with Ray Tracing Pipeline

**Code Name:** RayTracedScene

## Description

In this example, a scene built with the internal scene API is ray traced. The scene builds one BLAS for each unique mesh and one TLAS instance for each renderable object, and the closest hit shader shades the hit object with its own scene transform and PBR material.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/AccelerationStructureManagement/RayTracedScene.png?raw=true)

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

- Enabling ray tracing support of the scene API with the scene config
- Building one BLAS for each unique mesh and one TLAS instance for each renderable scene object
- Fetching and interpolating vertex normals from the scene geometry buffer (16-bit indices) in the closest hit shader
- Cook-Torrance direct lighting without shadows in the closest hit shader

## Shader Status

| Shader Type                                                                             | Status             | Notes                |
|-----------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/AccelerationStructureManagement/RayTracedScene/glsl) | :white_check_mark: |                      |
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
