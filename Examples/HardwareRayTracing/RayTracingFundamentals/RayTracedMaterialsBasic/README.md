# Per-Object Materials with Same Closest-Hit Shader

**Code Name:** RayTracedMaterialsBasic

## Description

In this example, every instance gets its own Blinn-Phong material while all of them are shaded by the same closest hit shader. Materials are kept in a storage buffer array and the material index of each instance is written into its instanceCustomIndex field, so closest hit shader selects it with gl_InstanceCustomIndexEXT.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/RayTracedMaterialsBasic.png?raw=true)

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

- Assigning per-instance materials with `gl_InstanceCustomIndexEXT`
- Keeping material parameters in a storage buffer array that is shared by the instances
- Shading different materials with one closest hit shader

## Shader Status

| Shader Type                                                                             | Status             | Notes                |
|-----------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/RayTracedMaterialsBasic/glsl) | :white_check_mark: |                      |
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
