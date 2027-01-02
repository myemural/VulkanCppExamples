# Mirror Reflections with HDR Environment Sky and Iterative Tracing

**Code Name:** RayTracedMirrorReflections

## Description

In this example, the sky comes from an HDR environment map and mirrors reflect the scene and the sky. The reflections are traced iteratively: The closest hit shader returns the next ray and the ray generation shader follows it in a loop.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedReflectionsTransparency/RayTracedMirrorReflections.png?raw=true)

## Controls

| Input   | Action                                                |
|---------|-------------------------------------------------------|
| W/A/S/D | Move the camera                                       |
| Mouse   | Look around with the camera                           |
| Esc     | Close the window                                      |
| T       | Increase the bounce count of the reflections (max 16) |
| G       | Decrtease the bounce count of the reflections (min 0) |
| R       | Doubles the samples per pixel (max 64)                |
| F       | Halve the samples per pixel (min 1)                   |

## Application Parameters

### Settings

| Parameter / Key                | Type              | Usage in Code                   | Description                         | Default Value |
|--------------------------------|-------------------|---------------------------------|-------------------------------------|---------------|
| AppSettings.ClearColor         | VkClearColorValue | AppSettings::ClearColor         | Background color of the screen      |               |
| AppSettings.MouseSensitivity   | float             | AppSettings::MouseSensitivity   | Mouse sensitivity value             |               |
| AppSettings.CameraSpeed        | float             | AppSettings::CameraSpeed        | Speed of the camera                 |               |

## Learning Objectives

- Drawing the sky from an equirectangular HDR environment map in the miss shader (direction to UV mapping)
- Mirror reflections of metallic surfaces with the Schlick Fresnel term (F0 = albedo of the metal)
- Iterative tracing: The closest hit shader returns the next ray in the payload and the ray generation shader follows it in a loop (recursion depth = 1)
- Limiting the reflection count of a path and its effect on two mirrors facing each other

## Shader Status

| Shader Type                                                                                          | Status             | Notes                |
|------------------------------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedReflectionsTransparency/RayTracedMirrorReflections/glsl) | :white_check_mark: |                      |
| HLSL                                                                                                 | :x:                | Will be implemented. |
| Slang                                                                                                | :x:                | Will be implemented. |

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
