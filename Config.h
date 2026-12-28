// Config.h - sve konstante projekta na jednom mestu (kao u 2D). Komentari su ASCII.
#ifndef CONFIG_H
#define CONFIG_H

namespace cfg
{
    // Prozor
    constexpr unsigned int WIN_W = 1280;
    constexpr unsigned int WIN_H = 720;
    constexpr const char* WIN_TITLE = "Tenk 3D";
    constexpr double       FPS = 75.0;            // frame limiter
    constexpr bool         FULLSCREEN = false;     // true = ceo ekran (zahtev specifikacije); false = prozor WIN_W x WIN_H (za razvoj)

    // Model tenka (putanja ide sa kosom crtom unapred, model.hpp trazi '/')
    constexpr const char* TANK_PATH = "res/tank/tank.obj";

    // Pivoti u koordinatama modela (model nema svoje pivote, procenjeno iz geometrije)
    // Kupola se okrece oko ose Y kroz ovu tacku, cev se podize oko ose X kroz drugu tacku.
    constexpr float TURRET_PIVOT_X = 0.0f, TURRET_PIVOT_Y = 2.05f, TURRET_PIVOT_Z = -0.35f;
    constexpr float GUN_PIVOT_X = 0.0f, GUN_PIVOT_Y = 2.45f, GUN_PIVOT_Z = 0.95f;
    // Vrh cevi (tamo odakle kasnije polazi metak)
    constexpr float MUZZLE_X = 0.0f, MUZZLE_Y = 2.46f, MUZZLE_Z = 3.74f;

    // Realni uglovi cevi (stepeni): spustanje / podizanje
    constexpr float BARREL_MIN_DEG = -7.0f;
    constexpr float BARREL_MAX_DEG = 17.0f;
    constexpr float TURRET_SPEED_DEG = 40.0f;     // stepeni u sekundi
    constexpr float BARREL_SPEED_DEG = 18.0f;

    // Teren: sfera, vrh sfere je brdo. Centar je na (0, -R, 0), pa je vrh u (0, 0, 0).
    constexpr float SPHERE_R = 1200.0f;
    constexpr int   SPHERE_LON = 512;             // broj segmenata po duzini (gusto: da sfera ne odstupa od prave sfere)
    constexpr int   SPHERE_LAT = 256;             // broj segmenata po sirini
    constexpr float TEX_TILE_METERS = 64.0f;      // koliko metara pokriva jedno ponavljanje teksture (4x4 kvadrata, kvadrat = 16 m); ako se vidi moire, povecaj
    constexpr float WALL_HEIGHT = 8.0f;           // visina providnog zida na ivici igralista (m)
    constexpr float WALL_ANGLE_DEG = 14.0f;       // ugao od vrha na kome je "zid" (tenk staje); i najveci nagib terena
    // poluprecnik igralisa = R * WALL_ANGLE u radijanima = oko 293 m

    // Vozenje
    constexpr float V_FORWARD = 10.0f;            // m/s napred
    constexpr float V_BACK = 5.0f;                // m/s nazad
    constexpr float ACCEL = 4.0f;                 // m/s^2 dok se gas drzi
    constexpr float BRAKE = 7.0f;                 // m/s^2 kad se gas pusti
    constexpr float SLOPE_K = 7.0f;               // koliko nagib usporava/ubrzava (m/s po sinusu nagiba)
    constexpr float HULL_TURN_DEG = 40.0f;        // stepeni u sekundi

    // Kamera (orbita oko tenka)
    constexpr float CAM_DIST_DEFAULT = 16.0f;
    constexpr float CAM_DIST_MIN = 6.0f;
    constexpr float CAM_DIST_MAX = 40.0f;
    constexpr float CAM_LOOK_MIN = -70.0f;        // pogled na dole (stepeni, negativno = dole)
    constexpr float CAM_LOOK_MAX = 30.0f;         // pogled na gore (malo iznad maksimalnog podizanja cevi)
    constexpr float CAM_LOOK_DEFAULT = -15.0f;
    constexpr float CAM_MIN_HEIGHT = 1.5f;        // najmanja visina oka iznad terena
    constexpr float CAM_TARGET_HEIGHT = 6.0f;     // centar orbite iznad tenka: tenk je ispod nisana, ne iza njega
    constexpr float MOUSE_SENS = 0.12f;
    // Snajper rezim (ulazi se skrolom kad je kamera najblize, ili tasterom Shift)
    constexpr float FOV_SNIPER_MAX = 25.0f;       // pocetni (najmanje zumiran) snajper FOV
    constexpr float FOV_SNIPER_MIN = 5.0f;        // najveci zum
    constexpr float SNIPER_FOV_STEP = 2.5f;       // koliko jedan klik tockica menja FOV
    constexpr float SNIPER_EYE_UP = 0.5f;         // oko iznad osovine cevi (m)

    // UI (velicine su za visinu prozora 720 px, skaliraju se sa stvarnom visinom)
    constexpr float UI_CROSSHAIR_PX = 56.0f;
    constexpr float UI_MARKER_PX = 40.0f;
    constexpr float UI_NAME_W = 300.0f;           // ime.png je 512x96
    constexpr float UI_NAME_ALPHA = 0.6f;
    constexpr float UI_RELOAD_W = 240.0f;         // traka punjenja (dole u sredini)
    constexpr float UI_RELOAD_H = 12.0f;
    constexpr float UI_WIN_W = 520.0f;            // poruka kad su sve mete unistene (win.png je 1024x256)

    constexpr float AIM_FAR = 500.0f;             // daljina nisanjenja kad zrak kamere ne pogodi teren
    constexpr float FOV_DEG = 60.0f;
    constexpr float NEAR_PLANE = 0.1f;
    constexpr float FAR_PLANE = 2000.0f;

    // Metak (kosi hitac: gravitacija vuce ka centru sfere)
    constexpr float BULLET_SPEED = 200.0f;        // m/s pri izlasku iz cevi (mora biti ispod sqrt(g*R) = 108 m/s, inace metak "orbitira" iznad terena)
    constexpr float GRAVITY = 9.81f;              // m/s^2
    constexpr float BULLET_STEP = 1.0f / 120.0f;  // fiksni korak simulacije metka (isti za metak i za predvidjanje)
    constexpr float BULLET_MAX_TIME = 10.0f;      // posle ovoliko sekundi metak nestaje
    constexpr float SHELL_SCALE = 3.0f;           // uvecanje mesh-a granate (da se vidi iz daljine)

    // Mete
    constexpr float TANK_COLLISION_DIST = 5.5f;   // najmanja udaljenost izmedju centara tenkova (igrac ne prolazi kroz mete)
    constexpr float DEBRIS_UP_SPEED = 16.0f;      // m/s: kupola odleti nagore
    constexpr float DEBRIS_SIDE_SPEED = 5.0f;     // m/s: i malo u stranu
    constexpr float DEBRIS_SPIN = 4.0f;           // rad/s: obrtanje kupole u letu
    constexpr float DEBRIS_COLLISION_DIST = 3.5f; // najmanja udaljenost tenka od kupole koja je sletela na zemlju

    // Svetlo
    constexpr float DUST_INTERVAL = 0.05f;        // na koliko sekundi se pravi novi oblak prasine iza gusenica
    constexpr float DUST_TIME = 1.3f;             // trajanje jednog oblaka
    constexpr float DUST_SIZE_M = 3.2f;           // konacna velicina oblaka (m)
    constexpr float DUST_RISE = 1.0f;             // m/s: oblak se lagano die
    constexpr float DUST_MIN_SPEED = 1.0f;        // ispod ove brzine nema prasine
    constexpr float FLASH_TIME = 0.12f;           // trajanje blica pri pucanju
    constexpr float FLASH_GLOW_M = 3.0f;          // velicina vidljivog bljeska na vrhu cevi (m)
    constexpr float EXPLOSION_LIGHT_TIME = 1.0f;  // trajanje svetla eksplozije
    constexpr float RELOAD_TIME = 10.0f;          // punjenje (koristi se od M7)
}

#endif