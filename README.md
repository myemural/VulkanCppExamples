# Vulkan C++ Examples

This repository contains Vulkan examples written in modern C++20, structured in a granular, step-by-step progression from basic to advanced concepts. Each example builds incrementally on the previous ones, making it easier to understand Vulkan's low-level API in a practical way. These examples will first cover the basic features of Vulkan, and then include examples of implementing techniques such as real-time lighting, real-time shadowing, PBR, advanced shader programming, post-processing, ray tracing etc. using Vulkan.

![](/Docs/Images/ExamplesCollage.jpg)

- [Getting Started](#getting-started)
  - [Prerequisites](#prerequisites)
  - [Clone](#clone)
  - [Build and Run](#build-and-run)
- [General Info](#general-info)
  - [Common Parameters](#common-parameters)
- [All Examples](#all-examples)
  - [Fundamentals](#fundamentals)
  - [Real-Time Lighting](#real-time-lighting)
  - [Real-Time Shadows](#real-time-shadows)
  - [Physically Based Rendering](#physically-based-rendering)
  - [Advanced Shader Programming](#advanced-shader-programming)
  - [Post-Processing Effects](#post-processing-effects)
  - [Hardware-Accelerated Ray Tracing](#hardware-accelerated-ray-tracing)
- [Environment Support](#environment-support)
- [Contributing](#contributing)
  - [Code of Conduct](#code-of-conduct)
  - [How to Contribute?](#how-to-contribute)
- [License](#license)

## Getting Started

### Prerequisites

Before start, you should download and install the latest LunarG Vulkan SDK from here (*1.4.328.1* version has been tested): https://vulkan.lunarg.com/sdk/home

To compile and test the examples, *CMake 3.31+* is recommended. All third party libraries are added with using [Git Submodule](https://git-scm.com/book/en/v2/Git-Tools-Submodules). Therefore, you do not need to worry about installing them separately. Here is a list of 3rd party libraries (repos):
- [GLFW](https://github.com/glfw/glfw)
- [glm (OpenGL Mathematics)](https://github.com/g-truc/glm)
- [tinygltf](https://github.com/syoyo/tinygltf)
- [meshoptimizer](https://github.com/zeux/meshoptimizer)

**NOTE:** Normally, the *stb_image* library is also used for texture loading. However, this library is already integrated with the *tinygltf* library.

### Clone

To clone this repository, you should run this command on your local terminal:

~~~bash
git clone --recursive https://github.com/myemural/VulkanCppExamples.git
~~~

Since this project contains various submodule dependencies, you will then need to run the following commands:

~~~bash
git submodule init
git submodule update
~~~

### Build and Run

Every example has its own directory and CMake target. You can build what you want with CMake command line tools or IDE tools. Additionally, the built examples create executable files in the `bin/<CONFIG>` directory. You can run any example from this directory.

## General Info

### Common Parameters

**Window Parameters**

| Parameter / Key    | Type          | Usage in Code             | Description                             | Default Value |
|--------------------|---------------|---------------------------|-----------------------------------------|---------------|
| Window.Width       | std::uint32_t | WindowParams::Width       | Initial width of the window (in pixel)  | 800           |
| Window.Height      | std::uint32_t | WindowParams::Height      | Initial height of the window (in pixel) | 600           |
| Window.Title       | std::string   | WindowParams::Title       | Title of the window                     |               |
| Window.Resizable   | bool          | WindowParams::Resizable   | Specifies window is resizable or not    | false         |

**Vulkan Parameters**

| Parameter / Key           | Type                           | Usage in Code                    | Description                       | Default Value            |
|---------------------------|--------------------------------|----------------------------------|-----------------------------------|--------------------------|
| Vulkan.ApplicationName    | std::string                    | VulkanParams::ApplicationName    | Name of the Vulkan application    |                          |
| Vulkan.VulkanApiVersion   | std::uint32_t                  | VulkanParams::VulkanApiVersion   | Version of the Vulkan API         | VK_API_VERSION_1_0       |
| Vulkan.ApplicationVersion | std::uint32_t                  | VulkanParams::ApplicationVersion | Version of the Vulkan application | VK_MAKE_VERSION(1, 0, 0) |
| Vulkan.EngineName         | std::string                    | VulkanParams::EngineName         | Name of the engine                | "DefaultEngine"          |
| Vulkan.EngineVersion      | std::uint32_t                  | VulkanParams::EngineVersion      | Version of the engine             | VK_MAKE_VERSION(1, 0, 0) |
| Vulkan.InstanceLayers     | std::vector&lt;std::string&gt; | VulkanParams::InstanceLayers     | List of the instance layers       |                          |
| Vulkan.InstanceExtensions | std::vector&lt;std::string&gt; | VulkanParams::InstanceExtensions | List of the instance extensions   |                          |

## All Examples

### [Fundamentals](/Examples/Fundamentals)

- **[Basics](/Examples/Fundamentals/Basics)**
  - [Creating a Window](/Examples/Fundamentals/Basics/CreatingWindow)
  - [Getting Vulkan and Device Info](/Examples/Fundamentals/Basics/GetDeviceInfo)
  - [Clear Screen with a Color](/Examples/Fundamentals/Basics/ClearScreenWithColor)
  - [Drawing a Single Color Triangle](/Examples/Fundamentals/Basics/DrawingSingleColorTriangle)
  - [Drawing Multiple Triangles](/Examples/Fundamentals/Basics/DrawingMultipleTriangles)
  - [Drawing Multicolor Triangles](/Examples/Fundamentals/Basics/DrawingMulticolorTriangles)
  - [Drawing a Quad with Indices](/Examples/Fundamentals/Basics/DrawingQuad)
  - [Drawing with Different Topologies](/Examples/Fundamentals/Basics/DrawingWithDifferentTopology)
  - [Using Staging Buffer](/Examples/Fundamentals/Basics/UsingStagingBuffer)
- **[Descriptor Sets](/Examples/Fundamentals/DescriptorSets)**
  - [Changing Color of a Triangle with Uniform Buffer](/Examples/Fundamentals/DescriptorSets/ChangingColorWithUB)
  - [Using Different UBs for Different Areas of the Screen](/Examples/Fundamentals/DescriptorSets/MultipleUniformBuffers)
  - [Rotating and Scaling a Square Constantly](/Examples/Fundamentals/DescriptorSets/Transformation2dWithUB)
  - [Change Square Color with Keyboard Input](/Examples/Fundamentals/DescriptorSets/BasicPushConstants)
  - [Multiple Transform with Descriptor Arrays](/Examples/Fundamentals/DescriptorSets/ArrayOfUB)
- **[Images and Samplers](/Examples/Fundamentals/ImagesAndSamplers)**
  - [Textured Quad](/Examples/Fundamentals/ImagesAndSamplers/TexturedQuad)
  - [Combined Image Sampler](/Examples/Fundamentals/ImagesAndSamplers/CombinedImageSampler)
  - [Using Different Wrap and Filtering Modes](/Examples/Fundamentals/ImagesAndSamplers/WrapAndFilteringModes)
  - [Using Multiple Textures](/Examples/Fundamentals/ImagesAndSamplers/UsingMultipleTextures)
  - [Drawing Transparent Texture to Quads](/Examples/Fundamentals/ImagesAndSamplers/SimpleBlending)
  - [Using Texture Atlases](/Examples/Fundamentals/ImagesAndSamplers/TextureAtlases)
- **[Drawing 3D](/Examples/Fundamentals/Drawing3D)**
  - [Drawing a Cube](/Examples/Fundamentals/Drawing3D/DrawingCube)
  - [Basic Camera Control](/Examples/Fundamentals/Drawing3D/BasicCameraControl)
  - [Face Culling](/Examples/Fundamentals/Drawing3D/FaceCulling)
  - [Instanced Rendering](/Examples/Fundamentals/Drawing3D/InstancedRendering)
  - [Depth Testing Operations](/Examples/Fundamentals/Drawing3D/DepthTestingOperations)
- **[Pipelines And Passes](/Examples/Fundamentals/PipelinesAndPasses)**
  - [Changing Blending Factor with Dynamic State](/Examples/Fundamentals/PipelinesAndPasses/DynamicStatePipelines)
  - [Using Multiple Pipelines and Pipeline Derivatives](/Examples/Fundamentals/PipelinesAndPasses/MultiplePipelines)
  - [Object Outlining with Stencil Testing](/Examples/Fundamentals/PipelinesAndPasses/BasicStencilTesting)
  - [Using Multiple Subpasses and Input Attachments](/Examples/Fundamentals/PipelinesAndPasses/MultipleSubpasses)
  - [Using Multiple Render Passes](/Examples/Fundamentals/PipelinesAndPasses/MultipleRenderPasses)
  - [Rendering Scene to a Texture](/Examples/Fundamentals/PipelinesAndPasses/OffscreenRendering)
- **[Swap Chains and Viewports](/Examples/Fundamentals/SwapChainsAndViewports)**
  - [Handling Window Resizing](/Examples/Fundamentals/SwapChainsAndViewports/SwapChainRecreation)
  - [Using Multi-Viewports for Different Colors](/Examples/Fundamentals/SwapChainsAndViewports/MultiViewport)
  - [Split Screen with Dynamic Viewport](/Examples/Fundamentals/SwapChainsAndViewports/DynamicViewport)
  - [Scissor Animation](/Examples/Fundamentals/SwapChainsAndViewports/ScissorAnimation)
- **[Model Loading](/Examples/Fundamentals/ModelLoading)**
  - [Rendering glTF Mesh with Wireframe](/Examples/Fundamentals/ModelLoading/GltfMeshWireframe)
  - [Rendering Textured glTF Mesh](/Examples/Fundamentals/ModelLoading/GltfMeshTextured)
  - [Multiple glTF Meshes and Node Transformations](/Examples/Fundamentals/ModelLoading/GltfMultipleMeshes)
- **[Multisampling](/Examples/Fundamentals/Multisampling)**
  - [MSAA Basics](/Examples/Fundamentals/Multisampling/MsaaBasics)
  - [Sample Shading](/Examples/Fundamentals/Multisampling/SampleShading)
  - [Explicit Resolving](/Examples/Fundamentals/Multisampling/ExplicitResolving)
- **[Compute Shaders](/Examples/Fundamentals/ComputeShaders)**
  - [Fullscreen Moving Gradient Generator](/Examples/Fundamentals/ComputeShaders/FullscreenGradient)
  - [Checkerboard Texture Generator](/Examples/Fundamentals/ComputeShaders/CheckerboardGenerator)
  - [Mandelbrot Fractal Rendering](/Examples/Fundamentals/ComputeShaders/MandelbrotFractal)
  - [Basic GPU-Generated Particle Effect](/Examples/Fundamentals/ComputeShaders/BasicParticles)
- **[Queries and Performance](/Examples/Fundamentals/QueriesAndPerformance)**
  - [Visibility Check with Occlusion Queries](/Examples/Fundamentals/QueriesAndPerformance/OcclusionQuery)
  - [Measuring The GPU Time with Timestamp Queries](/Examples/Fundamentals/QueriesAndPerformance/TimestampQuery)
  - [Measuring Pipeline Statistics](/Examples/Fundamentals/QueriesAndPerformance/PipelineStatisticsQuery)
  - [Using Dynamic Uniform Buffers](/Examples/Fundamentals/QueriesAndPerformance/DynamicUniformBuffer)
  - [Buffer Suballocation](/Examples/Fundamentals/QueriesAndPerformance/BufferSuballocation)
  - [Reduce CPU Bottleneck with Indirect Drawing](/Examples/Fundamentals/QueriesAndPerformance/IndirectDrawing)
  - [Specialization Constants](/Examples/Fundamentals/QueriesAndPerformance/SpecializationConstants)
  - [Pipeline Caches](/Examples/Fundamentals/QueriesAndPerformance/PipelineCaches)
  - [Descriptor Indexing](/Examples/Fundamentals/QueriesAndPerformance/DescriptorIndexing)

### [Real-Time Lighting](/Examples/RealTimeLighting)

- **[Basic Lighting](/Examples/RealTimeLighting/BasicLighting)**
  - [Diffuse Lighting in Flat Shading](/Examples/RealTimeLighting/BasicLighting/DiffuseLightingFlat)
  - [Diffuse Lighting in Gouraud Shading](/Examples/RealTimeLighting/BasicLighting/DiffuseLightingGouraud)
  - [Diffuse Lighting in Phong Shading](/Examples/RealTimeLighting/BasicLighting/DiffuseLightingPhong)
  - [Specular Lighting in Phong Shading](/Examples/RealTimeLighting/BasicLighting/SpecularLightingPhong)
  - [Blinn-Phong Shading](/Examples/RealTimeLighting/BasicLighting/BlinnPhong)
- **[Light Sources](/Examples/RealTimeLighting/LightSources)**
  - [Directional Light](/Examples/RealTimeLighting/LightSources/DirectionalLight)
  - [Point Light](/Examples/RealTimeLighting/LightSources/PointLight)
  - [Spotlight](/Examples/RealTimeLighting/LightSources/Spotlight)
  - [Flashlight with Soft-Cutoff](/Examples/RealTimeLighting/LightSources/Flashlight)
  - [Using Multiple Light Sources](/Examples/RealTimeLighting/LightSources/MultipleLightSources)
- **[Textured Materials](/Examples/RealTimeLighting/TexturedMaterials)**
  - [Diffuse Mapping](/Examples/RealTimeLighting/TexturedMaterials/DiffuseMapping)
  - [Specular Mapping](/Examples/RealTimeLighting/TexturedMaterials/SpecularMapping)
  - [Emissive Materials](/Examples/RealTimeLighting/TexturedMaterials/EmissiveMaterials)
  - [Shininess & Inverse Roughness Mapping](/Examples/RealTimeLighting/TexturedMaterials/ShininessMapping)
  - [Ambient Occlusion Mapping](/Examples/RealTimeLighting/TexturedMaterials/BasicAmbientOcclusion)
- **[Texture Sampling and Filtering](/Examples/RealTimeLighting/TextureSamplingAndFiltering)**
  - [Basic Mipmapping and Trilinear Filtering](/Examples/RealTimeLighting/TextureSamplingAndFiltering/BasicMipmapping)
  - [Manual Mipmap LOD Control](/Examples/RealTimeLighting/TextureSamplingAndFiltering/ManualMipmapping)
  - [Anisotropic Filtering](/Examples/RealTimeLighting/TextureSamplingAndFiltering/AnisotropicFiltering)
  - [Gradient-Based LOD Control with Anisotropy](/Examples/RealTimeLighting/TextureSamplingAndFiltering/GradientBasedMipmapping)
- **[Surface Detailing](/Examples/RealTimeLighting/SurfaceDetailing)**
  - [Bump Mapping](/Examples/RealTimeLighting/SurfaceDetailing/BumpMapping)
  - [Normal Mapping](/Examples/RealTimeLighting/SurfaceDetailing/NormalMapping)
  - [Displacement Mapping without Tessellation](/Examples/RealTimeLighting/SurfaceDetailing/BasicDisplacement)
  - [Parallax Offset Mapping](/Examples/RealTimeLighting/SurfaceDetailing/ParallaxOffsetMapping)
  - [Steep Parallax Mapping](/Examples/RealTimeLighting/SurfaceDetailing/SteepParallaxMapping)
  - [Parallax Occlusion Mapping](/Examples/RealTimeLighting/SurfaceDetailing/ParallaxOcclusionMapping)
  - [Relief Parallax Mapping](/Examples/RealTimeLighting/SurfaceDetailing/ReliefParallaxMapping)
- **[Environment Mapping](/Examples/RealTimeLighting/EnvironmentMapping)**
  - [Simple Cubemap Skybox](/Examples/RealTimeLighting/EnvironmentMapping/CubemapSkybox)
  - [Cubemap Reflections](/Examples/RealTimeLighting/EnvironmentMapping/CubemapReflections)
  - [Fresnel Effect](/Examples/RealTimeLighting/EnvironmentMapping/FresnelEffect)
  - [Refraction with Cubemaps](/Examples/RealTimeLighting/EnvironmentMapping/CubemapRefractions)
  - [Dynamic Planar Reflections](/Examples/RealTimeLighting/EnvironmentMapping/PlanarReflections)
  - [Dynamic Cubemap Reflections](/Examples/RealTimeLighting/EnvironmentMapping/DynamicCubemapReflections)
- **[Lighting Architectures](/Examples/RealTimeLighting/LightingArchitectures)**
  - [Simple Deferred Shading](/Examples/RealTimeLighting/LightingArchitectures/DeferredShading)
  - [Tiled Forward Shading (Forward+)](/Examples/RealTimeLighting/LightingArchitectures/TiledForwardShading)
  - [Clustered Forward Shading](/Examples/RealTimeLighting/LightingArchitectures/ClusteredForwardShading)
  - [Clustered Forward Shading with Unlimited Lights per Cluster](/Examples/RealTimeLighting/LightingArchitectures/ClusteredForwardUnlimited)
  - [Tiled Deferred Shading](/Examples/RealTimeLighting/LightingArchitectures/TiledDeferredShading)
  - [Clustered Deferred Shading](/Examples/RealTimeLighting/LightingArchitectures/ClusteredDeferredShading)
- **[Transparency Techniques](/Examples/RealTimeLighting/TransparencyTechniques)**
  - [Order-Dependent Transparency with Alpha Blending](/Examples/RealTimeLighting/TransparencyTechniques/AlphaBlendingTransparency)
  - [Cutout Transparency with Alpha to Coverage](/Examples/RealTimeLighting/TransparencyTechniques/AlphaToCoverageTransparency)
  - [Using Alpha Blending in Hybrid Lighting Architectures](/Examples/RealTimeLighting/TransparencyTechniques/HybridAlphaBlending)
  - [Weighted Blended Order-Independent Transparency](/Examples/RealTimeLighting/TransparencyTechniques/WeightedBlendedTransparency)
  - [Order-Independent Transparency with Depth Peeling](/Examples/RealTimeLighting/TransparencyTechniques/DepthPeelingTransparency)
  - [Order-Independent Transparency with Per-Pixel Linked Lists](/Examples/RealTimeLighting/TransparencyTechniques/PixelLinkedListsTransparency)

### [Real-Time Shadows](/Examples/RealTimeShadows)

- **[Basic Shadow Mapping](/Examples/RealTimeShadows/BasicShadowMapping)**
  - [Directional Shadow Mapping](/Examples/RealTimeShadows/BasicShadowMapping/DirectionalShadowMapping)
  - [Spotlight Shadow Mapping](/Examples/RealTimeShadows/BasicShadowMapping/SpotlightShadowMapping)
  - [Omnidirectional Shadow Mapping with Point Lights](/Examples/RealTimeShadows/BasicShadowMapping/OmnidirectionalShadowMapping)
  - [Multiple Shadow Mapping](/Examples/RealTimeShadows/BasicShadowMapping/MultipleShadowMapping)
- **[Shadow Filtering And Softening](/Examples/RealTimeShadows/ShadowFilteringAndSoftening)**
  - [Percentage Closer Filtering (PCF)](/Examples/RealTimeShadows/ShadowFilteringAndSoftening/PercentageCloserFiltering)
  - [Hardware-Accelerated Percentage Closer Filtering](/Examples/RealTimeShadows/ShadowFilteringAndSoftening/HardwarePercentageCloserFiltering)
  - [Exponential Shadow Mapping (ESM)](/Examples/RealTimeShadows/ShadowFilteringAndSoftening/ExponentialShadowMapping)
  - [Variance Shadow Mapping (VSM)](/Examples/RealTimeShadows/ShadowFilteringAndSoftening/VarianceShadowMapping)
  - [Exponential Variance Shadow Mapping (EVSM)](/Examples/RealTimeShadows/ShadowFilteringAndSoftening/ExponentialVarianceShadow)
  - [Percentage Closer Soft Shadows (PCSS)](/Examples/RealTimeShadows/ShadowFilteringAndSoftening/PercentageCloserSoftShadows)
  - [Exponential Variance Shadow Mapping with Gaussian Blur](/Examples/RealTimeShadows/ShadowFilteringAndSoftening/ExponentialVarianceWithGaussian)
  - [Summed-Area Variance Shadow Mapping (SAVSM)](/Examples/RealTimeShadows/ShadowFilteringAndSoftening/SummedAreaVarianceShadow)
- **[Shadow Map Splitting and Warping](/Examples/RealTimeShadows/ShadowMapSplittingWarping)**
  - [Cascaded Shadow Maps (CSM)](/Examples/RealTimeShadows/ShadowMapSplittingWarping/CascadedShadowMaps)
- **[Shadow Resource Management](/Examples/RealTimeShadows/ShadowResourceManagement)**
  - [Shadow Map Atlas](/Examples/RealTimeShadows/ShadowResourceManagement/ShadowMapAtlas)
  - [Layered Shadow Maps with Texture Arrays](/Examples/RealTimeShadows/ShadowResourceManagement/LayeredShadowMaps)
  - [Mipmapped Variance Shadow Maps](/Examples/RealTimeShadows/ShadowResourceManagement/MipmappedShadowMaps)
  - [Anisotropic Filtering with Variance Shadow Maps](/Examples/RealTimeShadows/ShadowResourceManagement/AnisotropicShadowMaps)

### [Physically Based Rendering](/Examples/PhysicallyBasedRendering)

- **[Basic PBR](/Examples/PhysicallyBasedRendering/BasicPbr)**
  - [Principle of Conservation of Energy and Tone Mapping](/Examples/PhysicallyBasedRendering/BasicPbr/PbrEnergyConservation)
  - [Cook-Torrance Microfacet BRDF](/Examples/PhysicallyBasedRendering/BasicPbr/CookTorranceMicrofacet)
  - [Metallic Workflow in PBR](/Examples/PhysicallyBasedRendering/BasicPbr/PbrMetallicWorkflow)
- **[Textured PBR](/Examples/PhysicallyBasedRendering/TexturedPbr)**
  - [Roughness Map in PBR](/Examples/PhysicallyBasedRendering/TexturedPbr/RoughnessMapPbr)
  - [Metallic Map in PBR](/Examples/PhysicallyBasedRendering/TexturedPbr/MetallicMapPbr)
  - [Normal Map in PBR](/Examples/PhysicallyBasedRendering/TexturedPbr/NormalMapPbr)
  - [Ambient Occlusion Map in PBR](/Examples/PhysicallyBasedRendering/TexturedPbr/AmbientOcclusionPbr)
  - [Emissive Map in PBR](/Examples/PhysicallyBasedRendering/TexturedPbr/EmissiveMapPbr)
- **[Area Lights](/Examples/PhysicallyBasedRendering/AreaLights)**
  - [Rectangular Area Lights with Linearly Transformed Cosines (LTC)](/Examples/PhysicallyBasedRendering/AreaLights/RectangularAreaLights)
  - [Sphere Area Lights with Representative Point Method](/Examples/PhysicallyBasedRendering/AreaLights/SphereAreaLights)
  - [Using Multiple Area Lights](/Examples/PhysicallyBasedRendering/AreaLights/MultipleAreaLights)
- **[IBL and Reflections](/Examples/PhysicallyBasedRendering/IblAndReflections)**
  - [Using Equirectangular HDR Images as Skybox](/Examples/PhysicallyBasedRendering/IblAndReflections/EquirectangularHdrSkybox)
  - [Diffuse Irradiance Image Based Lighting](/Examples/PhysicallyBasedRendering/IblAndReflections/DiffuseIrradianceIbl)
  - [Specular Image Based Lighting](/Examples/PhysicallyBasedRendering/IblAndReflections/SpecularIbl)
  - [Complete Image Based Lighting on Textured Materials](/Examples/PhysicallyBasedRendering/IblAndReflections/CompleteIblTextured)
  - [Screen-Space Reflections (SSR)](/Examples/PhysicallyBasedRendering/IblAndReflections/ScreenSpaceReflections)
- **[Disney Principled BRDF](/Examples/PhysicallyBasedRendering/DisneyPrincipledBrdf)**
  - [Fundamental Diffuse and Specular Model of the Disney BRDF](/Examples/PhysicallyBasedRendering/DisneyPrincipledBrdf/DisneyDiffuseSpecular)
  - [Clear Coat Layer in Disney BRDF](/Examples/PhysicallyBasedRendering/DisneyPrincipledBrdf/DisneyBrdfClearCoat)
  - [Sheen Layer in Disney BRDF](/Examples/PhysicallyBasedRendering/DisneyPrincipledBrdf/DisneyBrdfSheen)
  - [Anisotropic Specular in Disney BRDF](/Examples/PhysicallyBasedRendering/DisneyPrincipledBrdf/DisneyBrdfAnisotropy)
- **[Disney BSDF and Transmission](/Examples/PhysicallyBasedRendering/DisneyBsdfTransmission)**
  - [Specular Transmission and IOR in Disney BSDF](/Examples/PhysicallyBasedRendering/DisneyBsdfTransmission/DisneyBsdfTransmissionIor)
  - [Subsurface Scattering in Disney BSDF](/Examples/PhysicallyBasedRendering/DisneyBsdfTransmission/DisneySubsurfaceScattering)
  - [Thin Surface Approximation in Disney BSDF](/Examples/PhysicallyBasedRendering/DisneyBsdfTransmission/DisneyBsdfThinSurface)

### [Advanced Shader Programming](/Examples/AdvancedShaderProgramming)

- **[Geometry Shaders](/Examples/AdvancedShaderProgramming/GeometryShaders)**
  - [Simple Primitive Generation](/Examples/AdvancedShaderProgramming/GeometryShaders/SimplePrimitiveGeneration)
  - [Object Explosion via Geometry Shader](/Examples/AdvancedShaderProgramming/GeometryShaders/ObjectExplosion)
  - [Normal Vector Visualization](/Examples/AdvancedShaderProgramming/GeometryShaders/NormalVectorVisualization)
  - [Wireframe Overlay Visualization](/Examples/AdvancedShaderProgramming/GeometryShaders/WireframeOverlayVisualization)
  - [Single-Pass Cubemap Rendering](/Examples/AdvancedShaderProgramming/GeometryShaders/SinglePassCubemapRendering)
  - [Viewport Arrays via Geometry Shader](/Examples/AdvancedShaderProgramming/GeometryShaders/ViewportArraysGeometry)
  - [Billboarding with Geometry Shader](/Examples/AdvancedShaderProgramming/GeometryShaders/BillboardingGeometryShader)
  - [Grass Generation via Geometry Shader](/Examples/AdvancedShaderProgramming/GeometryShaders/GrassGenerationGeometry)
- **[Tessellation Shaders](/Examples/AdvancedShaderProgramming/TessellationShaders)**
  - [Basic Triangle Tessellation](/Examples/AdvancedShaderProgramming/TessellationShaders/BasicTriangleTessellation)
  - [Displacement Mapping with Tessellation Shaders](/Examples/AdvancedShaderProgramming/TessellationShaders/DisplacementMappingTessellation)
  - [Terrain Creation via Heightmap using Tessellation Shaders](/Examples/AdvancedShaderProgramming/TessellationShaders/TerrainHeightmapTessellation)
  - [Cubic Bézier Curve with Tessellation Shaders](/Examples/AdvancedShaderProgramming/TessellationShaders/CubicBezierCurveTessellation)
  - [Bézier Surface with Tessellation Shaders](/Examples/AdvancedShaderProgramming/TessellationShaders/BezierSurfaceTessellation)
  - [Model Tessellation with Curved PN Triangles](/Examples/AdvancedShaderProgramming/TessellationShaders/CurvedPnTrianglesTessellation)
  - [Tessellated Terrain Rendering with Dynamic LOD](/Examples/AdvancedShaderProgramming/TessellationShaders/TessellatedTerrainDynamicLod)
  - [Simple Water Surface Simulation via Tessellation Shader](/Examples/AdvancedShaderProgramming/TessellationShaders/WaterSurfaceTessellation)
- **[Mesh and Task Shaders](/Examples/AdvancedShaderProgramming/MeshAndTaskShaders)**
  - [Drawing Triangles Directly with Mesh Shader](/Examples/AdvancedShaderProgramming/MeshAndTaskShaders/TrianglesWithMeshShader)
  - [Drawing 3D Objects with Mesh Shader by Reading Data from Buffers](/Examples/AdvancedShaderProgramming/MeshAndTaskShaders/ObjectsMeshShaderBuffer)
  - [Meshlet Rendering with Mesh Shader](/Examples/AdvancedShaderProgramming/MeshAndTaskShaders/MeshletRendering)
  - [Frustum Culling with Task Shader](/Examples/AdvancedShaderProgramming/MeshAndTaskShaders/FrustumCullingTaskShader)
  - [LOD Rendering with Task Shader](/Examples/AdvancedShaderProgramming/MeshAndTaskShaders/LodTaskShader)
- **[Advanced Compute Shaders](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders)**
  - [Conway's Game of Life with Subgroup Operations](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/GameOfLifeSubgroup)
  - [Hierarchical Z-Buffer Occlusion Culling with Compute Shader](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/OcclusionCullingCompute)
  - [N-body Gravitational Particle Simulation with Compute Shader](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/BodyParticleCompute)
  - [Wind Simulation on Foliage](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/WindSimulationFoliage)
  - [Cloth Simulation with Compute Shader](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/ClothSimulationCompute)
  - [FFT Ocean Simulation with Compute Shader](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/FftOceanCompute)
  - [Fluid Simulation with Lattice Boltzmann Method (LBM)](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/FluidSimulationLbm)
  - [Fluid Simulation with Navier-Stokes](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/FluidSimulationNavierStokes)
  - [Real-Time Ray Tracing using BVH Traversing with Compute Shader](/Examples/AdvancedShaderProgramming/AdvancedComputeShaders/RayTracingCompute)

### [Post-Processing Effects](/Examples/PostProcessingEffects)

- **[Ambient Occlusion](/Examples/PostProcessingEffects/AmbientOcclusion)**
  - [Screen-Space Ambient Occlusion (SSAO)](/Examples/PostProcessingEffects/AmbientOcclusion/ScreenSpaceAo)
  - [Horizon-Based Ambient Occlusion (HBAO)](/Examples/PostProcessingEffects/AmbientOcclusion/HorizonBasedAo)
  - [Ground-Truth Ambient Occlusion (GTAO)](/Examples/PostProcessingEffects/AmbientOcclusion/GroundTruthAo)
- **[Color Processing and Tone Mapping](/Examples/PostProcessingEffects/ColorProcessingToneMapping)**
  - [Color Filter Effects (Grayscale, Invert Colors, Sepia, Duotone, Channel Swap)](/Examples/PostProcessingEffects/ColorProcessingToneMapping/ColorFilterEffects)
  - [Primary Color Corrections on LDR (Brightness, Contrast, Saturation, Hue Shift)](/Examples/PostProcessingEffects/ColorProcessingToneMapping/PrimaryColorCorrections)
  - [HDR Tone Mapping Operations with Manual Exposure (Reinhard, ACES, Uchimura, AgX, Parametric Filmic)](/Examples/PostProcessingEffects/ColorProcessingToneMapping/HdrToneMapping)
  - [HDR White Balance and Color Temperature Adjustment](/Examples/PostProcessingEffects/ColorProcessingToneMapping/HdrTemperatureAdjustment)
  - [HDR Lift Gamma Gain Color Grading](/Examples/PostProcessingEffects/ColorProcessingToneMapping/HdrLiftGammaGain)
  - [Color Grading with Using 3D LUT](/Examples/PostProcessingEffects/ColorProcessingToneMapping/ColorGradingLut)
- **[Exposure and Adaptation](/Examples/PostProcessingEffects/ExposureAndAdaptation)**
  - [Simple Auto Exposure](/Examples/PostProcessingEffects/ExposureAndAdaptation/SimpleAutoExposure)
  - [Histogram-based Auto Exposure](/Examples/PostProcessingEffects/ExposureAndAdaptation/HistogramBasedAutoExposure)
  - [Eye (Temporal) Adaptation on Auto Exposure](/Examples/PostProcessingEffects/ExposureAndAdaptation/EyeAdaptationAutoExposure)
  - [Local Exposure with Bilateral Grid and Blurred Luminance](/Examples/PostProcessingEffects/ExposureAndAdaptation/LocalExposure)
- **[Lens and Camera Effects](/Examples/PostProcessingEffects/LensAndCameraEffects)**
  - [Film Grain Effect](/Examples/PostProcessingEffects/LensAndCameraEffects/FilmGrainEffect)
  - [Vignette Effect](/Examples/PostProcessingEffects/LensAndCameraEffects/VignetteEffect)
  - [Radial Lens Distortion Effects (Barrel, Pincushion, Fisheye)](/Examples/PostProcessingEffects/LensAndCameraEffects/RadialLensDistortion)
  - [Basic Chromatic Aberration Effect](/Examples/PostProcessingEffects/LensAndCameraEffects/BasicChromaticAberration)
  - [Procedural Lens Flare Effect](/Examples/PostProcessingEffects/LensAndCameraEffects/ProceduralLensFlare)
- **[Bloom and Glow](/Examples/PostProcessingEffects/BloomAndGlow)**
  - [Thresholded Bloom with Separable Gaussian Blur](/Examples/PostProcessingEffects/BloomAndGlow/ThresholdedGaussianBloom)
  - [Mip-Chain Bloom (Physically Based, Downsample/Upsample)](/Examples/PostProcessingEffects/BloomAndGlow/MipChainBloom)
  - [Bloom with Lens Dirt and Anamorphic Stretch](/Examples/PostProcessingEffects/BloomAndGlow/BloomLensDirt)
- **[Analog Display Effects](/Examples/PostProcessingEffects/AnalogDisplayEffects)**
  - [CRT Scanlines and Phosphor Masks](/Examples/PostProcessingEffects/AnalogDisplayEffects/CrtScanlinesPhosphorMask)
  - [CRT Screen Simulation (Curvature, Halation, Interlacing)](/Examples/PostProcessingEffects/AnalogDisplayEffects/CrtScreenSimulation)
  - [VHS Tape Effect](/Examples/PostProcessingEffects/AnalogDisplayEffects/VhsTapeEffect)
- **[Blur and Motion Effects](/Examples/PostProcessingEffects/BlurAndMotionEffects)**
  - [Blur Techniques Comparison (Box, Gaussian, Kawase, Dual Kawase)](/Examples/PostProcessingEffects/BlurAndMotionEffects/BlurTechniquesComparison)
  - [Depth of Field (Gather-Based, Thin Lens CoC)](/Examples/PostProcessingEffects/BlurAndMotionEffects/GatherDepthOfField)
  - [Bokeh Depth of Field](/Examples/PostProcessingEffects/BlurAndMotionEffects/BokehDepthOfField)
  - [Camera Motion Blur via Depth Reprojection](/Examples/PostProcessingEffects/BlurAndMotionEffects/CameraMotionBlur)
  - [Per-Object Motion Blur with Velocity Buffer](/Examples/PostProcessingEffects/BlurAndMotionEffects/PerObjectMotionBlur)
- **[Stylization and Image Effects](/Examples/PostProcessingEffects/StylizationAndImageEffects)**
  - [Pixelation, Posterization and Ordered Dithering](/Examples/PostProcessingEffects/StylizationAndImageEffects/PixelationDithering)
  - [Edge Detection and Screen Space Outlines](/Examples/PostProcessingEffects/StylizationAndImageEffects/EdgeDetectionOutline)
  - [Cel Shading with Toon Ramp](/Examples/PostProcessingEffects/StylizationAndImageEffects/CelShading)
  - [Kuwahara Filter (Basic, Generalized, Anisotropic)](/Examples/PostProcessingEffects/StylizationAndImageEffects/KuwaharaFilter)
- **[Anti-Aliasing Techniques](/Examples/PostProcessingEffects/AntiAliasingTechniques)**
  - [Fast Approximate Anti-Aliasing (FXAA)](/Examples/PostProcessingEffects/AntiAliasingTechniques/FastApproximateAntiAliasing)
  - [Subpixel Morphological Anti-Aliasing (SMAA 1x)](/Examples/PostProcessingEffects/AntiAliasingTechniques/SubpixelMorphologicalAntiAliasing)
  - [Temporal Anti-Aliasing (TAA)](/Examples/PostProcessingEffects/AntiAliasingTechniques/TemporalAntiAliasing)
  - [Improved TAA with Variance Clipping](/Examples/PostProcessingEffects/AntiAliasingTechniques/TemporalAntiAliasingVariance)

### [Hardware-Accelerated Ray Tracing](/Examples/HardwareRayTracing)

- **[Ray Tracing Fundamentals](/Examples/HardwareRayTracing/RayTracingFundamentals)**
  - [Drawing a Triangle with Ray Tracing Pipeline](/Examples/HardwareRayTracing/RayTracingFundamentals/RayTracedTriangle)
  - [Ray Tracing a Cube with Camera Control](/Examples/HardwareRayTracing/RayTracingFundamentals/RayTracedCube)
  - [Multiple Objects with TLAS Instances](/Examples/HardwareRayTracing/RayTracingFundamentals/MultipleTlasInstances)
  - [Per-Object Materials with Same Closest-Hit Shader](/Examples/HardwareRayTracing/RayTracingFundamentals/RayTracedMaterialsBasic)
  - [Using Different Hit Groups in SBT Records](/Examples/HardwareRayTracing/RayTracingFundamentals/DifferentHitGroupsSbt)
  - [Basic Texturing in Closest-Hit Shaders](/Examples/HardwareRayTracing/RayTracingFundamentals/RayTracedBasicTextures)
  - [Alpha-Tested Cutout Transparency with Any-Hit Shaders](/Examples/HardwareRayTracing/RayTracingFundamentals/AnyHitCutout)
  - [Material Variations with Callable Shaders](/Examples/HardwareRayTracing/RayTracingFundamentals/CallableShaders)
  - [Analytic Spheres with Intersection Shaders](/Examples/HardwareRayTracing/RayTracingFundamentals/IntersectionShaderSpheres)
  - [Inline Ray Tracing with Ray Queries](/Examples/HardwareRayTracing/RayTracingFundamentals/RayQueryBasics)
- **[Acceleration Structure Management](/Examples/HardwareRayTracing/AccelerationStructureManagement)**
  - [Building Scenes with Ray Tracing Pipeline](/Examples/HardwareRayTracing/AccelerationStructureManagement/RayTracedScene)
  - [Loading glTF Models on Ray Traced Scene](/Examples/HardwareRayTracing/AccelerationStructureManagement/RayTracedGltfModel)
  - [Dynamic TLAS Updates for Moving Objects](/Examples/HardwareRayTracing/AccelerationStructureManagement/DynamicTlasUpdates)
  - [Hit Positions with Ray Tracing Position Fetch](/Examples/HardwareRayTracing/AccelerationStructureManagement/RayTracingPositionFetch)
- **[Ray Traced Lighting and Shadows](/Examples/HardwareRayTracing/RayTracedLightingShadows)**
  - [Ray Traced Lighting with Multiple Light Sources](/Examples/HardwareRayTracing/RayTracedLightingShadows/RayTracedMultipleLight)
  - [Ray Traced Hard Shadows with Directional Light](/Examples/HardwareRayTracing/RayTracedLightingShadows/RayTracedHardShadows)
  - [Ray Traced Hard Shadows with Multiple Light Sources and Instance Masks](/Examples/HardwareRayTracing/RayTracedLightingShadows/RayTracedShadowsMultiple)
  - [Simulating Ray Traced Area Lights with Different Sampling Techniques](/Examples/HardwareRayTracing/RayTracedLightingShadows/RayTracedAreaLights)
  - [Soft Shadows from Area Lights with Progressive Accumulation and Bilateral Filter Denoising](/Examples/HardwareRayTracing/RayTracedLightingShadows/SoftShadowsAreaLights)
  - [Soft Sun Shadows with Cone Sampling](/Examples/HardwareRayTracing/RayTracedLightingShadows/SoftSunShadows)
  - [Emissive Mesh Lights with Flux-Weighted Triangle](/Examples/HardwareRayTracing/RayTracedLightingShadows/EmissiveMeshLights)
  - [Textured Area Lights with Luminance Importance Sampling](/Examples/HardwareRayTracing/RayTracedLightingShadows/TexturedAreaLights)
  - [Ray Traced Ambient Occlusion with À-Trous Wavelet Filter Denoising](/Examples/HardwareRayTracing/RayTracedLightingShadows/RayTracedAmbientOcclusion)
  - [Temporal Reprojection Denoising](/Examples/HardwareRayTracing/RayTracedLightingShadows/TemporalReprojectionDenoising)
  - [Stochastic Light Selection for Many Shadowed Lights](/Examples/HardwareRayTracing/RayTracedLightingShadows/StochasticLightSelection)
- **[Ray Traced Reflections and Transparency](/Examples/HardwareRayTracing/RayTracedReflectionsTransparency)**
  - [Mirror Reflections with HDR Environment Sky and Iterative Tracing](/Examples/HardwareRayTracing/RayTracedReflectionsTransparency/RayTracedMirrorReflections)

## Environment Support

The written code is primarily tested in a Windows environment. After a few examples are completed, it is then tested in a GNU/Linux environment.

| Operating System | Support | Tested Compiler  |
|------------------|---------|------------------|
| Windows          | Yes     | MSVC 19.42.34435 |
| GNU/Linux        | Yes     | GCC 15.2.1       |
| MacOS            | No      | -                |


## Contributing

### Code of Conduct

Before start, please review our [CODE_OF_CONDUCT.md](/CODE_OF_CONDUCT.md) to learn community rules and agreements.

### How to Contribute?

You can contribute to this repo with suggestions, code corrections, or bug reports. You can suggest changes to the visual outputs of the examples. If you have an example you'd like to see in the repo, you can report it or open a Pull Request for your own implementations. Additionally, you can open any title you like in the Issues section. There's currently no specific format for topics, so feel free to open any topic you like.

## License

Distributed under the MIT License. See [LICENSE](/LICENSE) file for more information.
