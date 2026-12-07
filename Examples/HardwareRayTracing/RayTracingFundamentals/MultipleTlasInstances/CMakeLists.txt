set(CURRENT_TARGET_NAME MultipleTlasInstances)
set(CURRENT_EXAMPLE_NAME "Multiple Objects with TLAS Instances")
set(CURRENT_LIB_NAMES Common RayTracingFundamentalsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
