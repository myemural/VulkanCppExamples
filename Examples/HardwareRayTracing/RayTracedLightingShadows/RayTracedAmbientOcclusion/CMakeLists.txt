set(CURRENT_TARGET_NAME RayTracedAmbientOcclusion)
set(CURRENT_EXAMPLE_NAME "Ray Traced Ambient Occlusion with A-Trous Wavelet Filter Denoising")
set(CURRENT_LIB_NAMES Common RayTracedLightingShadowsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
