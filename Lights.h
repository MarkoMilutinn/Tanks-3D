// Lights.h - sunce (usmereno svetlo) + dva kratkotrajna tackasta svetla:
// blic pri pucanju i svetlo eksplozije. U shaderu su to uSunDir, uLight, uLight2 (kao na vezbama).
#ifndef LIGHTS_H
#define LIGHTS_H

#include <glm/glm.hpp>
#include <string>
#include "shader.hpp"

struct Sun
{
    glm::vec3 dir = glm::normalize(glm::vec3(-0.4f, -1.0f, -0.3f)); // pravac KUDA svetlost putuje
    glm::vec3 color = glm::vec3(1.0f, 0.95f, 0.85f);
    glm::vec3 ambient = glm::vec3(0.22f, 0.25f, 0.30f);

    // Salje sunce i ambijentalno svetlo u shader. Poziva se jednom po frejmu.
    void upload(Shader& sh) const
    {
        sh.setVec3("uSunDir", dir);
        sh.setVec3("uSunColor", color);
        sh.setVec3("kA", ambient);
    }
};

// Kratkotrajno tackasto svetlo koje bledi do nule.
struct FlashLight
{
    bool active = false;
    glm::vec3 pos = glm::vec3(0.0f);
    glm::vec3 color = glm::vec3(1.0f);
    float radius = 10.0f;
    float life = 0.0f, maxLife = 1.0f;

    // Pali svetlo na poziciji pos. Poziva se pri pucnju / eksploziji.
    void start(const glm::vec3& p, const glm::vec3& c, float r, float duration)
    {
        active = true; pos = p; color = c; radius = r; life = duration; maxLife = duration;
    }

    // Smanjuje zivot; kad istekne, svetlo se gasi. Poziva se jednom po frejmu.
    void update(float dt)
    {
        if (!active) return;
        life -= dt;
        if (life <= 0.0f) active = false;
    }

    // Salje svetlo u shader pod imenom name ("uLight" ili "uLight2").
    // Ugaseno svetlo se salje sa bojom 0, pa ne doprinosi osvetljenju.
    void upload(Shader& sh, const std::string& name) const
    {
        glm::vec3 c = active ? color * (life / maxLife) : glm::vec3(0.0f);
        sh.setVec3(name + ".pos", pos);
        sh.setVec3(name + ".kD", c);
        sh.setVec3(name + ".kS", c);
        sh.setFloat(name + ".radius", radius);
    }
};

#endif