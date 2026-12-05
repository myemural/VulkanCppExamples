# Ray Tracing a Cube with Camera Control

**Code Name:** RayTracedCube

## Description

In this example, a cube is rendered with the hardware-accelerated ray tracing pipeline and the scene can be explored with a first-person camera. The cube BLAS is placed into the TLAS with a rotated instance transform. Closest hit shader applies Lambert shading with a directional light. Also, the miss shader outputs a sky gradient.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/RayTracedCube.png?raw=true)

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

- Creating a cube with BLAS and applying transforms via `VkVkTransformMatrixKHR`
- Using the same buffer for both acceleration structure build and a storage buffer
- Fetching hit-triangle data with `gl_PrimitiveID` and barycentrics, transforming normals with `gl_WorldToObjectEXT`, and Lambert shading with a sky gradient

## Shader Status

| Shader Type                                                                   | Status             | Notes                |
|-------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/RayTracedCube/glsl) | :white_check_mark: |                      |
| HLSL                                                                          | :x:                | Will be implemented. |
| Slang                                                                         | :x:                | Will be implemented. |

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
