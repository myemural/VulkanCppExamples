set(CURRENT_TARGET_NAME MeshLightsEmissiveTextures)
set(CURRENT_EXAMPLE_NAME "Mesh Lights with Emissive Textures")
set(CURRENT_LIB_NAMES Common RayTracedLightingShadowsBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
