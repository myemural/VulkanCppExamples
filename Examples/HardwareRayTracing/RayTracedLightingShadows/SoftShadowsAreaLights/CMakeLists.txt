set(CURRENT_TARGET_NAME SoftShadowsAreaLights)
set(CURRENT_EXAMPLE_NAME "Soft Shadows from Area Lights with Progressive Accumulation and Bilateral Filter Denoising")
set(CURRENT_LIB_NAMES Common RayTracedLightingShadowsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
