set(CURRENT_TARGET_NAME RayTracedShadowsMultiple)
set(CURRENT_EXAMPLE_NAME "Ray Traced Hard Shadows with Multiple Light Sources and Instance Masks")
set(CURRENT_LIB_NAMES Common RayTracedLightingShadowsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
