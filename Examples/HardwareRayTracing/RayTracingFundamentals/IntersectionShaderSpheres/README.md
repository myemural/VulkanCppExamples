# Analytic Spheres with Intersection Shaders

**Code Name:** IntersectionShaderSpheres

## Description

In this example, procedurally defined spheres in different colors are rendered with an intersection shader. The BLAS contains only an axis-aligned bounding box (AABB) for each sphere; when a ray enters a box, the intersection shader solves the ray-sphere equation analytically and reports the hit with reportIntersectionEXT, passing the normal to the closest hit shader as a hit attribute.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/IntersectionShaderSpheres.png?raw=true)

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

- Building a BLAS from AABB (procedural) geometry instead of triangles
- Creating a procedural hit group with an intersection shader and a closest hit shader
- Solving the ray-sphere intersection in an intersection shader and reporting it with `reportIntersectionEXT`
- Passing custom hit attributes from the intersection shader to the closest hit shader

## Shader Status

| Shader Type                                                                               | Status             | Notes                |
|-------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/IntersectionShaderSpheres/glsl) | :white_check_mark: |                      |
| HLSL                                                                                      | :x:                | Will be implemented. |
| Slang                                                                                     | :x:                | Will be implemented. |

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
