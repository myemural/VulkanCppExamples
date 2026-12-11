#version 460
#extension GL_EXT_ray_tracing : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

struct Sphere
{
    vec4 centerRadius; // xyz = Object space center, w = Radius
    vec4 color;        // rgb = Diffuse color
};

// Hit attribute is passed to the closest hit shader of the same hit group
hitAttributeEXT vec3 hitNormal;

layout(set = 0, binding = 3, std430) readonly buffer SphereBuffer
{
    Sphere spheres[];
};

void main()
{
    // gl_PrimitiveID is the index of the AABB in the BLAS, which is also the index of the sphere
    const Sphere sphere = spheres[gl_PrimitiveID];
    const vec3 center = sphere.centerRadius.xyz;
    const float radius = sphere.centerRadius.w;

    // Ray is used in object space, the space of the AABBs (direction may not be normalized if the instance is scaled)
    const vec3 origin = gl_ObjectRayOriginEXT;
    const vec3 direction = gl_ObjectRayDirectionEXT;

    // Solve "|origin + t * direction - center|^2 = radius^2", which is "a * t^2 + 2 * b * t + c = 0"
    const vec3 oc = origin - center;
    const float a = dot(direction, direction);
    const float b = dot(oc, direction);

    // Discriminant is calculated from the closest point of the ray to the center instead of "b^2 - a * c"
    // This is more precise when the sphere is small compared to its distance
    const vec3 closestOffset = oc - (b / a) * direction;
    const float discriminant = radius * radius - dot(closestOffset, closestOffset);
    if (discriminant < 0.0) {
        return; // Ray misses the sphere, no intersection is reported
    }

    const float sqrtDiscriminant = sqrt(a * discriminant);
    const float tNear = (-b - sqrtDiscriminant) / a;
    const float tFar = (-b + sqrtDiscriminant) / a;

    // Near hit is used when the ray starts outside the sphere, far hit when it starts inside
    // reportIntersectionEXT accepts the hit only if t is between gl_RayTminEXT and the current closest t
    const float t = tNear >= gl_RayTminEXT ? tNear : tFar;
    if (t < gl_RayTminEXT || t > gl_RayTmaxEXT) {
        return;
    }

    hitNormal = (origin + t * direction - center) / radius;

    // Second parameter is the hit kind, it can be read with gl_HitKindEXT in the hit shaders
    reportIntersectionEXT(t, 0);
}
