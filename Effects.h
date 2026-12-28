// Effects.h - kratkotrajni svetleci efekti (udar metka, kasnije eksplozija mete).
// Svaki efekat je sjaj (sprite) na 3D poziciji koji raste i bledi; crta se u UI sloju
// sabirajucim mesanjem. Pozicija se projektuje na ekran, velicina zavisi od daljine.
#ifndef EFFECTS_H
#define EFFECTS_H

#include <glm/glm.hpp>
#include <cmath>
#include <vector>
#include <algorithm>
#include "UI.h"

struct Glow
{
    glm::vec3 pos;
    glm::vec3 color;
    float size;      // konacna velicina u metrima
    float life, maxLife;
    glm::vec3 vel = glm::vec3(0.0f);   // brzina (m/s); 0 za bljeskove, > 0 za prasinu
    float alpha = 1.0f;                // najveca providnost
    bool additive = true;              // true = svetleci bljesak, false = obican providni sjaj (prasina)
};

// Koliko piksela zauzima objekat velicine sizeM metara na daljini dist (perspektivna projekcija).
inline float metersToPixels(float sizeM, float dist, float fovDeg, int screenH)
{
    return sizeM * (screenH * 0.5f) / (std::tan(glm::radians(fovDeg) * 0.5f) * dist);
}

class Effects
{
public:
    std::vector<Glow> list;

    // Dodaje efekat. Poziva se pri udaru metka i eksploziji.
    void add(const glm::vec3& pos, const glm::vec3& color, float sizeM, float duration)
    {
        Glow g;
        g.pos = pos; g.color = color; g.size = sizeM; g.life = duration; g.maxLife = duration;
        list.push_back(g);
    }

    // Dodaje oblak prasine: tamniji (ne svetleci) sjaj koji se polako die i bledi.
    void addDust(const glm::vec3& pos, const glm::vec3& vel, float sizeM, float duration, float alpha)
    {
        Glow g;
        g.pos = pos; g.color = glm::vec3(0.55f, 0.46f, 0.33f); g.size = sizeM;
        g.life = duration; g.maxLife = duration;
        g.vel = vel; g.alpha = alpha; g.additive = false;
        list.push_back(g);
    }

    // Smanjuje zivot i brise istekle efekte. Poziva se jednom po frejmu.
    void update(float dt)
    {
        for (auto& g : list) { g.life -= dt; g.pos += g.vel * dt; }
        list.erase(std::remove_if(list.begin(), list.end(), [](const Glow& g) { return g.life <= 0.0f; }), list.end());
    }

    // Crta sve efekte (poziva se unutar ui.begin ... ui.end). Raste od 40% do 100% velicine i bledi.
    void draw(UIRenderer& ui, unsigned int glowTex, const glm::mat4& view, const glm::mat4& proj,
        const glm::vec3& eye, float fovDeg, int w, int h) const
    {
        ui.useDepth(true);                       // teren i tenkovi zaklanjaju efekat
        for (const auto& g : list)
        {
            ui.additive(g.additive);
            float sx, sy, z;
            if (!worldToScreen(g.pos, view, proj, w, h, sx, sy, &z)) continue;
            float fade = g.life / g.maxLife;
            float size = g.size * (0.4f + 0.6f * (1.0f - fade));
            float px = metersToPixels(size, glm::length(g.pos - eye), fovDeg, h);
            ui.draw(glowTex, sx, sy, px * 2.0f, px * 2.0f, glm::vec4(g.color, fade * g.alpha), z - 0.00001f);
        }
        ui.useDepth(false);
        ui.additive(false);
    }
};

#endif