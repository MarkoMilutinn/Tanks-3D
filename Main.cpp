// Komande 
//   mis            - kamera kruzi oko tenka
//   scroll         - zoom (udaljenost kamere)
//   (kupola i cev same prate gde kamera gleda - WoT stil)
//   scroll do kraja ili Shift - snajper rezim (scroll menja zum)
//   W / S          - napred / nazad (ubrzanje, nagib utice na brzinu)
//   A / D          - skretanje levo / desno
//   levi taster misa / Space - pucanj (punjenje traka dole)
//   R              - restart (mete se vracaju, tenk na start)
//   C              - ukljuci/iskljuci face culling
//   V              - ukljuci/iskljuci testiranje dubine
//   ESC            - izlaz

#include <iostream>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Config.h"
#include "shader.hpp"
#include "mesh.hpp"
#include "model.hpp"
#include "Camera.h"
#include "Lights.h"
#include "Terrain.h"
#include "Tank.h"
#include "UI.h"
#include "Bullet.h"
#include "Effects.h"
#include "Targets.h"
#include "Wall.h"

// ---------------------------------------------------------------- globalno stanje za callback-ove
OrbitCamera camera;
float lastX = 0, lastY = 0;
bool firstMouse = true;
int fbWidth = cfg::WIN_W, fbHeight = cfg::WIN_H;   // stvarna velicina framebuffer-a (za aspect ratio)

// Poziva GLFW kad se mis pomeri. Prvi poziv samo pamti poziciju (da kamera ne "skoci").
void cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse) { firstMouse = false; lastX = (float)xpos; lastY = (float)ypos; }
    float dx = (float)xpos - lastX;
    float dy = lastY - (float)ypos;     // y u pikselima ide nadole, u svetu nagore
    lastX = (float)xpos; lastY = (float)ypos;
    camera.rotate(dx, dy);
}

// Poziva GLFW kad se tockic okrene.
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.zoom((float)yoffset);
}

// Poziva GLFW kad se prozor preoblikuje (ili predje u full screen): azurira viewport i aspect.
void framebufferSizeCallback(GLFWwindow* window, int w, int h)
{
    if (w == 0 || h == 0) return;       // minimizovan prozor
    fbWidth = w; fbHeight = h;
    glViewport(0, 0, w, h);
}

int main(void)
{
    if (!glfwInit())
    {
        std::cout << "GLFW nije ucitan!\n";
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    // Full screen: prozor preko celog primarnog monitora u njegovoj rezoluciji (Escape gasi program)
    GLFWmonitor* monitor = cfg::FULLSCREEN ? glfwGetPrimaryMonitor() : NULL;
    int winW = (int)cfg::WIN_W, winH = (int)cfg::WIN_H;
    if (monitor)
    {
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        winW = mode->width; winH = mode->height;
    }
    GLFWwindow* window = glfwCreateWindow(winW, winH, cfg::WIN_TITLE, monitor, NULL);
    if (window == NULL)
    {
        std::cout << "Prozor nije napravljen!\n";
        glfwTerminate();
        return 2;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(0);   // vsync iskljucen, FPS ogranicava nas limiter

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cout << "GLEW nije ucitan!\n";
        return 3;
    }

    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);

    // ------------------------------------------------------------ ucitavanje (jednom, pre petlje)
    Shader sceneShader("scene.vert", "scene.frag");
    Model tankModel(cfg::TANK_PATH);
    if (!tankModel.loaded)
    {
        std::cout << "Model tenka nije ucitan, proveri putanju: " << cfg::TANK_PATH << std::endl;
        glfwTerminate();
        return 4;
    }
    std::cout << "RELOAD_TIME = " << cfg::RELOAD_TIME << " s" << std::endl;   // provera da je nova Config.h stvarno u build-u
    std::cout << "Ucitan model tenka:" << std::endl;
    tankModel.PrintParts();
    Terrain terrain(cfg::SPHERE_R);
    UIRenderer ui;
    unsigned int texCrosshair = ui.loadTexture("res/ui/cursor.png");
    unsigned int texName = ui.loadTexture("res/ui/ime.png");
    unsigned int texRing = ui.makeRingTexture();
    unsigned int texVignette = ui.makeVignetteTexture();
    unsigned int texGlow = ui.makeGlowTexture();
    unsigned int texWhite = ui.makeWhiteTexture();
    Mesh shell = makeShellMesh();
    Mesh wall = makeWallMesh(terrain.center, terrain.R);
    unsigned int texWin = ui.loadTexture("res/ui/win.png");   // poruka "sve mete unistene"

    Tank tank;
    tank.place(terrain.center, terrain.R, glm::vec3(0, 1, 0), glm::vec3(0, 0, 1));
    std::vector<Target> targets = makeTargets(terrain);   // 5 meta na fiksnim mestima
    Sun sun;
    FlashLight muzzleFlash, explosionLight;
    std::vector<Bullet> bullets;
    Effects effects;
    float reloadLeft = 0.0f;                   // sekundi do sledeceg pucnja (0 = spreman)

    glClearColor(0.53f, 0.72f, 0.90f, 1.0f);   // nebo
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    bool cullOn = true, depthOn = true, shiftPrev = false, cPrev = false, vPrev = false, rPrev = false;
    float dustAcc = 0.0f;
    double lastTime = glfwGetTime();

    // ------------------------------------------------------------ petlja
    while (!glfwWindowShouldClose(window))
    {
        double frameStart = glfwGetTime();
        float dt = (float)(frameStart - lastTime);
        lastTime = frameStart;
        if (dt > 0.05f) dt = 0.05f;      // da veliki skok (npr. pauza) ne pokvari simulaciju

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GL_TRUE);

        // --- unos
        float move = 0, turn = 0;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) move += 1;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) move -= 1;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) turn += 1;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) turn -= 1;
        tank.update(dt, move, turn);
        for (const auto& t : targets)                                    // igrac ne prolazi kroz mete (ni olupine)
            tank.pushAway(t.tank.position(), cfg::TANK_COLLISION_DIST);
        for (const auto& t : targets)                                    // kupola koja je sletela je prepreka
            if (!t.alive && t.landed) tank.pushAway(t.dPos, cfg::DEBRIS_COLLISION_DIST);
        for (auto& t : targets) t.updateDebris(dt, terrain.center, terrain.R);   // kupole u letu

        // Tasteri koji treba da deluju jednom po pritisku (ivica: sada pritisnut, malopre ne)
        bool cNow = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;
        if (cNow && !cPrev) { cullOn = !cullOn; if (cullOn) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE); }
        cPrev = cNow;

        // V = ukljuci/iskljuci testiranje dubine (zahtev specifikacije)
        bool vNow = glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS;
        if (vNow && !vPrev) { depthOn = !depthOn; if (depthOn) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST); }
        vPrev = vNow;

        // R = restart: sve se vraca na pocetno stanje (jednom po pritisku)
        bool rNow = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        if (rNow && !rPrev)
        {
            tank = Tank();
            tank.place(terrain.center, terrain.R, glm::vec3(0, 1, 0), glm::vec3(0, 0, 1));
            targets = makeTargets(terrain);
            bullets.clear();
            effects.list.clear();
            muzzleFlash.active = false;
            explosionLight.active = false;
            reloadLeft = 0.0f;
            camera = OrbitCamera();
        }
        rPrev = rNow;

        bool shiftNow = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
        if (shiftNow && !shiftPrev) camera.toggleSniper();
        shiftPrev = shiftNow;

        muzzleFlash.update(dt);
        explosionLight.update(dt);
        effects.update(dt);

        // prasina iza gusenica dok se tenk krece (zadnji kraj gusenica: z = -3.25 napred, +2.67 nazad)
        dustAcc += dt;
        if (dustAcc >= cfg::DUST_INTERVAL)
        {
            dustAcc = 0.0f;
            if (std::abs(tank.speed) > cfg::DUST_MIN_SPEED)
            {
                auto rnd = []() { return (float)std::rand() / (float)RAND_MAX * 2.0f - 1.0f; };   // -1..1
                float zBack = tank.speed > 0.0f ? -3.25f : 2.67f;
                float k = std::min(1.0f, std::abs(tank.speed) / cfg::V_FORWARD);
                glm::mat4 H = tank.hullMatrix();
                glm::vec3 right = glm::cross(tank.n, tank.f);
                for (int side = -1; side <= 1; side += 2)
                {
                    glm::vec3 p = glm::vec3(H * glm::vec4(side * 1.52f, 0.3f, zBack, 1.0f));
                    glm::vec3 v = tank.n * cfg::DUST_RISE + right * (rnd() * 0.6f) + tank.f * (rnd() * 0.4f);
                    effects.addDust(p, v, cfg::DUST_SIZE_M * (0.75f + 0.25f * std::abs(rnd())), cfg::DUST_TIME, 0.55f * k);
                }
            }
        }
        reloadLeft = std::max(0.0f, reloadLeft - dt);

        // --- matrice kamere
        glm::mat4 view = camera.viewMatrix(tank.position() + tank.n * cfg::CAM_TARGET_HEIGHT, terrain.center, terrain.R, tank.sniperEye());

        // --- nisanjenje (WoT): tacka gde zrak kroz centar ekrana pogadja teren (ili daleka tacka).
        // Kupola i cev se okrecu ka toj tacki, ogranicenom brzinom.
        glm::vec3 camDir = camera.forward();
        float tHit;
        glm::vec3 aimPoint = terrain.rayHit(camera.eye, camDir, tHit) ? camera.eye + camDir * tHit
            : camera.eye + camDir * cfg::AIM_FAR;
        tank.aimAt(glm::normalize(aimPoint - tank.gunPivotWorld()), dt);

        // --- pucanje: levi taster misa ili Space, samo kad je punjenje gotovo (RELOAD_TIME)
        bool fire = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS
            || glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        if (fire && reloadLeft <= 0.0f)
        {
            // metak polazi sa VRHA cevi, u pravcu cevi (ne kamere)
            bullets.push_back(Bullet(tank.muzzlePos(), tank.muzzleDir() * cfg::BULLET_SPEED));
            muzzleFlash.start(tank.muzzlePos() + tank.muzzleDir() * 1.0f, glm::vec3(3.0f, 2.0f, 0.8f), 10.0f, cfg::FLASH_TIME);
            reloadLeft = cfg::RELOAD_TIME;
        }

        // --- metkovi: kretanje, udar u teren ili metu (efekat = svetlo + sjaj), brisanje mrtvih
        // Funkcija koja proverava da li duz a->b pogadja neku metu; vraca najblizi pogodak.
        auto targetTest = [&](const glm::vec3& a, const glm::vec3& b, float& t, int& id)
            {
                bool any = false;
                for (int i = 0; i < (int)targets.size(); i++)
                {
                    float tt;
                    if (targets[i].segmentHit(a, b, tt) && (!any || tt < t)) { t = tt; id = i; any = true; }
                }
                return any;
            };
        for (auto& b : bullets)
        {
            glm::vec3 hit;
            Bullet::Result res = b.update(dt, terrain.center, terrain.R, targetTest, hit);
            if (res == Bullet::Result::None) continue;

            glm::vec3 up = glm::normalize(hit - terrain.center);
            if (res == Bullet::Result::Target && targets[b.hitTarget].alive)
            {
                // pogodak ziva mete: velika eksplozija, meta tamni, kupola odleti
                Target& t = targets[b.hitTarget];
                glm::vec3 c = glm::vec3(t.tank.hullMatrix() * glm::vec4(0.0f, 1.6f, 0.0f, 1.0f));
                explosionLight.start(c + t.tank.n * 2.0f, glm::vec3(6.0f, 2.4f, 0.6f), 30.0f, 1.3f);
                effects.add(c + t.tank.n * 2.5f, glm::vec3(1.0f, 0.4f, 0.08f), 26.0f, 1.3f);
                effects.add(c + t.tank.n * 2.5f, glm::vec3(1.0f, 0.9f, 0.6f), 9.0f, 0.7f);
                t.destroy();
            }
            else
            {
                // udar u teren ili u olupinu: manji efekat
                explosionLight.start(hit + up * 1.5f, glm::vec3(5.0f, 2.0f, 0.5f), 25.0f, 0.8f);
                effects.add(hit + up * 1.5f, glm::vec3(1.0f, 0.45f, 0.1f), 14.0f, 0.8f);
                effects.add(hit + up * 1.5f, glm::vec3(1.0f, 0.9f, 0.6f), 5.0f, 0.4f);
            }
        }
        bullets.erase(std::remove_if(bullets.begin(), bullets.end(), [](const Bullet& b) { return !b.alive; }), bullets.end());

        glm::mat4 proj = glm::perspective(glm::radians(camera.fov), (float)fbWidth / (float)fbHeight,
            cfg::NEAR_PLANE, cfg::FAR_PLANE);

        // --- crtanje
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        sceneShader.use();
        sceneShader.setMat4("uV", view);
        sceneShader.setMat4("uP", proj);
        sceneShader.setVec3("uViewPos", camera.eye);
        sun.upload(sceneShader);
        muzzleFlash.upload(sceneShader, "uLight");
        explosionLight.upload(sceneShader, "uLight2");

        // teren (sfera, temena su vec u svetskim koordinatama)
        sceneShader.setFloat("uWreck", 0.0f);
        sceneShader.setMat4("uM", glm::mat4(1.0f));
        terrain.mesh.Draw(sceneShader);

        // mete: ziva = normalna boja; olupina = tamno sivo, bez kupole (kupola leti / lezi odvojeno)
        for (const auto& t : targets)
        {
            sceneShader.setFloat("uWreck", t.alive ? 0.0f : 1.0f);
            sceneShader.setMat4("uM", t.tank.hullMatrix());
            tankModel.DrawPart(sceneShader, "body");
            tankModel.DrawPart(sceneShader, "tracks");
            tankModel.DrawPart(sceneShader, "road_wheels");
            if (t.alive)
            {
                sceneShader.setMat4("uM", t.tank.turretMatrix());
                tankModel.DrawPart(sceneShader, "turret");
                sceneShader.setMat4("uM", t.tank.gunMatrix());
                tankModel.DrawPart(sceneShader, "maingun");
            }
            else
            {
                sceneShader.setMat4("uM", t.debrisMatrix());   // odletela kupola sa cevi
                tankModel.DrawPart(sceneShader, "turret");
                tankModel.DrawPart(sceneShader, "maingun");
            }
        }
        sceneShader.setFloat("uWreck", 0.0f);

        // tenk (u snajper rezimu se ne crta: kamera je unutar njega)
        if (!camera.sniper)
        {
            // telo tenka (telo, gusenice, tockovi) = hullMatrix
            glm::mat4 hullM = tank.hullMatrix();
            sceneShader.setMat4("uM", hullM);
            tankModel.DrawPart(sceneShader, "body");
            tankModel.DrawPart(sceneShader, "tracks");
            tankModel.DrawPart(sceneShader, "road_wheels");
            // kupola
            sceneShader.setMat4("uM", tank.turretMatrix());
            tankModel.DrawPart(sceneShader, "turret");
            // cev
            sceneShader.setMat4("uM", tank.gunMatrix());
            tankModel.DrawPart(sceneShader, "maingun");
        }

        // metkovi: granata okrenuta u pravcu leta (culling iskljucen, mesh je zatvoren i mali)
        glDisable(GL_CULL_FACE);
        for (const auto& b : bullets)
        {
            glm::mat4 M = glm::translate(glm::mat4(1.0f), b.pos) * orientZ(glm::normalize(b.vel))
                * glm::scale(glm::mat4(1.0f), glm::vec3(cfg::SHELL_SCALE));
            sceneShader.setMat4("uM", M);
            shell.Draw(sceneShader);
        }
        if (cullOn) glEnable(GL_CULL_FACE);

        // providni zid na ivici igralista: crta se POSLE svega neprovidnog, ne upisuje dubinu
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        sceneShader.setFloat("uUnlit", 1.0f);
        sceneShader.setMat4("uM", glm::mat4(1.0f));
        wall.Draw(sceneShader);
        sceneShader.setFloat("uUnlit", 0.0f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        if (cullOn) glEnable(GL_CULL_FACE);

        // --- UI sloj (preko scene)
        {
            float sc = fbHeight / 720.0f;               // skaliranje UI-ja sa visinom prozora
            float W = (float)fbWidth, H = (float)fbHeight;
            ui.begin(fbWidth, fbHeight);
            if (camera.sniper)                           // zatamnjene ivice
                ui.draw(texVignette, W / 2, H / 2, W, H, glm::vec4(1.0f));
            // oznaka gde cev STVARNO gleda: tacka na pravcu cevi, na istoj daljini kao tacka nisanjenja
            float mx, my;
            float aimDist = glm::clamp(glm::length(aimPoint - tank.muzzlePos()), 3.0f, cfg::AIM_FAR);
            if (worldToScreen(tank.muzzlePos() + tank.muzzleDir() * aimDist, view, proj, fbWidth, fbHeight, mx, my))
                ui.draw(texRing, mx, my, cfg::UI_MARKER_PX * sc, cfg::UI_MARKER_PX * sc, glm::vec4(1.0f, 0.9f, 0.3f, 0.9f));
            // efekti udara i eksplozija (sjajevi sa testom dubine)
            effects.draw(ui, texGlow, view, proj, camera.eye, camera.fov, fbWidth, fbHeight);
            // vidljivi bljesak tacno na vrhu cevi (sjaj, sabirajuce mesanje), traje koliko i svetlo
            if (muzzleFlash.active)
            {
                float fx, fy;
                glm::vec3 tip = tank.muzzlePos();
                float distToTip = glm::length(tip - camera.eye);
                if (worldToScreen(tip, view, proj, fbWidth, fbHeight, fx, fy))
                {
                    float fade = muzzleFlash.life / muzzleFlash.maxLife;
                    // velicina u pikselima: svetska velicina * (pola visine ekrana) / (tan(fov/2) * daljina)
                    float px = cfg::FLASH_GLOW_M * (H * 0.5f) / (std::tan(glm::radians(camera.fov) * 0.5f) * distToTip);
                    ui.additive(true);
                    ui.draw(texGlow, fx, fy, px * 2.0f, px * 2.0f, glm::vec4(1.0f, 0.55f, 0.15f, fade));
                    ui.draw(texGlow, fx, fy, px * 0.8f, px * 0.8f, glm::vec4(1.0f, 0.95f, 0.7f, fade));
                    ui.additive(false);
                }
            }
            // poruka kad su sve mete unistene
            bool allDead = true;
            for (const auto& t : targets) if (t.alive) allDead = false;
            if (allDead && texWin)
            {
                float ww = cfg::UI_WIN_W * sc;
                ui.draw(texWin, W / 2, H * 0.75f, ww, ww * 0.25f, glm::vec4(1.0f));
            }
            // nisan u centru ekrana (u snajper rezimu veci)
            float cs = cfg::UI_CROSSHAIR_PX * sc * (camera.sniper ? 1.6f : 1.0f);
            ui.draw(texCrosshair, W / 2, H / 2, cs, cs, glm::vec4(1.0f));
            // ime i indeks u gornjem levom uglu
            float nw = cfg::UI_NAME_W * sc, nh = nw * 96.0f / 512.0f;
            ui.draw(texName, 10 * sc + nw / 2, H - 10 * sc - nh / 2, nw, nh, glm::vec4(1.0f, 1.0f, 1.0f, cfg::UI_NAME_ALPHA));
            // brojac meta (gore desno): zeleni kvadrat = ziva meta, siv = unistena
            for (int i = 0; i < (int)targets.size(); i++)
            {
                float s = 18.0f * sc, gap = 6.0f * sc;
                glm::vec4 col = targets[i].alive ? glm::vec4(0.3f, 0.9f, 0.3f, 0.9f) : glm::vec4(0.35f, 0.35f, 0.35f, 0.6f);
                ui.draw(texWhite, W - 24.0f * sc - i * (s + gap), H - 28.0f * sc, s, s, col);
            }
            // traka punjenja (dole u sredini): narandzasta dok se puni, zelena kad je spremno
            {
                float bw = cfg::UI_RELOAD_W * sc, bh = cfg::UI_RELOAD_H * sc, cy = 36.0f * sc;
                float frac = 1.0f - reloadLeft / cfg::RELOAD_TIME;
                ui.draw(texWhite, W / 2, cy, bw + 4 * sc, bh + 4 * sc, glm::vec4(0.0f, 0.0f, 0.0f, 0.5f));
                glm::vec4 col = (reloadLeft <= 0.0f) ? glm::vec4(0.3f, 0.9f, 0.3f, 0.9f) : glm::vec4(1.0f, 0.6f, 0.15f, 0.9f);
                ui.draw(texWhite, W / 2 - bw / 2 + bw * frac / 2, cy, bw * frac, bh, col);
            }
            ui.end(cullOn);
            if (!depthOn) glDisable(GL_DEPTH_TEST);   // ui.end() ga uvek pali, a korisnik ga je iskljucio
        }

        // --- frame limiter (aktivno cekanje, kao na vezbama)
        while (glfwGetTime() - frameStart < 1.0 / cfg::FPS) {}
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // ------------------------------------------------------------ pospremanje
    tankModel.Destroy();
    terrain.mesh.Destroy();
    shell.Destroy();
    wall.Destroy();
    ui.destroy();
    glDeleteProgram(sceneShader.ID);
    glfwTerminate();
    return 0;
}