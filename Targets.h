// Targets.h - mete: tenkovi koji stoje na fiksnim mestima. Pogodjena meta eksplodira, tamni (crno-sivo)
// i ostaje kao olupina; kupola (sa cevi) odleti kao komad sa gravitacijom, vrti se i padne na teren.
#ifndef TARGETS_H
#define TARGETS_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <cstdlib>
#include <vector>
#include "Config.h"
#include "Tank.h"
#include "Terrain.h"
#include "Bullet.h"

struct Target
{
    Tank tank;              // isti tip kao igrac: pozicija na sferi, kupola, cev
    bool alive = true;

    // kupola koja je odletela (samo kad je meta unistena)
    glm::vec3 dPos = glm::vec3(0.0f), dVel = glm::vec3(0.0f), dAxis = glm::vec3(0, 1, 0);
    float dSpin = 0.0f;                 // rad/s oko dAxis
    glm::mat4 dOrient = glm::mat4(1.0f);
    bool landed = false;

    // Sredina kupole u koordinatama modela (oko nje se kupola vrti u letu).
    static glm::vec3 turretCenter() { return glm::vec3(0.0f, 2.46f, -0.34f); }

    // Kutije za pogodak u LOKALNIM koordinatama modela (izmerene iz modela).
    // telo+gusenice, kupola, cev. Kupola i cev se testiraju u svom prostoru (turretMatrix/gunMatrix).
    bool segmentHit(const glm::vec3& a, const glm::vec3& b, float& tOut) const
    {
        float best = 2.0f;
        auto test = [&](const glm::mat4& M, const glm::vec3& bmin, const glm::vec3& bmax)
            {
                glm::mat4 inv = glm::inverse(M);                       // svet -> prostor tog dela
                glm::vec3 la = glm::vec3(inv * glm::vec4(a, 1.0f));
                glm::vec3 lb = glm::vec3(inv * glm::vec4(b, 1.0f));
                float t;
                if (ballistics::segmentHitsBox(la, lb, bmin, bmax, t) && t < best) best = t;
            };
        test(tank.hullMatrix(), glm::vec3(-1.93f, 0.07f, -3.51f), glm::vec3(1.93f, 2.06f, 2.82f));
        if (alive)   // kupola i cev postoje samo dok je meta ziva
        {
            test(tank.turretMatrix(), glm::vec3(-0.95f, 2.05f, -1.92f), glm::vec3(0.95f, 2.87f, 1.23f));
            test(tank.gunMatrix(), glm::vec3(-0.32f, 2.09f, 0.93f), glm::vec3(0.32f, 2.83f, 3.74f));
        }
        if (best > 1.0f) return false;
        tOut = best;
        return true;
    }

    // Unistava metu: kupola dobija pocetni polozaj i brzinu (gore + malo u stranu) i obrtaj.
    void destroy()
    {
        alive = false;
        glm::mat4 M = tank.turretMatrix();
        dPos = glm::vec3(M * glm::vec4(turretCenter(), 1.0f));
        dOrient = glm::mat4(glm::mat3(M));                         // samo rotacija (bez translacije)
        auto rnd = []() { return (float)std::rand() / (float)RAND_MAX * 2.0f - 1.0f; };   // -1..1
        glm::vec3 side = glm::normalize(tank.f * rnd() + glm::cross(tank.n, tank.f) * rnd() + glm::vec3(1e-3f));
        dVel = tank.n * cfg::DEBRIS_UP_SPEED + side * cfg::DEBRIS_SIDE_SPEED;
        dAxis = glm::normalize(glm::vec3(rnd(), rnd(), rnd()) + glm::vec3(0.0f, 1e-3f, 0.0f));
        dSpin = cfg::DEBRIS_SPIN * (0.6f + 0.4f * std::abs(rnd()));
        landed = false;
    }

    // Fizika kupole u letu: gravitacija ka centru sfere, obrtanje, sletanje na teren. Svaki frejm.
    void updateDebris(float dt, const glm::vec3& center, float R)
    {
        if (alive || landed) return;
        glm::vec3 up = glm::normalize(dPos - center);
        dVel -= up * cfg::GRAVITY * dt;
        dPos += dVel * dt;
        dOrient = glm::rotate(glm::mat4(1.0f), dSpin * dt, dAxis) * dOrient;
        float h = glm::length(dPos - center) - R;
        if (h < 0.9f)           // kupola je visoka oko 0.8 m: kad dodirne teren, ostaje tu
        {
            dPos = center + glm::normalize(dPos - center) * (R + 0.9f);
            dVel = glm::vec3(0.0f); dSpin = 0.0f; landed = true;
        }
    }

    // Matrica za crtanje kupole i cevi u letu / na zemlji.
    glm::mat4 debrisMatrix() const
    {
        return glm::translate(glm::mat4(1.0f), dPos) * dOrient * glm::translate(glm::mat4(1.0f), -turretCenter());
    }
};

// Pravi 5 meta na fiksnim mestima, na razlicitim udaljenostima od starta (vrh brda).
// distM = udaljenost duz povrsine, bearingDeg = pravac od starta (0 = napred ka +Z, + ka +X),
// headingDeg = kuda meta gleda (0 = od starta, 180 = ka startu), turretDeg = kupola u odnosu na telo.
inline std::vector<Target> makeTargets(const Terrain& terrain)
{
    struct Spec { float distM, bearingDeg, headingDeg, turretDeg; };
    const Spec specs[] = {
        {  40.0f,   0.0f, 200.0f,  20.0f },   // blizu, tacno ispred
        {  75.0f,  35.0f, 120.0f, -30.0f },
        { 115.0f, -40.0f, 300.0f,  10.0f },
        { 165.0f,  10.0f, 180.0f,   0.0f },
        { 225.0f, -15.0f,  60.0f,  45.0f },   // daleko
    };
    std::vector<Target> list;
    for (const Spec& s : specs)
    {
        float phi = s.distM / terrain.R;                       // ugao od vrha (luk = R * phi)
        float b = glm::radians(s.bearingDeg), hd = glm::radians(s.headingDeg);
        glm::vec3 dirB(std::sin(b), 0.0f, std::cos(b));        // horizontalni pravac ka meti
        glm::vec3 up = dirB * std::sin(phi) + glm::vec3(0, 1, 0) * std::cos(phi);   // normala na sferi u tacki mete
        glm::vec3 tangent = dirB * std::cos(phi) - glm::vec3(0, 1, 0) * std::sin(phi);  // pravac "napred" od starta
        glm::vec3 fwd = tangent * std::cos(hd) + glm::cross(up, tangent) * std::sin(hd);  // zarotirano za heading
        Target t;
        t.tank.place(terrain.center, terrain.R, up, fwd);
        t.tank.turretYaw = s.turretDeg;
        list.push_back(t);
    }
    return list;
}

#endif