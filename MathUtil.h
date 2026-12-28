// MathUtil.h - male matematicke funkcije (iz 2D: approach, clampf).
#ifndef MATHUTIL_H
#define MATHUTIL_H

#include <cmath>
#include <glm/glm.hpp>

// Pomera v ka cilju target za najvise maxDelta (ubrzanje bez preskakanja cilja).
// Poziva se svaki frejm: v = approach(v, target, ubrzanje * dt).
inline float approach(float v, float target, float maxDelta)
{
    if (v < target) { v += maxDelta; if (v > target) v = target; }
    else if (v > target) { v -= maxDelta; if (v < target) v = target; }
    return v;
}

// Svodi razliku uglova (stepeni) na opseg (-180, 180], da kupola ide kracim putem.
inline float wrapAngle(float a)
{
    while (a > 180.0f) a -= 360.0f;
    while (a <= -180.0f) a += 360.0f;
    return a;
}

// Pravi matricu rotacije ciji je z-pravac dir (jedinicni); koristi se da se metak okrene
// u pravcu leta. x = cross(gore, z), y = cross(z, x).
inline glm::mat4 orientZ(const glm::vec3& dir)
{
    glm::vec3 upHint = (std::abs(dir.y) > 0.99f) ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
    glm::vec3 x = glm::normalize(glm::cross(upHint, dir));
    glm::vec3 y = glm::cross(dir, x);
    glm::mat4 m(1.0f);
    m[0] = glm::vec4(x, 0.0f);
    m[1] = glm::vec4(y, 0.0f);
    m[2] = glm::vec4(dir, 0.0f);
    return m;
}

#endif