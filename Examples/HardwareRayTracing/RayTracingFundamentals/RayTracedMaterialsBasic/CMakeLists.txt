set(CURRENT_TARGET_NAME RayTracedMaterialsBasic)
set(CURRENT_EXAMPLE_NAME "Per-Object Materials with Same Closest-Hit Shader")
set(CURRENT_LIB_NAMES Common RayTracingFundamentalsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
