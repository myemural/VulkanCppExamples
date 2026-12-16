# Hit Positions with Ray Tracing Position Fetch

**Code Name:** RayTracingPositionFetch

## Description

In this example, `VK_KHR_ray_tracing_position_fetch` is used to read the vertex position of the hit triangle directly from the BLAS in the closest hit shader. BLASes are built with `ALLOW_DATA_ACCESS` flag and the face normal is calculated from the fetched positions, without reading any vertex buffer.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/AccelerationStructureManagement/RayTracingPositionFetch.png?raw=true)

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

- Enabling the `VK_KHR_ray_tracing_position_fetch` extension and its features
- Reading the vertex positions of the hit triangle with `gl_HitTriangleVertexPositionsEXT`
- Calculating the flat face normal from the fetched positions without the geometry buffer and geometry info buffer

## Shader Status

| Shader Type                                                                                      | Status             | Notes                |
|--------------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/AccelerationStructureManagement/RayTracingPositionFetch/glsl) | :white_check_mark: |                      |
| HLSL                                                                                             | :x:                | Will be implemented. |
| Slang                                                                                            | :x:                | Will be implemented. |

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
- VK_KHR_ray_tracing_position_fetch
