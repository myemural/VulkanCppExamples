#version 460
#extension GL_EXT_ray_query : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

struct Vertex
{
    vec4 position;
    vec4 normal;
};

struct MeshInfo
{
    vec4 baseColor;
    uint firstIndex;
    uint vertexOffset;
    uint padding0;
    uint padding1;
};

layout(location = 0) in vec2 fragUv;

layout(location = 0) out vec4 outColor;

layout(push_constant) uniform CameraPushConstants
{
    mat4 viewInverse;
    mat4 projInverse;
} camera;

layout(set = 0, binding = 0) uniform accelerationStructureEXT topLevelAS;

layout(set = 0, binding = 1) uniform SceneUbo
{
    vec4 skyBottomColor;
    vec4 skyTopColor;
    vec4 lightDirection;
    vec4 specular;
} scene;

layout(set = 0, binding = 2, std430) readonly buffer VertexBuffer
{
    Vertex vertices[];
};

layout(set = 0, binding = 3, std430) readonly buffer IndexBuffer
{
    uint indices[];
};

layout(set = 0, binding = 4, std430) readonly buffer MeshInfoBuffer
{
    MeshInfo meshInfos[];
};

const float kRayTMin = 0.001;
const float kRayTMax = 10000.0;

vec3 ShadeMissSky(const vec3 direction)
{
    // Map the Y component of the ray direction from [-1, 1] to [0, 1]
    const float t = normalize(direction).y * 0.5 + 0.5;
    return mix(scene.skyBottomColor.rgb, scene.skyTopColor.rgb, t);
}

vec3 ShadeHit(const rayQueryEXT rayQuery, const vec3 rayDirection)
{
    // Committed intersection data replaces the built-ins of the hit shaders (gl_InstanceCustomIndexEXT,
    // gl_PrimitiveID, hit attributes and gl_WorldToObjectEXT)
    const int customIndex = rayQueryGetIntersectionInstanceCustomIndexEXT(rayQuery, true);
    const int primitiveIndex = rayQueryGetIntersectionPrimitiveIndexEXT(rayQuery, true);
    const vec2 hitBarycentrics = rayQueryGetIntersectionBarycentricsEXT(rayQuery, true);
    const mat4x3 worldToObject = rayQueryGetIntersectionWorldToObjectEXT(rayQuery, true);

    // Mesh index was written into the instanceCustomIndex field of the instance
    const MeshInfo mesh = meshInfos[customIndex];

    // Primitive index is the index of the hit triangle inside the geometry of its own BLAS
    const uint indexBase = mesh.firstIndex + uint(primitiveIndex) * 3;
    const uint i0 = mesh.vertexOffset + indices[indexBase + 0];
    const uint i1 = mesh.vertexOffset + indices[indexBase + 1];
    const uint i2 = mesh.vertexOffset + indices[indexBase + 2];

    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    const vec3 objectNormal = normalize(vertices[i0].normal.xyz * barycentrics.x +
    vertices[i1].normal.xyz * barycentrics.y +
    vertices[i2].normal.xyz * barycentrics.z);

    // Normals are transformed with the inverse transpose of the object to world matrix
    const vec3 worldNormal = normalize(vec3(objectNormal * worldToObject));

    // Blinn-Phong: View direction is the opposite of the ray direction, half vector is between light and view
    const vec3 lightDirection = normalize(scene.lightDirection.xyz);
    const vec3 viewDirection = -rayDirection;
    const vec3 halfVector = normalize(lightDirection + viewDirection);

    const float ambient = scene.lightDirection.w;
    const float NdotL = max(dot(worldNormal, lightDirection), 0.0);
    const float diffuse = (1.0 - ambient) * NdotL;

    // Specular is applied only on the lit side of the surface
    const float shininess = scene.specular.w;
    const float specular = NdotL > 0.0 ? pow(max(dot(worldNormal, halfVector), 0.0), shininess) : 0.0;

    return mesh.baseColor.rgb * (ambient + diffuse) + scene.specular.rgb * specular;
}

void main()
{
    // Pixel center in normalized device coordinates ([-1, 1], Y is down because of the flipped projection)
    // The fullscreen triangle gives (0, 0) at the top-left corner of the screen
    const vec2 ndc = fragUv * 2.0 - 1.0;

    // Camera position and the direction through the pixel in world space
    const vec4 origin = camera.viewInverse * vec4(0.0, 0.0, 0.0, 1.0);
    const vec4 target = camera.projInverse * vec4(ndc, 1.0, 1.0);
    const vec3 direction = normalize((camera.viewInverse * vec4(normalize(target.xyz / target.w), 0.0)).xyz);

    // Initialize the ray query with the same parameters as traceRayEXT (without SBT and payload parameters)
    rayQueryEXT rayQuery;
    rayQueryInitializeEXT(rayQuery, topLevelAS, gl_RayFlagsOpaqueEXT, 0xFF, origin.xyz, kRayTMin, direction, kRayTMax);

    // Traversal Loop: rayQueryProceedEXT returns true while there is a candidate that the shader must decide (non-opaque
    // triangle or AABB), all geometries are opaque here, so the hardware commits the hits itself and the loop body is
    // never executed
    while (rayQueryProceedEXT(rayQuery)) {
    }

    // Committed intersection plays the role of the closest hit and miss shaders
    vec3 color;
    if (rayQueryGetIntersectionTypeEXT(rayQuery, true) == gl_RayQueryCommittedIntersectionTriangleEXT) {
        color = ShadeHit(rayQuery, direction);
    } else {
        color = ShadeMissSky(direction);
    }

    outColor = vec4(color, 1.0);
}
