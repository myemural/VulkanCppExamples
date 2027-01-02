# Hardware-Accelerated Ray Tracing

This section contains Vulkan examples that related to hardware-accelerated real-time ray tracing. It starts with the fundamentals of the ray tracing API (acceleration structures, ray tracing pipeline, shader binding table and ray queries) and continues with the real-time ray tracing techniques like shadows, reflections, global illumination, denoising and path tracing.

## [Ray Tracing Fundamentals](/Examples/HardwareRayTracing/RayTracingFundamentals)

- Enabling the ray tracing extensions and the required Vulkan features (buffer device address etc.)
- Querying the ray tracing pipeline and acceleration structure properties of the device
- Creating and building a bottom-level acceleration structure (BLAS) from triangle geometry
- Creating instance data and building a top-level acceleration structure (TLAS)
- Writing ray generation, miss and closest-hit shaders
- Creating a ray tracing pipeline with shader groups
- Creating a shader binding table (SBT) with proper alignments
- Tracing rays with `vkCmdTraceRaysKHR` and presenting the storage image
- Creating a cube with BLAS and applying transforms via `VkVkTransformMatrixKHR`
- Using the same buffer for both acceleration structure build and a storage buffer
- Fetching hit-triangle data with `gl_PrimitiveID` and barycentrics, transforming normals with `gl_WorldToObjectEXT`, and Lambert shading with a sky gradient
- Reusing one BLAS many times in the TLAS with different instance transforms
- Building several BLASes from shared vertex and index buffers
- Using `gl_InstanceCustomIndexEXT` to select per-mesh data in the hit shader
- Blinn-Phong shading in the closest hit shader
- Assigning per-instance materials with `gl_InstanceCustomIndexEXT`
- Keeping material parameters in a storage buffer array that is shared by the instances
- Shading different materials with one closest hit shader
- Creating several triangle hit groups with different closest hit shaders in one ray tracing pipeline
- Placing multiple hit records into the hit region of the SBT
- Selecting one hit group of each instance with `instanceShaderBindingTableRecordOffset` field
- Adding shader record data to SBT records and reading it in shaders via `shaderRecordEXT`
- Drawing triangle edges with barycentric coordinates in a closest hit shader
- Interpolating texture coordinates of the hit point with barycentric coordinates
- Using a bindless texture array (descriptor indexing) in a closest-hit shader
- Sampling textures with an explicit LOD in ray tracing shaders
- Building non-opaque geometries so the any-hit shader is invoked for their hits
- Adding an any-hit shader to a triangle hit group together with the closest-hit shader
- Alpha testing with an opacity texture using `ignoreIntersectionEXT` in the any-hit shader
- Adding callable shaders to a ray tracing pipeline as general shader groups
- Placing callable records into the callable region of the SBT
- Calling a callable shader with `executeCallableEXT` and exchanging data with `callableDataEXT` and `callableDataInEXT`
- Selecting the callable shader per material
- Evaluating procedural patterns in object-space
- Building a BLAS from AABB (procedural) geometry instead of triangles
- Creating a procedural hit group with an intersection shader and a closest hit shader
- Solving the ray-sphere intersection in an intersection shader and reporting it with `reportIntersectionEXT`
- Passing custom hit attributes from the intersection shader to the closest hit shader
- Tracing rays from a fragment shader with ray queries (`GL_EXT_ray_query`)
- Initializing a ray query and running its traversal loop with `rayQueryProceedEXT`
- Reading the committed intersection data instead of the hit shader built-ins
- Replacing the closest hit and miss shaders with the committed intersection type check

## [Acceleration Structure Management](/Examples/HardwareRayTracing/AccelerationStructureManagement)

- Enabling ray tracing support of the scene API with the scene config
- Building one BLAS for each unique mesh and one TLAS instance for each renderable scene object
- Fetching and interpolating vertex normals from the scene geometry buffer (16-bit indices) in the closest hit shader
- Cook-Torrance direct lighting without shadows in the closest hit shader
- Loading a glTF model into a ray traced scene with the scene API
- Fetching and interpolating normals, tangents and texture coordinates of the hit triangle in the closest hit shader
- Building the TBS basis in world-space and applying normal mapping in the closest hit shader
- Rebuilding the TLAS every frame with the new transforms of the moving scene objects (BLASes stay same)
- Writing the instance buffer in the GPU timeline with `vkCmdUpdateBuffer`, so one instance buffer and one TLAS are enough for all frames in flight
- Taking the transforms of the hit objects from the TLAS instances (`gl_ObjectToWorldEXT`, `gl_WorldToObjectEXT`) for correct lighting
- Enabling the `VK_KHR_ray_tracing_position_fetch` extension and its features
- Reading the vertex positions of the hit triangle with `gl_HitTriangleVertexPositionsEXT`
- Calculating the flat face normal from the fetched positions without the geometry buffer and geometry info buffer

## [Ray Traced Lighting and Shadows](/Examples/HardwareRayTracing/RayTracedLightingShadows)

- Evaluating multiple lights in a loop in the closest hit shader with Cook-Torrance BRDF in Vulkan ray tracing pipeline
- Showing lights with emissive scene objects (emissive color material component)
- Tracing shadow rays from the closest hit shader (ray recursion depth 2)
- Using `gl_RayFlagsTerminateOnFirstHitEXT` and `gl_RayFlagsSkipClosestHitShaderEXT` ray flags for visibility tests
- Adding a second miss shader for the shadow rays and selecting it with the miss index
- Using a separate payload location for the shadow rays
- Avoiding self-intersection by offsetting the ray origin along the geometric normal
- Tracing one shadow ray for each light from the light buffer in the closest hit shader
- Limiting the shadow rays with the distance to point lights and spotlights
- Skipping the shadow rays of the lights which can't contribute
- Excluding objects from the shadow rays with instance masks and the cull mask of the ray
- Treating area lights as ordinary scene objects with an emissive material (no light shape parameters)
- Monte Carlo estimation of direct lighting by sampling points on the light surface (area density to solid angle conversation)
- Applying white noise (PCG hash), low-discrepancy (R2 sequence with per-pixel rotation) and blue noise sampling techniques
- Changing samples per pixel (SPP) at runtime and comparing the noise of the techniques
- Soft shadows from area lights: A shadow ray to every sampled light point, stopped just before the light surface
- Writing the transforms of moving emissive objects into a per-frame buffer
- Progressive accumulation: Running average of the frames in an RGBA32F image and resetting it when the camera, an object or the settings change
- Changing the blue noise samples in every frame (R2 sequence in fixed point) so the accumulated frames add new sample points
- Joint bilateral filter in a compute shader: Spatial Gaussian, depth and normal weights, albedo demodulation and a radius that shrinks with the accumulated frame count
- Modeling the sun as a directional light with an angular radius
- Uniform sampling of directions inside a cone (PDF over the solid angle)
- Contact hardening: Penumbra width grows with the distance between the occluder and the receiver
- Drawing the sun disk in the miss shader with the same angular size
- Finding the emitters of a scene with a compute pass (flux of every triangle, zero flux triangles are skipped)
- Approximating the average of an emissive texture over a triangle
- Building an alias table on the CPU (Vose's method) and selecting a triangle in O(1) on the CPU
- Comparing uniform and flux-weighted triangle selection at the same sample count
- Using an image as an area light: Emitted radiance is read from the emissive texture at the sampled point
- Mapping a point in texture space to the surface of a planar light (affine UV to position mapping)
- Importance sampling an image by walking down its mip chain (2x2 texel choices by luminance)
- Probability density of the selected texel and its conversion from the UV square to the area of the light
- Ray traced ambient occlusion: Cosine weighted directions around the normal and short rays (AO radius) that only look for any hit
- Keeping the ambient occlusion apart from the direct light and compositing them after filter
- Edge-avoiding À-Trous wavelet filter: A 5x5 B3 spline kernel applied in several compute passes with growing gaps between the taps (1, 2, 4, 8, 16 pixels)
- Motion of every pixel: Previous position of the hit point from the previous object transform, projected with the previous view-projection matrix
- Reprojection with bilinear interpolation of the history and disocclusion detection with the hit distance and the normal
- Temporal accumulation with a history length per pixel and an exponential moving average after the length limit
- Neighborhood min/max clamp of the history against ghosting of the moving shadows and lights
- Selecting one light for every sample by its flux with an alias table, instead of sampling every light
- Combining the probabilities of the light, triangle and point selections into one area density
- Using the same flux pass for the mesh lights and the area lights
- Keeping the cost of a pixel constant (one shadow ray for each sample) while the light count grows

## [Ray Traced Reflections and Transparency](/Examples/HardwareRayTracing/RayTracedReflectionsTransparency)

TBD
