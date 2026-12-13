set(CURRENT_TARGET_NAME RayTracedScene)
set(CURRENT_EXAMPLE_NAME "Building Scenes with Ray Tracing Pipeline")
set(CURRENT_LIB_NAMES Common AccelerationStructureManagementBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
