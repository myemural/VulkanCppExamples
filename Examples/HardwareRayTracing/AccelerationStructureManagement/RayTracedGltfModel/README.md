# Loading glTF Models on Ray Traced Scene

**Code Name:** RayTracedGltfModel

## Description

In this example, a glTF model is loaded with the scene API and ray traced on a textured floor. The closest hit shader fetches the normal, tangent and texture coordinates of the hit triangle from the scene geometry buffer, builds the TBN basis and applies normal mapping with the PBR textures of the material.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/AccelerationStructureManagement/RayTracedGltfModel.png?raw=true)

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

- Loading a glTF model into a ray traced scene with the scene API
- Fetching and interpolating normals, tangents and texture coordinates of the hit triangle in the closest hit shader
- Building the TBS basis in world-space and applying normal mapping in the closest hit shader

## Shader Status

| Shader Type                                                                                 | Status             | Notes                |
|---------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/AccelerationStructureManagement/RayTracedGltfModel/glsl) | :white_check_mark: |                      |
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
