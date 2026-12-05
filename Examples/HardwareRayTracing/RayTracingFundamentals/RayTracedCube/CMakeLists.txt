set(CURRENT_TARGET_NAME RayTracedCube)
set(CURRENT_EXAMPLE_NAME "Ray Tracing a Cube with Camera Control")
set(CURRENT_LIB_NAMES Common RayTracingFundamentalsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
