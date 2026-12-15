# Dynamic TLAS Updates for Moving Objects

**Code Name:** DynamicTlasUpdates

## Description

In this example, the TLAS of the scene with moving objects is updated every frame. The new transforms are written into a single instance buffer with transfer commands, and the TLAS is rebuilt in the same command buffer.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/AccelerationStructureManagement/DynamicTlasUpdates.png?raw=true)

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

- Rebuilding the TLAS every frame with the new transforms of the moving scene objects (BLASes stay same)
- Writing the instance buffer in the GPU timeline with `vkCmdUpdateBuffer`, so one instance buffer and one TLAS are enough for all frames in flight
- Taking the transforms of the hit objects from the TLAS instances (`gl_ObjectToWorldEXT`, `gl_WorldToObjectEXT`) for correct lighting

## Shader Status

| Shader Type                                                                                 | Status             | Notes                |
|---------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/AccelerationStructureManagement/DynamicTlasUpdates/glsl) | :white_check_mark: |                      |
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
