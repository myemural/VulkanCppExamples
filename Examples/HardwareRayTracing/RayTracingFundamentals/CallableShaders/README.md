# Material Variations with Callable Shaders

**Code Name:** CallableShaders

## Description

In this example, surface patterns (checker, stripes and dots) are moved out of the closest hit shader into callable shaders. The closest hit shader calls the pattern callable of the instance material with `executeCallableEXT` and uses the returned color in Blinn-Phong shading.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/CallableShaders.png?raw=true)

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

- Adding callable shaders to a ray tracing pipeline as general shader groups
- Placing callable records into the callable region of the SBT
- Calling a callable shader with `executeCallableEXT` and exchanging data with `callableDataEXT` and `callableDataInEXT`
- Selecting the callable shader per material
- Evaluating procedural patterns in object-space

## Shader Status

| Shader Type                                                                     | Status             | Notes                |
|---------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/CallableShaders/glsl) | :white_check_mark: |                      |
| HLSL                                                                            | :x:                | Will be implemented. |
| Slang                                                                           | :x:                | Will be implemented. |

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
