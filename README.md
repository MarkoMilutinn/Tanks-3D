# Tenk 3D

Tenk 3D je Windows desktop igra napravljena u C++-u i OpenGL-u. Igrac vozi tenk po
sfernom terenu, koristi orbitalnu kameru i puca u pet protivnickih tenkova.

## Funkcionalnosti

- Voznja tenka napred/nazad po terenu sa nagibom
- Skretanje tela tenka
- Orbitalna kamera sa zumom i snajper rezimom
- Kupola i cev koja prate nisan
- Metci sa gravitacijom i kolizijama
- Mete sa efektom unistenja i kupolom koja odleti
- Eksplozije, bljesak cevi i oblaci prasine
- Providna granica igralista
- Indikator punjenja i pokazivac stanja meta

## Kontrole

| Taster ili akcija | Radnja |
|---|---|
| W | Voznja napred |
| S | Voznja nazad |
| A | Skretanje levo |
| D | Skretanje desno |
| Mis | Okretanje kamere oko tenka |
| Scroll | Zumiranje |
| Levi taster misa / Space | Pucanje |
| Left Shift / skrol do kraja | Snajper rezim |
| R | Restart igre |
| C | Ukljuci/iskljuci face culling |
| V | Ukljuci/iskljuci testiranje dubine |
| ESC | Izlaz |

Pucanje je moguce tek kada se traka punjenja popuni. Cilj igre je unistiti svih pet
meta.

## Zahtevi

- Windows 10 ili 11
- Visual Studio 2022
- Desktop development with C++ workload
- MSVC v143
- Windows 10/11 SDK
- OpenGL 3.3 kompatibilna graficka karta i upravljac

Projekat koristi sledece NuGet native pakete:

- GLEW
- GLFW
- GLM
- Assimp

Paketi su vec navedeni u `packages.config` i treba ih vraceno na lokalni sistem pre
prvog build-a.

## Build i pokretanje

1. Otvoriti `WOT.sln` u Visual Studio 2022.
2. Izabrati konfiguraciju `Debug` ili `Release` i platformu `x64`.
3. Izmenuti/restorovati NuGet pakete preko **Tools > NuGet Package Manager >
   Package Manager Console**:

```powershell
Update-Package -reinstall
```

4. Pokrenuti build sa **Build > Build Solution**.
5. Pokrenuti program iz Visual Studija (`F5`) ili otvoriti
   `x64\Debug\WOT.exe` ili `x64\Release\WOT.exe`.

Program koristi relativne putanje prema `res\` folderu i shader fajlovima, zato ga
pokretati iz korenskog foldera projekta.

## Konfiguracija

Velicina prozora, fullscreen, brzina tenka, kamera, metci, granica i ostale konstante
nalaze se u `Config.h`.

## Struktura projekta

- `Main.cpp` - glavna petlja, unos, fizika metka i renderovanje
- `Camera.h` - orbitalna kamera i snajper rezim
- `Tank.h` - telo, kupola, cev i kretanje tenka
- `Targets.h` - protivnicki tenkovi i efekt unistenja
- `Bullet.h` - kretanje i kolizije metka
- `Terrain.h` - sferni teren
- `Wall.h` - granica igralista
- `UI.h` - nisan, traka punjenja i ostali UI elementi
- `scene.vert`, `scene.frag` - shader za 3D scenu
- `ui.vert`, `ui.frag` - shader za 2D elemente
- `res/tank/tank.obj` i `res/tank/tank.mtl` - model tenka
- `res/ui/` - teksture interfejsa

## Licenca resursa

Model tenka u `res/tank/` objavljen je pod CC0 1.0 licencu. Originalni resurs i
licencu pogledati u `res/tank/License.txt`.
