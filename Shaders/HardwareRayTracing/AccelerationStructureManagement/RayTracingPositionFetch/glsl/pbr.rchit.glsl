#version 460
#extension GL_EXT_ray_tracing : require
#extension GL_EXT_ray_tracing_position_fetch : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 lightDirection; // xyz = Direction towards the light, w = Ambient intensity
    vec4 lightColor;     // rgb = Light color, w = Light intensity
} scene;

struct SceneTransform
{
    mat4 model;
    mat4 normalMatrix;
};

layout(std430, set = 0, binding = 3) readonly buffer SceneTransformBuffer
{
    SceneTransform transforms[];
};

struct SceneMaterial
{
    vec4 albedoColor;
    float roughness;
    float metallic;
};

layout(std430, set = 0, binding = 4) readonly buffer SceneMaterialBuffer
{
    SceneMaterial materials[];
};

const float PI = 3.14159265;

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return a2 / max(denom, 0.0000001);
}

float geometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    float denom = NdotV * (1.0 - k) + k;

    return NdotV / denom;
}

float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggxV = geometrySchlickGGX(NdotV, roughness);
    float ggxL = geometrySchlickGGX(NdotL, roughness);

    return ggxV * ggxL;
}

void main()
{
    // Object ID of the hit object (written into the instance custom index by the scene)
    const uint objectId = gl_InstanceCustomIndexEXT;

    // Object space positions of the three vertices of the hit triangle, read directly from the BLAS
    const vec3 p0 = gl_HitTriangleVertexPositionsEXT[0];
    const vec3 p1 = gl_HitTriangleVertexPositionsEXT[1];
    const vec3 p2 = gl_HitTriangleVertexPositionsEXT[2];

    // Face (geometric) normal of the triangle, same for all points on it (flat shading)
    const vec3 objectNormal = cross(p1 - p0, p2 - p0);

    // Transform the normal to world space with the normal matrix of the scene transform buffer
    vec3 N = normalize(mat3(transforms[objectId].normalMatrix) * objectNormal);
    const vec3 V = -normalize(gl_WorldRayDirectionEXT);

    // Face culling is disabled for the instances, so back faces are shaded with the flipped normal
    if (dot(N, V) < 0.0) {
        N = -N;
    }

    const vec3 L = normalize(scene.lightDirection.xyz);
    const vec3 H = normalize(L + V);

    // Get material values of the object
    const SceneMaterial material = materials[objectId];

    vec3 albedo = material.albedoColor.rgb;
    float roughness = material.roughness;
    roughness = clamp(roughness, 0.04, 1.0);
    float metallic = material.metallic;

    const vec3 radiance = scene.lightColor.rgb * scene.lightColor.w;

    // Calculate required dot products
    const float NdotL = max(dot(N, L), 0.0);
    const float NdotV = max(dot(N, V), 0.0);

    // Calculate FDG equations
    const vec3 F0 = mix(vec3(0.04), albedo, metallic);
    const vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    const float D = distributionGGX(N, H, roughness);
    const float G = geometrySmith(N, V, L, roughness);

    // Specular calculation
    const vec3 specular = (D * G * F) / max(4.0 * NdotV * NdotL, 0.0001);

    // Energy conservation and diffuse calculation
    const vec3 kD = (1.0 - F) * (1.0 - metallic);
    const vec3 diffuseBrdf = kD * albedo / PI;

    // Outgoing light (direct light without shadows and a constant ambient term)
    const vec3 Lo = (diffuseBrdf + specular) * radiance * NdotL;
    const vec3 ambient = albedo * scene.lightDirection.w;
    const vec3 color = Lo + ambient;

    // Apply simple reinhard tone mapping for HDR to LDR
    payloadColor = color / (color + vec3(1.0));
}
