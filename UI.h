// UI.h - crtanje 2D slika preko 3D scene (nisan, oznaka cevi, ime, zatamnjenje u snajper rezimu).
// Svaka slika je teksturisan kvadrat; pozicija i velicina su u pikselima.
#ifndef UI_H
#define UI_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <iostream>
#include <vector>
#include "shader.hpp"
// stb_image.h se ne ukljucuje ovde: model.hpp ga vec ukljucuje (sa implementacijom).
// Zato UI.h mora da se ukljuci POSLE model.hpp.

// Projektuje tacku iz sveta na ekran (pikseli, 0,0 = donji levi ugao).
// Vraca false ako je tacka iza kamere. Poziva se za oznaku gde cev gleda.
// Ako je ndcZ zadat, vraca i dubinu tacke (NDC z, -1..1) da bi se sjaj mogao testirati protiv dubine scene.
inline bool worldToScreen(const glm::vec3& p, const glm::mat4& view, const glm::mat4& proj,
    int w, int h, float& sx, float& sy, float* ndcZ = nullptr)
{
    glm::vec4 clip = proj * view * glm::vec4(p, 1.0f);
    if (clip.w <= 0.0f) return false;
    glm::vec3 ndc = glm::vec3(clip) / clip.w;
    sx = (ndc.x * 0.5f + 0.5f) * w;
    sy = (ndc.y * 0.5f + 0.5f) * h;
    if (ndcZ) *ndcZ = ndc.z;
    return true;
}

class UIRenderer
{
public:
    UIRenderer() : shader("ui.vert", "ui.frag")
    {
        // kvadrat 1x1 centriran u (0,0); dva trougla, jednom na GPU
        float q[] = {
            -0.5f, -0.5f, 0.0f, 0.0f,
             0.5f, -0.5f, 1.0f, 0.0f,
             0.5f,  0.5f, 1.0f, 1.0f,
            -0.5f, -0.5f, 0.0f, 0.0f,
             0.5f,  0.5f, 1.0f, 1.0f,
            -0.5f,  0.5f, 0.0f, 1.0f };
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(q), q, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glBindVertexArray(0);
    }

    // Ucitava PNG u teksturu (sa providnoscu). Poziva se jednom pre petlje.
    unsigned int loadTexture(const char* path)
    {
        int w, h, ch;
        stbi_set_flip_vertically_on_load(true);   // PNG ide odozgo, OpenGL ocekuje odozdo
        unsigned char* data = stbi_load(path, &w, &h, &ch, 4);
        stbi_set_flip_vertically_on_load(false);  // model.hpp ne zeli flip
        if (!data) { std::cout << "UI tekstura nije ucitana: " << path << std::endl; return 0; }
        unsigned int id = upload(data, w, h);
        stbi_image_free(data);
        return id;
    }

    // Jedan beli piksel: sluzi za pune pravougaonike (traka punjenja); boja se zadaje pri crtanju.
    unsigned int makeWhiteTexture()
    {
        unsigned char px[4] = { 255, 255, 255, 255 };
        return upload(px, 1, 1);
    }

    // Prsten (bela boja, providan centar) - oznaka gde cev stvarno gleda.
    unsigned int makeRingTexture()
    {
        const int N = 64;
        std::vector<unsigned char> px(N * N * 4);
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
            {
                float r = std::sqrt((x - N / 2 + 0.5f) * (x - N / 2 + 0.5f) + (y - N / 2 + 0.5f) * (y - N / 2 + 0.5f)) / (N / 2);
                float a = glm::clamp(1.0f - std::abs(r - 0.85f) / 0.08f, 0.0f, 1.0f);  // tanak prsten oko r = 0.85
                unsigned char* p = &px[(y * N + x) * 4];
                p[0] = p[1] = p[2] = 255; p[3] = (unsigned char)(a * 255);
            }
        return upload(px.data(), N, N);
    }

    // Meki sjaj (bela boja, providnost opada ka ivici) - bljesak na vrhu cevi; boja se zadaje pri crtanju.
    unsigned int makeGlowTexture()
    {
        const int N = 64;
        std::vector<unsigned char> px(N * N * 4);
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
            {
                float r = std::sqrt((x - N / 2 + 0.5f) * (x - N / 2 + 0.5f) + (y - N / 2 + 0.5f) * (y - N / 2 + 0.5f)) / (N / 2);
                float a = glm::clamp(1.0f - r, 0.0f, 1.0f);
                a = a * a;                                   // jezgro jace, ivica meka
                unsigned char* p = &px[(y * N + x) * 4];
                p[0] = p[1] = p[2] = 255; p[3] = (unsigned char)(a * 255);
            }
        return upload(px.data(), N, N);
    }

    // Zatamnjenje ivica (snajper): providno u sredini, crno ka ivicama.
    unsigned int makeVignetteTexture()
    {
        const int N = 128;
        std::vector<unsigned char> px(N * N * 4);
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
            {
                float r = std::sqrt((x - N / 2 + 0.5f) * (x - N / 2 + 0.5f) + (y - N / 2 + 0.5f) * (y - N / 2 + 0.5f)) / (N / 2);
                float a = glm::clamp((r - 0.80f) / 0.45f, 0.0f, 1.0f);   // 0 do r=0.80, 1 posle r=1.25 (samo uglovi)
                unsigned char* p = &px[(y * N + x) * 4];
                p[0] = p[1] = p[2] = 0; p[3] = (unsigned char)(a * 255);
            }
        return upload(px.data(), N, N);
    }

    // Priprema stanje za crtanje UI-ja: iskljuci dubinu i culling, ukljuci providnost.
    // Poziva se jednom po frejmu, posle crtanja scene.
    void begin(int w, int h)
    {
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        shader.use();
        shader.setMat4("uP", glm::ortho(0.0f, (float)w, 0.0f, (float)h));
        shader.setInt("uTex", 0);
        glBindVertexArray(VAO);
    }

    // Ukljucuje test dubine za sjaj u 3D svetu (teren i tenkovi ga zaklanjaju; sam sjaj ne upisuje dubinu).
    // Iskljuceno = crta se preko svega (nisan, traka, bljesak na vrhu cevi).
    void useDepth(bool on)
    {
        if (on) { glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); }
        else glDisable(GL_DEPTH_TEST);
    }

    // Crta sliku sa centrom u (cx, cy), velicine (w, h) piksela, mnozi se bojom color.
    // ndcZ je dubina slike (bitna samo kad je useDepth(true)).
    void draw(unsigned int tex, float cx, float cy, float w, float h, const glm::vec4& color, float ndcZ = 0.0f)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        shader.setVec2("uPos", cx, cy);
        shader.setVec2("uSize", w, h);
        shader.setVec4("uColor", color);
        shader.setFloat("uZ", ndcZ);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    // Ukljucuje/iskljucuje sabirajuce mesanje (svetleci efekti: bljesak).
    void additive(bool on)
    {
        if (on) glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        else glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    // Vraca stanje za 3D crtanje (dubina, culling; providnost nam ne smeta).
    void end(bool cullOn)
    {
        glBindVertexArray(0);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        if (cullOn) glEnable(GL_CULL_FACE);
    }

    void destroy()
    {
        glDeleteBuffers(1, &VBO);
        glDeleteVertexArrays(1, &VAO);
        glDeleteProgram(shader.ID);
    }

private:
    Shader shader;
    unsigned int VAO = 0, VBO = 0;

    static unsigned int upload(const unsigned char* data, int w, int h)
    {
        unsigned int id;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        return id;
    }
};

#endif