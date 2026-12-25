set(CURRENT_TARGET_NAME TexturedAreaLights)
set(CURRENT_EXAMPLE_NAME "Textured Area Lights with Luminance Importance Sampling")
set(CURRENT_LIB_NAMES Common RayTracedLightingShadowsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
