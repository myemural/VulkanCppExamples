set(CURRENT_TARGET_NAME RayTracedGltfModel)
set(CURRENT_EXAMPLE_NAME "Loading glTF Models on Ray Traced Scene")
set(CURRENT_LIB_NAMES Common AccelerationStructureManagementBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
