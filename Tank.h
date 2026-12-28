// Tank.h - stanje tenka na sferi + hijerarhija matrica (telo -> kupola -> cev).
//
// Polozaj na sferi cuvaju dva jedinicna vektora:
//   n = od centra sfere ka tenku (to je "gore" za tenk)
//   f = pravac voznje (tangenta na sferu, f je normalan na n)
// Pozicija tenka je p = center + R * n.
#ifndef TANK_H
#define TANK_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include "Config.h"
#include "MathUtil.h"

struct Tank
{
    glm::vec3 center = glm::vec3(0.0f, -cfg::SPHERE_R, 0.0f);
    float R = cfg::SPHERE_R;
    glm::vec3 n = glm::vec3(0, 1, 0);    // gore
    glm::vec3 f = glm::vec3(0, 0, 1);    // napred
    float speed = 0.0f;                  // m/s (negativno = unazad)

    float turretYaw = 0.0f;              // stepeni, kupola u odnosu na telo
    float gunPitch = 0.0f;               // stepeni, cev u odnosu na kupolu (+ = gore)

    // Postavlja tenk na sferu (koristi se za igraca i za mete).
    void place(const glm::vec3& c, float radius, const glm::vec3& up, const glm::vec3& forward)
    {
        center = c; R = radius;
        n = glm::normalize(up);
        f = glm::normalize(forward - n * glm::dot(forward, n));
        speed = 0.0f;
    }

    glm::vec3 position() const { return center + R * n; }

    // Nagib duz pravca voznje: > 0 znaci uspon (f gleda nagore).
    float slope() const { return f.y; }

    // Jedan korak simulacije. move: -1 nazad, 0, +1 napred. turn: -1 desno, 0, +1 levo.
    // Poziva se jednom po frejmu iz main-a.
    void update(float dt, float move, float turn)
    {
        // 1) skretanje: f se rotira oko n za ugao delta
        if (turn != 0.0f)
        {
            float delta = glm::radians(turn * cfg::HULL_TURN_DEG * dt);
            f = f * std::cos(delta) + glm::cross(n, f) * std::sin(delta);
        }

        // 2) brzina: ciljna brzina zavisi od gasa i nagiba, pa se priblizava ubrzanjem
        float target = 0.0f;
        if (move != 0.0f)
        {
            float base = (move > 0.0f) ? cfg::V_FORWARD : cfg::V_BACK;
            target = move * base - cfg::SLOPE_K * slope() * move * move;  // uzbrdo sporije, nizbrdo brze
        }
        float rate = (move != 0.0f) ? cfg::ACCEL : cfg::BRAKE;
        speed = approach(speed, target, rate * dt);

        // 3) vozenje po sferi: n i f se rotiraju u ravni (n, f) za ugao phi = put / R
        glm::vec3 oldN = n, oldF = f;
        float phi = speed * dt / R;
        n = n * std::cos(phi) + f * std::sin(phi);
        f = f * std::cos(phi) - oldN * std::sin(phi);

        // 4) zid: ako je tenk predaleko od vrha brda, vrati ga i zaustavi
        if (glm::degrees(std::acos(glm::clamp(n.y, -1.0f, 1.0f))) > cfg::WALL_ANGLE_DEG)
        {
            n = oldN; f = oldF; speed = 0.0f;
        }

        // 5) re-ortogonalizacija: ispravlja nakupljenu gresku racunanja
        n = glm::normalize(n);
        f = glm::normalize(f - n * glm::dot(f, n));
    }

    // Odgurne tenk od druge tacke (npr. mete) ako su blize od minDist. Poziva se posle update().
    void pushAway(const glm::vec3& otherPos, float minDist)
    {
        glm::vec3 d = position() - otherPos;
        float dist = glm::length(d);
        if (dist >= minDist || dist < 1e-4f) return;
        n = glm::normalize(n + (d / dist) * (minDist - dist) / R);   // pomeri po sferi za potreban razmak
        f = glm::normalize(f - n * glm::dot(f, n));
        speed = 0.0f;
    }

    // Telo: kolone matrice su ose modela (x = cross(n, f), y = n, z = f), plus pozicija.
    glm::mat4 hullMatrix() const
    {
        glm::vec3 x = glm::cross(n, f);
        glm::mat4 m(1.0f);
        m[0] = glm::vec4(x, 0.0f);
        m[1] = glm::vec4(n, 0.0f);
        m[2] = glm::vec4(f, 0.0f);
        m[3] = glm::vec4(position(), 1.0f);
        return m;
    }

    // Kupola: matrica tela, pa rotacija oko Y kroz pivot kupole.
    // Redosled T(p) * R * T(-p): pivot u koordinatni pocetak, rotiraj, vrati nazad.
    glm::mat4 turretMatrix() const
    {
        glm::vec3 p(cfg::TURRET_PIVOT_X, cfg::TURRET_PIVOT_Y, cfg::TURRET_PIVOT_Z);
        glm::mat4 m = hullMatrix() * glm::translate(glm::mat4(1.0f), p);
        m = glm::rotate(m, glm::radians(turretYaw), glm::vec3(0, 1, 0));
        return glm::translate(m, -p);
    }

    // Cev: matrica kupole, pa rotacija oko X kroz osovinu cevi.
    // Rotacija za -pitch oko X podize pravac +Z ka +Y (pozitivan pitch = cev gore).
    glm::mat4 gunMatrix() const
    {
        glm::vec3 p(cfg::GUN_PIVOT_X, cfg::GUN_PIVOT_Y, cfg::GUN_PIVOT_Z);
        glm::mat4 m = turretMatrix() * glm::translate(glm::mat4(1.0f), p);
        m = glm::rotate(m, glm::radians(-gunPitch), glm::vec3(1, 0, 0));
        return glm::translate(m, -p);
    }

    // Vrh cevi u svetskim koordinatama (odavde ce polaziti metak).
    glm::vec3 muzzlePos() const
    {
        return glm::vec3(gunMatrix() * glm::vec4(cfg::MUZZLE_X, cfg::MUZZLE_Y, cfg::MUZZLE_Z, 1.0f));
    }

    // Pravac u kome cev gleda (w = 0 jer je to pravac, ne tacka).
    glm::vec3 muzzleDir() const
    {
        return glm::normalize(glm::vec3(gunMatrix() * glm::vec4(0, 0, 1, 0)));
    }

    // Osovina cevi u svetskim koordinatama (iz nje racunamo pravac ka tacki nisanjenja).
    glm::vec3 gunPivotWorld() const
    {
        return glm::vec3(turretMatrix() * glm::vec4(cfg::GUN_PIVOT_X, cfg::GUN_PIVOT_Y, cfg::GUN_PIVOT_Z, 1.0f));
    }

    // Polozaj oka u snajper rezimu: malo iznad osovine cevi.
    glm::vec3 sniperEye() const { return gunPivotWorld() + n * cfg::SNIPER_EYE_UP; }

    // Okrece kupolu i cev ka svetskom pravcu worldDir (jedinicni), ogranicenom brzinom.
    // Poziva se jednom po frejmu: worldDir je pravac od osovine cevi ka tacki gde gleda kamera.
    void aimAt(const glm::vec3& worldDir, float dt)
    {
        // pravac u koordinatama tela: inverzna matrica tela, w = 0 (pravac, ne tacka)
        glm::vec3 d = glm::normalize(glm::vec3(glm::inverse(hullMatrix()) * glm::vec4(worldDir, 0.0f)));
        float yawTarget = glm::degrees(std::atan2(d.x, d.z));
        float pitchTarget = glm::degrees(std::asin(glm::clamp(d.y, -1.0f, 1.0f)));
        pitchTarget = std::clamp(pitchTarget, cfg::BARREL_MIN_DEG, cfg::BARREL_MAX_DEG);

        float maxYaw = cfg::TURRET_SPEED_DEG * dt;
        float maxPitch = cfg::BARREL_SPEED_DEG * dt;
        turretYaw = wrapAngle(turretYaw + std::clamp(wrapAngle(yawTarget - turretYaw), -maxYaw, maxYaw));
        gunPitch += std::clamp(pitchTarget - gunPitch, -maxPitch, maxPitch);
    }

    void rotateTurret(float dir, float dt) { turretYaw += dir * cfg::TURRET_SPEED_DEG * dt; }
    void elevateGun(float dir, float dt)
    {
        gunPitch += dir * cfg::BARREL_SPEED_DEG * dt;
        gunPitch = std::clamp(gunPitch, cfg::BARREL_MIN_DEG, cfg::BARREL_MAX_DEG);
    }
};

#endif