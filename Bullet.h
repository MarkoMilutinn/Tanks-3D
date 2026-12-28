// Bullet.h - metak (kosi hitac) i balistika.
// Gravitacija vuce ka CENTRU sfere (na vrhu brda to je skoro "dole"). Simulacija ima
// FIKSAN korak BULLET_STEP, pa je putanja ista bez obzira na FPS.
#ifndef BULLET_H
#define BULLET_H

#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>
#include "Config.h"
#include "mesh.hpp"

namespace ballistics
{
    // Jedan korak: gravitacija menja brzinu, brzina menja poziciju (semi-implicitni Euler).
    inline void step(glm::vec3& pos, glm::vec3& vel, const glm::vec3& center, float h)
    {
        glm::vec3 up = glm::normalize(pos - center);   // "gore" u tacki pos
        vel -= up * cfg::GRAVITY * h;
        pos += vel * h;
    }

    // Da li duz p0->p1 prolazi kroz povrsinu sfere (ulazi unutra)? t je udeo duzi (0..1) u tacki udara.
    // Proveravamo CELU duz, a ne samo krajnju tacku, da brz metak ne "preskoci" teren.
    inline bool segmentHitsSphere(const glm::vec3& p0, const glm::vec3& p1,
        const glm::vec3& center, float R, float& t)
    {
        glm::vec3 o = p0 - center, d = p1 - p0;
        float a = glm::dot(d, d);
        if (a < 1e-12f) return false;
        float b = 2.0f * glm::dot(o, d);
        float c = glm::dot(o, o) - R * R;
        float disc = b * b - 4.0f * a * c;
        if (disc < 0.0f) return false;
        float t0 = (-b - std::sqrt(disc)) / (2.0f * a);
        if (t0 < 0.0f || t0 > 1.0f) return false;
        t = t0;
        return true;
    }

    // Da li duz p0->p1 prolazi kroz kutiju (bmin..bmax)? Metoda "ploca" (slab): za svaku osu nadjemo
    // interval t u kome je duz unutar te ploce; presek tri intervala je prazan ili je pogodak.
    // t je udeo duzi (0..1) u tacki ulaska. Kutija je zadata u LOKALNIM koordinatama objekta.
    inline bool segmentHitsBox(const glm::vec3& p0, const glm::vec3& p1,
        const glm::vec3& bmin, const glm::vec3& bmax, float& t)
    {
        glm::vec3 d = p1 - p0;
        float t0 = 0.0f, t1 = 1.0f;
        for (int i = 0; i < 3; i++)
        {
            if (std::abs(d[i]) < 1e-8f)
            {
                if (p0[i] < bmin[i] || p0[i] > bmax[i]) return false;   // paralelno i van ploce
            }
            else
            {
                float inv = 1.0f / d[i];
                float ta = (bmin[i] - p0[i]) * inv, tb = (bmax[i] - p0[i]) * inv;
                if (ta > tb) std::swap(ta, tb);
                t0 = std::max(t0, ta);
                t1 = std::min(t1, tb);
                if (t0 > t1) return false;
            }
        }
        t = t0;
        return true;
    }
}

struct Bullet
{
    glm::vec3 pos, vel;
    float age = 0.0f;
    float acc = 0.0f;       // vreme koje jos nije "potroseno" fiksnim koracima
    bool alive = true;

    Bullet(const glm::vec3& p, const glm::vec3& v) : pos(p), vel(v) {}

    enum class Result { None, Terrain, Target };
    int hitTarget = -1;     // koja meta je pogodjena (kad je Result::Target)

    // Pomera metak za dt (u fiksnim koracima). Za svaki korak proverava teren (sfera) i mete.
    // targetTest(a, b, t, id) je funkcija koju daje pozivalac: da li duz a->b pogadja neku metu;
    // vraca true, udeo t i indeks mete. Ako se pogode i teren i meta, vazi ono sto je blize.
    // Vraca sta je pogodjeno; tada metak vise nije ziv, a tacka udara je u hit.
    template <typename TargetTest>
    Result update(float dt, const glm::vec3& center, float R, TargetTest&& targetTest, glm::vec3& hit)
    {
        acc += dt;
        age += dt;
        while (acc >= cfg::BULLET_STEP)
        {
            acc -= cfg::BULLET_STEP;
            glm::vec3 old = pos;
            ballistics::step(pos, vel, center, cfg::BULLET_STEP);

            float tTerrain = 2.0f, tTarget = 2.0f;
            int id = -1;
            ballistics::segmentHitsSphere(old, pos, center, R, tTerrain);   // ostaje 2 ako nema udara
            targetTest(old, pos, tTarget, id);                              // ostaje 2 ako nema pogotka
            if (tTerrain <= 1.0f || tTarget <= 1.0f)
            {
                alive = false;
                if (tTarget <= tTerrain) { hit = old + (pos - old) * tTarget; hitTarget = id; return Result::Target; }
                hit = old + (pos - old) * tTerrain;
                return Result::Terrain;
            }
        }
        if (age > cfg::BULLET_MAX_TIME) alive = false;
        return Result::None;
    }
};

// Mali mesh granate (valjak sa kupastim vrhom) duz z ose, pravi se JEDNOM. Crta se sa iskljucenim
// culling-om, pa redosled temena nije bitan.
inline Mesh makeShellMesh()
{
    const int SEG = 12;
    const float PI = 3.14159265f, r = 0.12f, zBack = -0.45f, zMid = 0.20f, zTip = 0.60f;
    std::vector<Vertex> v;
    std::vector<unsigned int> idx;
    auto add = [&](glm::vec3 p, glm::vec3 n) { v.push_back({ p, glm::normalize(n), glm::vec2(0.0f) }); return (unsigned int)(v.size() - 1); };

    unsigned int tip = add(glm::vec3(0, 0, zTip), glm::vec3(0, 0, 1));
    unsigned int backC = add(glm::vec3(0, 0, zBack), glm::vec3(0, 0, -1));
    std::vector<unsigned int> backRing, midRing, midCone;
    for (int i = 0; i < SEG; i++)
    {
        float a = 2.0f * PI * i / SEG;
        glm::vec3 radial(std::cos(a), std::sin(a), 0.0f);
        backRing.push_back(add(glm::vec3(radial.x * r, radial.y * r, zBack), radial));
        midRing.push_back(add(glm::vec3(radial.x * r, radial.y * r, zMid), radial));
        midCone.push_back(add(glm::vec3(radial.x * r, radial.y * r, zMid), radial * 0.9f + glm::vec3(0, 0, 0.45f)));
    }
    for (int i = 0; i < SEG; i++)
    {
        int j = (i + 1) % SEG;
        idx.insert(idx.end(), { backRing[i], backRing[j], midRing[j], backRing[i], midRing[j], midRing[i] });  // valjak
        idx.insert(idx.end(), { midCone[i], midCone[j], tip });                                              // vrh
        idx.insert(idx.end(), { backC, backRing[j], backRing[i] });                                          // zadnja kapa
    }
    Material m;
    m.kD = glm::vec3(0.9f, 0.7f, 0.15f);
    m.kS = glm::vec3(1.0f);
    m.shine = 64.0f;
    return Mesh(v, idx, std::vector<Texture>(), m, "shell");
}

#endif