#version 460
#extension GL_EXT_ray_tracing : require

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
    uint firstIndex;
    uint vertexOffset;
};

struct BlinnPhongMaterial
{
    vec4 diffuseColor;    // rgb = Diffuse Color
    vec4 specularColor;   // rgb = Specular Color, a = Shininess
    vec4 patternColor;    // rgb = Second color of the pattern, w = Pattern scale (cells per object unit)
    uint patternCallable; // Index of the pattern callable in the callable region of the SBT
};

// Data exchanged with the pattern callable shaders
struct PatternCallData
{
    vec4 positionScale; // xyz = Object-space position, w = Pattern scale
    vec4 normal;        // xyz = Object-space normal
    vec4 color0;        // rgb = First color
    vec4 color1;        // rgb = Second color
    vec3 result;        // Written by the callable shader
};

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

// Location 0 of the callable data (second parameter of executeCallableEXT)
layout(location = 0) callableDataEXT PatternCallData patternData;

// Barycentric coordinates of the hit point for vertex 1 and vertex 2
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor;
    vec4 skyTopColor;
    vec4 lightDirection;
} scene;

layout(set = 0, binding = 3, std430) readonly buffer VertexBuffer
{
    Vertex vertices[];
};

layout(set = 0, binding = 4, std430) readonly buffer IndexBuffer
{
    uint indices[];
};

layout(set = 0, binding = 5, std430) readonly buffer MeshInfoBuffer
{
    MeshInfo meshInfos[];
};

// Mesh index of each instance, in the smae order as the TLAS instances
layout(set = 0, binding = 6, std430) readonly buffer InstanceInfoBuffer
{
    uint instanceMeshIndices[];
};

layout(set = 0, binding = 7, std430) readonly buffer MaterialBuffer
{
    BlinnPhongMaterial materials[];
};

void main()
{
    // gl_InstanceID is the index of the hit instance in the BLAS instance array
    // gl_InstanceCustomIndexEXT is the user value written into the instance
    const MeshInfo mesh = meshInfos[instanceMeshIndices[gl_InstanceID]];
    const BlinnPhongMaterial material = materials[gl_InstanceCustomIndexEXT];

    // gl_PrimitiveID is the index of the hit triangle inside the geometry of its own BLAS
    // And the index values are relative to the first vertex of the mesh
    const uint indexBase = mesh.firstIndex + gl_PrimitiveID * 3;
    const uint i0 = mesh.vertexOffset + indices[indexBase + 0];
    const uint i1 = mesh.vertexOffset + indices[indexBase + 1];
    const uint i2 = mesh.vertexOffset + indices[indexBase + 2];

    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    const vec3 objectNormal = normalize(vertices[i0].normal.xyz * barycentrics.x +
                                        vertices[i1].normal.xyz * barycentrics.y +
                                        vertices[i2].normal.xyz * barycentrics.z);

    // Pattern is evaluated in object-space, so it moves and scales with the instance
    // The hit position is moved slightly inside along the normal, so a position exactly on a cell border doesn't flicker
    const vec3 objectPosition = gl_ObjectRayOriginEXT + gl_ObjectRayDirectionEXT * gl_HitTEXT - objectNormal * 0.001;

    patternData.positionScale = vec4(objectPosition, material.patternColor.w);
    patternData.normal = vec4(objectNormal, 0.0);
    patternData.color0 = material.diffuseColor;
    patternData.color1 = vec4(material.patternColor.rgb, 1.0);
    patternData.result = vec3(0.0);

    // First partameter selects the record in the callable region of the SBT, second one is the callable data location
    executeCallableEXT(material.patternCallable, 0);
    const vec3 albedo = patternData.result;

    // Normals are transformed with the inverse transpose of the object to world matrix
    const vec3 worldNormal = normalize(vec3(objectNormal * gl_WorldToObjectEXT));

    // Blinn-Phong: View direction is the opposite of the ray direction, half vector is between light and the view
    const vec3 lightDirection = normalize(scene.lightDirection.xyz);
    const vec3 viewDirection = -normalize(gl_WorldRayDirectionEXT);
    const vec3 halfVector = normalize(lightDirection + viewDirection);

    const float ambient = scene.lightDirection.w;
    const float NdotL = max(dot(worldNormal, lightDirection), 0.0);
    const float diffuse = (1.0 - ambient) * NdotL;

    // Specular is applied only on the lit side of the surface
    const float shininess = material.specularColor.w;
    const float specular = NdotL > 0.0 ? pow(max(dot(worldNormal, halfVector), 0.0), shininess) : 0.0;

    payloadColor = albedo * (ambient + diffuse) + material.specularColor.rgb * specular;
}
