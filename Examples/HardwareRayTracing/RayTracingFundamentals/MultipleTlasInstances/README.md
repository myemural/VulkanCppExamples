# Multiple Objects with TLAS Instances

**Code Name:** MultipleTlasInstances

## Description

In this example, a plane and a cube are built into two bottom-level acceleration structures (BLAS) from shared index and vertex buffers, and the TLAS places the plane once and the cube many times with different transforms. Example uses the Blinn-Phong shading model.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/MultipleTlasInstances.png?raw=true)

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

- Reusing one BLAS many times in the TLAS with different instance transforms
- Building several BLASes from shared vertex and index buffers
- Using `gl_InstanceCustomIndexEXT` to select per-mesh data in the hit shader
- Blinn-Phong shading in the closest hit shader

## Shader Status

| Shader Type                                                                           | Status             | Notes                |
|---------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/MultipleTlasInstances/glsl) | :white_check_mark: |                      |
| HLSL                                                                                  | :x:                | Will be implemented. |
| Slang                                                                                 | :x:                | Will be implemented. |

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
