// Wall.h - providni crveni "zid" na ivici igralista (WALL_ANGLE_DEG od vrha brda).
// Mesh se pravi JEDNOM; crta se na kraju scene sa providnoscu (vidi uUnlit u scene.frag).
#ifndef WALL_H
#define WALL_H

#include <glm/glm.hpp>
#include <cmath>
#include <vector>
#include "Config.h"
#include "mesh.hpp"

// Pojas oko vrha brda: donja ivica na povrsini sfere, gornja WALL_HEIGHT metara iznad (duz normale).
// Temena su u svetskim koordinatama (kao teren), pa se crta sa uM = jedinicna matrica.
// TexCoords.y = 0 dole, 1 gore (shader po tome bledi providnost ka vrhu).
inline Mesh makeWallMesh(const glm::vec3& center, float R)
{
    const int SEG = 192;
    const float PI = 3.14159265f;
    float a = glm::radians(cfg::WALL_ANGLE_DEG);
    std::vector<Vertex> v;
    std::vector<unsigned int> idx;
    for (int i = 0; i <= SEG; i++)
    {
        float phi = 2.0f * PI * i / SEG;
        glm::vec3 n(std::sin(a) * std::sin(phi), std::cos(a), std::sin(a) * std::cos(phi));
        glm::vec3 side = glm::normalize(glm::cross(glm::vec3(0, 1, 0), n));   // tangenta na prsten
        glm::vec3 out = glm::normalize(glm::cross(side, n));                  // pravac van igralista
        v.push_back({ center + (R - 0.3f) * n, out, glm::vec2(i * 0.5f, 0.0f) });
        v.push_back({ center + (R + cfg::WALL_HEIGHT) * n, out, glm::vec2(i * 0.5f, 1.0f) });
    }
    for (int i = 0; i < SEG; i++)
    {
        unsigned int b0 = 2 * i, t0 = 2 * i + 1, b1 = 2 * i + 2, t1 = 2 * i + 3;
        idx.insert(idx.end(), { b0, b1, t1, b0, t1, t0 });
    }
    Material m;
    m.kD = glm::vec3(1.0f, 0.12f, 0.08f);
    m.kS = glm::vec3(0.0f);
    m.shine = 1.0f;
    return Mesh(v, idx, std::vector<Texture>(), m, "wall");
}

#endif