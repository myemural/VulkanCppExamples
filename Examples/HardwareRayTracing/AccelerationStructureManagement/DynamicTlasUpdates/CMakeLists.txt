set(CURRENT_TARGET_NAME DynamicTlasUpdates)
set(CURRENT_EXAMPLE_NAME "Dynamic TLAS Updates for Moving Objects")
set(CURRENT_LIB_NAMES Common AccelerationStructureManagementBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
