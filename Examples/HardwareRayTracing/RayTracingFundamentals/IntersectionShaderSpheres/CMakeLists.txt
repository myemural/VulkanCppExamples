set(CURRENT_TARGET_NAME IntersectionShaderSpheres)
set(CURRENT_EXAMPLE_NAME "Analytic Spheres with Intersection Shaders")
set(CURRENT_LIB_NAMES Common RayTracingFundamentalsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
