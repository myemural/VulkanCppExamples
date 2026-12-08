set(CURRENT_TARGET_NAME RayTracedBasicTextures)
set(CURRENT_EXAMPLE_NAME "Basic Texturing in Closest-Hit Shaders")
set(CURRENT_LIB_NAMES Common RayTracingFundamentalsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
