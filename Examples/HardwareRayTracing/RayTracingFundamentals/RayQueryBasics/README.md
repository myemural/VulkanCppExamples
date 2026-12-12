# Inline Ray Tracing with Ray Queries

**Code Name:** RayQueryBasics

## Description

In this example, a scene is rendered with inline ray tracing, without a ray tracing pipeline or a shader binding table. A fullscreen triangle is drawn with a normal graphics pipeline, and the fragment shader of each pixel traces its primary ray against the TLAS with a ray query.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/RayQueryBasics.png?raw=true)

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

- Tracing rays from a fragment shader with ray queries (`GL_EXT_ray_query`)
- Initializing a ray query and running its traversal loop with `rayQueryProceedEXT`
- Reading the committed intersection data instead of the hit shader built-ins
- Replacing the closest hit and miss shaders with the committed intersection type check

## Shader Status

| Shader Type                                                                    | Status             | Notes                |
|--------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/RayQueryBasics/glsl) | :white_check_mark: |                      |
| HLSL                                                                           | :x:                | Will be implemented. |
| Slang                                                                          | :x:                | Will be implemented. |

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
