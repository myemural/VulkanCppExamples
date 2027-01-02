set(CURRENT_TARGET_NAME RayTracedMirrorReflections)
set(CURRENT_EXAMPLE_NAME "Mirror Reflections with HDR Environment Sky and Iterative Tracing")
set(CURRENT_LIB_NAMES Common RayTracedReflectionsTransparencyBase)

include(BuildTarget)
include(CompileShaders)

build_target(${CURRENT_TARGET_NAME} "${CURRENT_LIB_NAMES}" "${CURRENT_EXAMPLE_NAME}")
compile_shaders_for_target(${CURRENT_TARGET_NAME})
