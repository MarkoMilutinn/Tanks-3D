// Camera.h - orbit kamera: kruzi oko mete (tenka) mišem, scroll menja udaljenost.
// Dva rezima: trece lice (orbita) i snajper (oko u tenku, zum preko FOV-a).
// yaw = horizontalni ugao oka oko mete, pitch = ugao POGLEDA (pozitivno = gleda nagore).
#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include "Config.h"

class OrbitCamera
{
public:
    float yaw = 270.0f;                    // 270 = kamera iza tenka (tenk gleda ka +Z)
    float pitch = cfg::CAM_LOOK_DEFAULT;
    float dist = cfg::CAM_DIST_DEFAULT;
    glm::vec3 target = glm::vec3(0.0f);
    glm::vec3 eye = glm::vec3(0.0f);
    bool sniper = false;                   // true = pogled iz tenka sa zumom (bez crtanja tenka)
    float fov = cfg::FOV_DEG;

    // Poziva se iz cursor callback-a: dx, dy su pomeraji misa u pikselima.
    // Mis nagore = pogled nagore (u oba rezima). U snajperu je osetljivost srazmerna FOV-u.
    void rotate(float dx, float dy)
    {
        float k = cfg::MOUSE_SENS * (sniper ? fov / cfg::FOV_DEG : 1.0f);
        yaw += dx * k;
        pitch += dy * k;
        pitch = std::clamp(pitch, cfg::CAM_LOOK_MIN, cfg::CAM_LOOK_MAX);
    }

    // Pravac pogleda (jedinicni vektor) iz uglova yaw i pitch.
    glm::vec3 lookDir() const
    {
        float cy = std::cos(glm::radians(yaw)), sy = std::sin(glm::radians(yaw));
        float cp = std::cos(glm::radians(pitch)), sp = std::sin(glm::radians(pitch));
        return glm::vec3(-cp * cy, sp, -cp * sy);
    }

    // Pravac pogleda kamere. Vazi posle viewMatrix().
    glm::vec3 forward() const { return glm::normalize(target - eye); }

    // Poziva se iz scroll callback-a: yoffset > 0 (tockic napred) = priblizi.
    // Trece lice: menja udaljenost; kad je na minimumu, sledeci klik ulazi u snajper.
    // Snajper: menja FOV; kad se FOV vrati preko maksimuma, izlazi u trece lice.
    void zoom(float yoffset)
    {
        if (!sniper)
        {
            if (yoffset > 0.0f && dist <= cfg::CAM_DIST_MIN + 0.01f) enterSniper();
            else dist = std::clamp(dist - yoffset, cfg::CAM_DIST_MIN, cfg::CAM_DIST_MAX);
        }
        else
        {
            fov -= yoffset * cfg::SNIPER_FOV_STEP;
            if (fov > cfg::FOV_SNIPER_MAX) leaveSniper();
            else fov = std::max(fov, cfg::FOV_SNIPER_MIN);
        }
    }

    void enterSniper() { sniper = true; fov = cfg::FOV_SNIPER_MAX; }
    void leaveSniper() { sniper = false; fov = cfg::FOV_DEG; dist = cfg::CAM_DIST_MIN; }
    void toggleSniper() { if (sniper) leaveSniper(); else enterSniper(); }

    // Vraca view matricu. Poziva se jednom po frejmu, posle azuriranja tenka.
    // Trece lice: oko = meta - dist * pravac. Ako bi oko palo ispod terena (kad se gleda nagore),
    // podigne se na teren + CAM_MIN_HEIGHT, ALI pravac pogleda ostaje isti (tenk tada
    // "klizi" nize na ekranu), pa kamera moze da gleda gore koliko god treba.
    // Snajper: oko je u tenku (sniperEye).
    glm::mat4 viewMatrix(const glm::vec3& newTarget, const glm::vec3& sphereCenter, float sphereR,
        const glm::vec3& sniperEye)
    {
        glm::vec3 look = lookDir();
        if (sniper)
            eye = sniperEye;
        else
        {
            eye = newTarget - dist * look;
            glm::vec3 fromC = eye - sphereCenter;
            float len = glm::length(fromC);
            if (len < sphereR + cfg::CAM_MIN_HEIGHT) eye = sphereCenter + fromC / len * (sphereR + cfg::CAM_MIN_HEIGHT);
        }
        target = eye + look;
        return glm::lookAt(eye, target, glm::vec3(0.0f, 1.0f, 0.0f));
    }
};

#endif