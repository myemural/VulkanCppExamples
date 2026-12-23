# Soft Sun Shadows with Cone Sampling

**Code Name:** SoftSunShadows

## Description

In this example, the sun is a disk with an angular size: Shadow rays are traced in directions sampled inside its cone, so the shadows are sharp near the objects and get softer with distance. Frames are accumulated while nothing moves and a bilateral filter removes the remaining noise.

## Output

![](/Docs/ExampleMedia/HardwareRayTracing/RayTracedLightingShadows/SoftSunShadows.png?raw=true)

## Controls

| Input   | Action                                                                 |
|---------|------------------------------------------------------------------------|
| W/A/S/D | Move the camera                                                        |
| Mouse   | Look around with the camera                                            |
| Esc     | Close the window                                                       |
| Space   | Resume/pause the sun (accumulation continues only while nothing moves) |
| B       | Turn the bilateral filter on/off                                       |
| R       | Doubles the samples per pixel for each light (max 64)                  |
| F       | Halve the samples per pixel for each light (min 1)                     |
| T       | Larger angular diameter of the sun (0, 0.53, 2, 4, 8 degrees)          |
| G       | Smaller angular diameter of the sun (0, 0.53, 2, 4, 8 degrees)         |

## Application Parameters

### Settings

| Parameter / Key                | Type              | Usage in Code                   | Description                         | Default Value |
|--------------------------------|-------------------|---------------------------------|-------------------------------------|---------------|
| AppSettings.ClearColor         | VkClearColorValue | AppSettings::ClearColor         | Background color of the screen      |               |
| AppSettings.MouseSensitivity   | float             | AppSettings::MouseSensitivity   | Mouse sensitivity value             |               |
| AppSettings.CameraSpeed        | float             | AppSettings::CameraSpeed        | Speed of the camera                 |               |

## Learning Objectives

- Modeling the sun as a directional light with an angular radius
- Uniform sampling of directions inside a cone (PDF over the solid angle)
- Contact hardening: Penumbra width grows with the distance between the occluder and the receiver
- Drawing the sun disk in the miss shader with the same angular size

## Shader Status

| Shader Type                                                                      | Status             | Notes                |
|----------------------------------------------------------------------------------|--------------------|----------------------|
| [GLSL](/Shaders/HardwareRayTracing/RayTracedLightingShadows/SoftSunShadows/glsl) | :white_check_mark: |                      |
| HLSL                                                                             | :x:                | Will be implemented. |
| Slang                                                                            | :x:                | Will be implemented. |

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
