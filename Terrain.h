// Terrain.h - teren je sfera. Mesh se pravi JEDNOM (static draw), u petlji se samo crta.
// Centar sfere je (0, -R, 0), pa je njen vrh (brdo) u (0, 0, 0).
// Pol UV mreze je na Z osi (ne na vrhu brda), da se tekstura ne sabija tamo gde se igra.
// Sah-tabla (dve nijanse zelene) se pravi u memoriji i sluzi da se vidi kretanje.
#ifndef TERRAIN_H
#define TERRAIN_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <cmath>
#include <vector>
#include "Config.h"
#include "mesh.hpp"

struct Terrain
{
    glm::vec3 center;
    float R;
    Mesh mesh;

    Terrain(float radius) : center(0.0f, -radius, 0.0f), R(radius), mesh(build(radius)) {}

    // Ugao (stepeni) izmedju normale na sferi i vertikale = udaljenost od vrha brda.
    static float angleFromTopDeg(const glm::vec3& n)
    {
        return glm::degrees(std::acos(glm::clamp(n.y, -1.0f, 1.0f)));
    }

    // Presek zraka (o + t*d, d jedinicni) sa sferom. Vraca true i najmanje pozitivno t
    // ako zrak pogadja sferu spolja. Koristi se za tacku nisanjenja kamere.
    bool rayHit(const glm::vec3& o, const glm::vec3& d, float& t) const
    {
        glm::vec3 oc = o - center;
        float b = 2.0f * glm::dot(oc, d);
        float c = glm::dot(oc, oc) - R * R;
        float disc = b * b - 4.0f * c;       // a = 1 jer je d jedinicni
        if (disc < 0.0f) return false;
        float t0 = (-b - std::sqrt(disc)) / 2.0f;
        if (t0 <= 0.0f) return false;
        t = t0;
        return true;
    }

private:
    // Pravi sah-tabla teksturu u memoriji (dve nijanse zelene), vraca GL id.
    static unsigned int makeCheckerTexture()
    {
        const int N = 64, SQ = 16;   // 64x64 piksela, kvadrat 16 piksela (4x4 kvadrata po teksturi)
        unsigned char px[N * N * 3];
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
            {
                bool a = ((x / SQ) + (y / SQ)) % 2 == 0;
                unsigned char* p = &px[(y * N + x) * 3];
                p[0] = a ? 62 : 84; p[1] = a ? 100 : 130; p[2] = a ? 40 : 56;
            }
        unsigned int id;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, N, N, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        // anizotropno filtriranje: manje moirea kad se teren gleda pod malim uglom (ako grafika podrzava)
        if (GLEW_EXT_texture_filter_anisotropic)
        {
            float maxAniso = 1.0f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAniso < 8.0f ? maxAniso : 8.0f);
        }
        return id;
    }

    // Generise temena i indekse sfere (UV sfera). Normala temena je pravac od centra.
    static Mesh build(float R)
    {
        const int LON = cfg::SPHERE_LON, LAT = cfg::SPHERE_LAT;
        const float PI = 3.14159265f;
        glm::vec3 c(0.0f, -R, 0.0f);
        // koliko se puta tekstura ponavlja po obimu / po meridijanu
        float repU = (2.0f * PI * R) / cfg::TEX_TILE_METERS;
        float repV = (PI * R) / cfg::TEX_TILE_METERS;

        std::vector<Vertex> v;
        for (int i = 0; i <= LAT; i++)
        {
            float theta = PI * i / LAT;             // 0..PI od pola (Z osa)
            for (int j = 0; j <= LON; j++)
            {
                float phi = 2.0f * PI * j / LON;
                glm::vec3 dir(std::sin(theta) * std::cos(phi), std::sin(theta) * std::sin(phi), std::cos(theta));
                Vertex vert;
                vert.Position = c + R * dir;
                vert.Normal = dir;
                vert.TexCoords = glm::vec2(repU * j / LON, repV * i / LAT);
                v.push_back(vert);
            }
        }
        std::vector<unsigned int> idx;
        for (int i = 0; i < LAT; i++)
            for (int j = 0; j < LON; j++)
            {
                unsigned int a = i * (LON + 1) + j, b = a + (LON + 1), cc = a + 1, d = b + 1;
                // redosled temena je CCW gledano SPOLJA (lice trougla gleda od centra sfere), pa culling radi ispravno
                idx.push_back(a); idx.push_back(d); idx.push_back(cc);
                idx.push_back(a); idx.push_back(b); idx.push_back(d);
            }

        Texture tex;
        tex.id = makeCheckerTexture();
        tex.type = "uDiffMap";
        tex.path = "generated";
        Material m;
        m.kD = glm::vec3(1.0f);
        m.kS = glm::vec3(0.0f);
        m.shine = 8.0f;
        return Mesh(v, idx, std::vector<Texture>{tex}, m, "terrain");
    }
};

#endif