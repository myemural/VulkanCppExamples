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

TBD
