# Drawing a Triangle with Ray Tracing Pipeline

**Code Name:** RayTracedTriangle

## Description

In this example, a single triangle rendered with the hardware-accelerated ray tracing pipeline instead of the rasterization pipeline. A bottom-level acceleration structure (BLAS) is built from the triangle, a top-level acceleration structure (TLAS) places one instance of it into the scene, and a ray tracing pipeline with ray generation, miss and closest hit shaders is dispatched through the shader binding table (SBT).

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracingFundamentals/RayTracedTriangle.png?raw=true)

## Controls

| Input   | Action                                 |
|---------|----------------------------------------|
| Esc     | Close the window                       |

## Application Parameters

### Settings

| Parameter / Key              | Type              | Usage in Code                 | Description                      | Default Value |
|------------------------------|-------------------|-------------------------------|----------------------------------|---------------|
| AppSettings.ClearColor       | VkClearColorValue | AppSettings::ClearColor       | Background color of the screen   |               |

## Learning Objectives

- Enabling the ray tracing extensions and the required Vulkan features (buffer device address etc.)
- Querying the ray tracing pipeline and acceleration structure properties of the device
- Creating and building a bottom-level acceleration structure (BLAS) from triangle geometry
- Creating instance data and building a top-level acceleration structure (TLAS)
- Writing ray generation, miss and closest-hit shaders
- Creating a ray tracing pipeline with shader groups
- Creating a shader binding table (SBT) with proper alignments
- Tracing rays with `vkCmdTraceRaysKHR` and presenting the storage image

## Shader Status

| Shader Type                                                                         | Status             | Notes                |
|-------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/RayTracedTriangle/glsl)   | :white_check_mark: |                      |
| [HLSL](/Shaders/HardwareRayTracing/RayTracingFundamentals/RayTracedTriangle/hlsl)   | :white_check_mark: |                      |
| [Slang](/Shaders/HardwareRayTracing/RayTracingFundamentals/RayTracedTriangle/slang) | :white_check_mark: |                      |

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
