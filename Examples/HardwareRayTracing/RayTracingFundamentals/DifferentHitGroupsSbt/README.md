# Using Different Hit Groups in SBT Records

**Code Name:** DifferentHitGroupsSbt

## Description

In this example, three closest hit shaders (wireframe, unlit and Blinn-Phong) are placed into three hit groups of the same tracing pipeline, and each instance selects one of them with its SBT record offset. Each hit record also carries its own parameters after the group handle, which the shaders read with shaderRecordEXT.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/DifferentHitGroupsSbt.png?raw=true)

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

- Creating several triangle hit groups with different closest hit shaders in one ray tracing pipeline
- Placing multiple hit records into the hit region of the SBT
- Selecting one hit group of each instance with `instanceShaderBindingTableRecordOffset` field
- Adding shader record data to SBT records and reading it in shaders via `shaderRecordEXT`
- Drawing triangle edges with barycentric coordinates in a closest hit shader

## Shader Status

| Shader Type                                                                           | Status             | Notes                |
|---------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/DifferentHitGroupsSbt/glsl) | :white_check_mark: |                      |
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
