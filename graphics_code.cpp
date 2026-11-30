#define _CRT_SECURE_NO_WARNINGS
#define STB_IMAGE_IMPLEMENTATION
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#include "stb_image.h"
#include <GL/glew.h>
#include <GL/glut.h>
#include <iostream>
#include <math.h>
#include <string>
#include <vector>
#include <cstdlib>
#include <algorithm>
#include <stdio.h>
using namespace std;

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

float orbitAngle = 0.0f;
int   selectedPlanet = -1;
float camRadius = 800.0f;
float camTheta = 0.0f;
float camPhi = 1.0f;

// Forward declarations for skybox
GLuint loadGrassSkybox();
GLuint loadSnowSkybox();
GLuint loadDesertSkybox();
GLuint loadSeaSkybox();
GLuint loadVenusSkybox();
GLuint loadMarsSkybox();
void drawSkybox(float size, GLuint texID);
void setCamera();
float planetZoom = 7.0f;
int   winW = 1280, winH = 720;
bool  sunExploded = false;
int   currentBiome = 0; // 0: Space, 1: Grass, 2: Snow, 3: Desert, 4: Sea, 5: Venus, 6: Mars
GLuint g_grassSkyboxTex = 0;
GLuint g_snowSkyboxTex = 0;
GLuint g_desertSkyboxTex = 0;
GLuint g_seaSkyboxTex = 0;
GLuint g_venusSkyboxTex = 0;
GLuint g_marsSkyboxTex = 0;
float timeScale = 1.0f;
float autoOrbitTimer = 0.0f;
float autoOrbitSpeed = 0.008f;
bool  autoOrbitEnabled = true;
float camLerpFactor = 0.0f;
float bloomIntensity = 0.0f;
float walkTimer = 0.0f;
float screenFlashAlpha = 0.0f;

struct EnvironmentalParticle {
    float x, y, z;
    float vx, vy, vz;
    float size;
    float life;
};
vector<EnvironmentalParticle> g_snowParticles;
vector<EnvironmentalParticle> g_sandParticles;
vector<EnvironmentalParticle> g_cloudParticles;

void updateAndDrawSnow(float cx, float cy, float cz);
void updateAndDrawSand(float cx, float cy, float cz);
void updateAndDrawClouds(float cx, float cy, float cz);
void initEnvironmentalEffects();

GLuint texSun, texMerc, texVen, texEar, texMars,
texJup, texSat, texRing, texUra, texNep, texGal, texMercSurf;

struct PlanetInsideDesc {
    float skyTopR, skyTopG, skyTopB;
    float skyHorR, skyHorG, skyHorB;
    float gndR, gndG, gndB;
    float ambR, ambG, ambB;
    bool  fog;
    float fogR, fogG, fogB, fogDensity;
    bool  hasStars;
    float sunR, sunG, sunB, sunSize;
    const char* label;
};

PlanetInsideDesc insideDesc[] = {
    {1.0f,0.25f,0.0f, 1.0f,0.08f,0.0f,  0.9f,0.4f,0.05f,
     1.0f,0.5f,0.15f, true, 1.0f,0.35f,0.05f,0.003f,
     false,0,0,0,0,
     "Inside the SUN - 15 million C plasma core"},
    {0.0f,0.0f,0.0f,  0.01f,0.01f,0.02f, 0.4f,0.38f,0.35f,
     0.18f,0.18f,0.20f, false,0,0,0,0,
     true, 1.0f,0.95f,0.8f,90.f,
     "Mercury - No atmosphere - Harsh shadows - Sun is 3x larger here"},
    {0.75f,0.55f,0.15f, 0.95f,0.75f,0.25f, 0.6f,0.45f,0.15f,
     0.7f,0.55f,0.2f, true, 0.9f,0.7f,0.2f,0.0025f,
     false, 0.95f,0.8f,0.3f,30.f,
     "Venus - 462C - Sulfuric acid clouds block the sky"},
    {0.05f,0.3f,0.9f, 0.3f,0.62f,1.0f, 0.1f,0.48f,0.12f,
     0.45f,0.65f,0.9f, false,0,0,0,0,
     true, 1.0f,0.98f,0.85f,28.f,
     "Earth Surface"},
    {0.6f,0.25f,0.1f, 0.85f,0.45f,0.2f, 0.55f,0.25f,0.1f,
     0.5f,0.35f,0.2f, true, 0.75f,0.4f,0.15f,0.0015f,
     true, 0.95f,0.85f,0.6f,20.f,
     "Mars - Red dust storms - Thin CO2 atmosphere"},
    {0.55f,0.4f,0.25f, 0.75f,0.6f,0.4f, 0.5f,0.38f,0.22f,
     0.5f,0.4f,0.28f, true, 0.65f,0.5f,0.3f,0.002f,
     false,0,0,0,0,
     "Jupiter - Gas giant - No solid surface - Massive storms"},
    {0.6f,0.55f,0.3f, 0.85f,0.78f,0.45f, 0.65f,0.58f,0.3f,
     0.6f,0.55f,0.32f, true, 0.75f,0.68f,0.38f,0.0012f,
     false,0,0,0,0,
     "Saturn - Rings fill the sky - Less dense than water!"},
    {0.05f,0.55f,0.65f, 0.15f,0.75f,0.85f, 0.05f,0.5f,0.6f,
     0.2f,0.65f,0.75f, true, 0.1f,0.7f,0.8f,0.002f,
     false,0,0,0,0,
     "Uranus - Methane ice giant - Rotates on its side"},
    {0.02f,0.05f,0.45f, 0.05f,0.15f,0.75f, 0.03f,0.08f,0.5f,
     0.1f,0.2f,0.7f, true, 0.05f,0.12f,0.65f,0.002f,
     false,0,0,0,0,
     "Neptune - 2100 km/h winds - Darkest storms in solar system"},
};

struct PlanetInfo {
    string name, mass, gravity, temp, type, desc;
    string diameter, moons, dayLength, yearLength, distFromSun, atmosphere, funFact;
    float dist, size, speed, inclination, eccen, rotSpeed, axialTilt;
    GLuint texture;
    float currentX = 0, currentY = 0, currentZ = 0;
    float orbitAngleLocal = 0.0f;
    float rotAngleLocal = 0.0f;
    bool  exploded = false;
};
vector<PlanetInfo> solarSystem;

bool  insidePlanet = false;
float insideCamX = 0.0f;
float insideCamY = 10.0f;
float insideCamZ = 30.0f;
float insideCamYaw = -90.0f;
float insideCamPitch = 0.0f;
float insideMoveSpeed = 8.0f;  // زيادة السرعة الافتراضية

#define STAR_COUNT 1500
#define NEBULA_COUNT 10
#define HERO_STAR_COUNT 15
static float starPX[STAR_COUNT], starPY[STAR_COUNT], starPZ[STAR_COUNT];
static float starBr[STAR_COUNT], starSize[STAR_COUNT];
static int   starSpec[STAR_COUNT];
static float starPhase[STAR_COUNT];
static float nebPX[NEBULA_COUNT], nebPY[NEBULA_COUNT], nebPZ[NEBULA_COUNT];
static float nebR[NEBULA_COUNT], nebG[NEBULA_COUNT], nebB[NEBULA_COUNT], nebSz[NEBULA_COUNT];
static float heroPX[HERO_STAR_COUNT], heroPY[HERO_STAR_COUNT], heroPZ[HERO_STAR_COUNT];
static float heroBr[HERO_STAR_COUNT];
static bool  starsInited = false;

void initStars() {
    if (starsInited)return; starsInited = true; srand(12345);
    for (int i = 0; i < STAR_COUNT; i++) {
        float theta = (rand() % 3600) * M_PI / 1800.f;
        float phi = (2 + rand() % 88) * M_PI / 180.f;
        if (rand() % 2) phi = M_PI - phi;
        float r = 1350.f + (rand() % 100);
        starPX[i] = r * cos(phi) * cos(theta);
        starPY[i] = r * sin(phi);
        starPZ[i] = r * cos(phi) * sin(theta);
        starBr[i] = 0.3f + (rand() % 70) / 100.f;
        starSize[i] = 1.0f + (rand() % 35) / 15.f;
        starSpec[i] = rand() % 10;
        starPhase[i] = (rand() % 628) / 100.f;
    }
    for (int i = 0; i < NEBULA_COUNT; i++) {
        float theta = (rand() % 360) * M_PI / 180.f;
        float phi = (10 + rand() % 70) * M_PI / 180.f;
        if (rand() % 2) phi = M_PI - phi;
        float r = 1380.f;
        nebPX[i] = r * cos(phi) * cos(theta); nebPY[i] = r * sin(phi); nebPZ[i] = r * cos(phi) * sin(theta);
        int nc = rand() % 4;
        if (nc == 0) { nebR[i] = 0.15f; nebG[i] = 0.05f; nebB[i] = 0.25f; }
        else if (nc == 1) { nebR[i] = 0.08f; nebG[i] = 0.15f; nebB[i] = 0.25f; }
        else if (nc == 2) { nebR[i] = 0.20f; nebG[i] = 0.08f; nebB[i] = 0.12f; }
        else { nebR[i] = 0.05f; nebG[i] = 0.18f; nebB[i] = 0.12f; }
        nebSz[i] = 60.f + (rand() % 80);
    }
    for (int i = 0; i < HERO_STAR_COUNT; i++) {
        float theta = (rand() % 360) * M_PI / 180.f;
        float phi = (5 + rand() % 80) * M_PI / 180.f;
        if (rand() % 2) phi = M_PI - phi;
        float r = 1360.f;
        heroPX[i] = r * cos(phi) * cos(theta); heroPY[i] = r * sin(phi); heroPZ[i] = r * cos(phi) * sin(theta);
        heroBr[i] = 0.7f + (rand() % 30) / 100.f;
    }
}

void drawStars(float visibility, float camX, float camY, float camZ) {
    if (visibility <= 0.01f)return;
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    for (int i = 0; i < NEBULA_COUNT; i++) {
        float pulse = 0.85f + 0.15f * sin(orbitAngle * 0.3f + i * 1.2f);
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(nebR[i] * pulse, nebG[i] * pulse, nebB[i] * pulse, visibility * 0.12f * pulse);
        glVertex3f(nebPX[i] + camX, nebPY[i] + camY, nebPZ[i] + camZ);
        for (int j = 0; j <= 16; j++) {
            float a = j * 2.f * M_PI / 16; float nr = nebSz[i];
            glColor4f(nebR[i], nebG[i], nebB[i], 0.0f);
            glVertex3f(nebPX[i] + camX + cos(a) * nr, nebPY[i] + camY + sin(a) * nr * 0.6f, nebPZ[i] + camZ + sin(a) * nr);
        }
        glEnd();
    }
    glBegin(GL_POINTS);
    for (int i = 0; i < STAR_COUNT; i++) {
        float t1 = sin(orbitAngle * 2.3f + starPhase[i]);
        float t2 = sin(orbitAngle * 1.1f + starPhase[i] * 1.7f);
        float t3 = sin(orbitAngle * 3.7f + starPhase[i] * 0.5f);
        float twinkle = 0.45f + 0.28f * t1 + 0.17f * t2 + 0.10f * t3;
        float alpha = visibility * starBr[i] * twinkle;
        int sc = starSpec[i];
        if (sc < 3) glColor4f(0.70f, 0.80f, 1.00f, alpha);
        else if (sc < 5) glColor4f(0.90f, 0.92f, 1.00f, alpha);
        else if (sc < 7) glColor4f(1.00f, 0.98f, 0.85f, alpha);
        else if (sc < 9) glColor4f(1.00f, 0.85f, 0.65f, alpha);
        else glColor4f(1.00f, 0.70f, 0.55f, alpha);
        glPointSize(starSize[i] * twinkle);
        glVertex3f(starPX[i] + camX, starPY[i] + camY, starPZ[i] + camZ);
    }
    glEnd();
    for (int i = 0; i < HERO_STAR_COUNT; i++) {
        float tw = 0.6f + 0.4f * sin(orbitAngle * 1.8f + i * 2.1f);
        float a = visibility * heroBr[i] * tw;
        float hx = heroPX[i] + camX, hy = heroPY[i] + camY, hz = heroPZ[i] + camZ;
        float flen = 8.f + 6.f * tw;
        glLineWidth(1.5f);
        glBegin(GL_LINES);
        glColor4f(0.9f, 0.95f, 1.0f, a * 0.7f);
        glVertex3f(hx - flen, hy, hz); glVertex3f(hx + flen, hy, hz);
        glVertex3f(hx, hy - flen, hz); glVertex3f(hx, hy + flen, hz);
        glEnd();
        glPointSize(3.5f * tw);
        glBegin(GL_POINTS); glColor4f(1, 1, 0.95f, a); glVertex3f(hx, hy, hz); glEnd();
    }
    glPointSize(1.0f); glLineWidth(1.0f);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawSunInSky(float r, float g, float b, float sunSize) {
    float dx = 0 - insideCamX, dy = 200.f, dz = 0 - insideCamZ;
    float len = sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 1.f)return;
    float nx = dx / len, ny = dy / len, nz = dz / len;
    float ux, uy, uz;
    if (fabs(nx) < 0.9f) { ux = 0; uy = nz; uz = -ny; }
    else { ux = -nz; uy = 0; uz = nx; }
    float ul = sqrt(ux * ux + uy * uy + uz * uz); ux /= ul; uy /= ul; uz /= ul;
    float vx = ny * uz - nz * uy, vy = nz * ux - nx * uz, vz = nx * uy - ny * ux;
    float cx = insideCamX + nx * 1350, cy = insideCamY + ny * 1350, cz = insideCamZ + nz * 1350;
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(r, g * 0.7f, b * 0.3f, 0.0f); glVertex3f(cx, cy, cz);
    for (int j = 0; j <= 32; j++) {
        float a = j * 2.f * M_PI / 32; float px = cos(a) * sunSize * 3, py = sin(a) * sunSize * 3;
        glColor4f(r * 0.9f, g * 0.6f, b * 0.2f, 0.08f);
        glVertex3f(cx + ux * px + vx * py, cy + uy * px + vy * py, cz + uz * px + vz * py);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(r, g * 0.9f, b * 0.5f, 0.5f); glVertex3f(cx, cy, cz);
    for (int j = 0; j <= 32; j++) {
        float a = j * 2.f * M_PI / 32; float px = cos(a) * sunSize * 1.5f, py = sin(a) * sunSize * 1.5f;
        glColor4f(r, g * 0.8f, b * 0.3f, 0.1f);
        glVertex3f(cx + ux * px + vx * py, cy + uy * px + vy * py, cz + uz * px + vz * py);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 0.9f, 1.0f); glVertex3f(cx, cy, cz);
    for (int j = 0; j <= 32; j++) {
        float a = j * 2.f * M_PI / 32; float px = cos(a) * sunSize, py = sin(a) * sunSize;
        glColor4f(r, g * 0.9f, b * 0.5f, 0.9f);
        glVertex3f(cx + ux * px + vx * py, cy + uy * px + vy * py, cz + uz * px + vz * py);
    }
    glEnd();
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawEarthSunInSky(float eDay) {
    float sunAngle = eDay * 2.f * M_PI;
    float sunHeight = sin(sunAngle);

    if (sunHeight < -0.12f) return;

    float sunDirX = -cos(sunAngle);
    float sunDirY = (sunHeight < 0.0f) ? sunHeight * 0.5f : sunHeight;
    float sunDirZ = 0.0f;

    float lenSun = sqrt(sunDirX * sunDirX + sunDirY * sunDirY + sunDirZ * sunDirZ);
    if (lenSun < 0.001f) return;
    sunDirX /= lenSun; sunDirY /= lenSun; sunDirZ /= lenSun;

    if (sunDirY < 0.015f) sunDirY = 0.015f;

    float cx = insideCamX + sunDirX * 1350.f;
    float cy = insideCamY + sunDirY * 1350.f;
    float cz = insideCamZ + sunDirZ * 1350.f;

    float ux = 0.0f, uy = 0.0f, uz = 1.0f;
    float vx = sunDirY * uz - sunDirZ * uy;
    float vy = sunDirZ * ux - sunDirX * uz;
    float vz = sunDirX * uy - sunDirY * ux;
    float vl = sqrt(vx * vx + vy * vy + vz * vz);
    if (vl > 0.001f) { vx /= vl; vy /= vl; vz /= vl; }

    float horizonFactor = max(0.f, 1.f - sunHeight * 3.5f);
    horizonFactor = min(1.f, horizonFactor);

    float sR, sG, sB;
    if (horizonFactor > 0.6f) {
        float t = (horizonFactor - 0.6f) / 0.4f;
        sR = 1.0f;
        sG = 0.30f + (1.f - t) * 0.25f;
        sB = 0.0f + (1.f - t) * 0.05f;
    }
    else if (horizonFactor > 0.2f) {
        float t = (horizonFactor - 0.2f) / 0.4f;
        sR = 1.0f;
        sG = 0.55f + (1.f - t) * 0.35f;
        sB = 0.0f + (1.f - t) * 0.15f;
    }
    else {
        sR = 1.0f;
        sG = 0.95f;
        sB = 0.70f;
    }

    float sunSize = 18.f + 22.f * horizonFactor;
    float sunAlpha = (sunHeight < 0.0f) ? max(0.f, sunHeight + 0.12f) / 0.12f : 1.0f;

    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    float outerGlow = sunSize * (3.5f + 3.0f * horizonFactor);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(sR * 0.6f, sG * 0.3f, sB * 0.1f, 0.0f);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= 48; i++) {
        float a = i * 2.f * M_PI / 48;
        glColor4f(sR * 0.8f, sG * 0.4f, sB * 0.1f, 0.06f * sunAlpha);
        glVertex3f(cx + ux * cos(a) * outerGlow + vx * sin(a) * outerGlow,
            cy + uy * cos(a) * outerGlow + vy * sin(a) * outerGlow,
            cz + uz * cos(a) * outerGlow + vz * sin(a) * outerGlow);
    }
    glEnd();

    float midGlow = sunSize * 2.2f;
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(sR, sG * 0.85f, sB * 0.4f, 0.45f * sunAlpha);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= 40; i++) {
        float a = i * 2.f * M_PI / 40;
        glColor4f(sR, sG * 0.55f, sB * 0.15f, 0.0f);
        glVertex3f(cx + ux * cos(a) * midGlow + vx * sin(a) * midGlow,
            cy + uy * cos(a) * midGlow + vy * sin(a) * midGlow,
            cz + uz * cos(a) * midGlow + vz * sin(a) * midGlow);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 0.98f, 0.90f, 0.95f * sunAlpha);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= 36; i++) {
        float a = i * 2.f * M_PI / 36;
        glColor4f(sR, sG * 0.88f, sB * 0.45f, 0.7f * sunAlpha);
        glVertex3f(cx + ux * cos(a) * sunSize * 1.5f + vx * sin(a) * sunSize * 1.5f,
            cy + uy * cos(a) * sunSize * 1.5f + vy * sin(a) * sunSize * 1.5f,
            cz + uz * cos(a) * sunSize * 1.5f + vz * sin(a) * sunSize * 1.5f);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 0.95f, 1.0f * sunAlpha);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= 36; i++) {
        float a = i * 2.f * M_PI / 36;
        glColor4f(sR, sG * 0.92f, sB * 0.55f, 0.92f * sunAlpha);
        glVertex3f(cx + ux * cos(a) * sunSize + vx * sin(a) * sunSize,
            cy + uy * cos(a) * sunSize + vy * sin(a) * sunSize,
            cz + uz * cos(a) * sunSize + vz * sin(a) * sunSize);
    }
    glEnd();

    if (horizonFactor > 0.3f) {
        float rayAlpha = (horizonFactor - 0.3f) / 0.7f * 0.35f * sunAlpha;
        glBegin(GL_QUADS);
        glColor4f(sR, sG * 0.5f, sB * 0.1f, rayAlpha);
        glVertex3f(cx - ux * 500.f - vx * 2.f, cy - uy * 500.f - vy * 2.f, cz - uz * 500.f - vz * 2.f);
        glVertex3f(cx + ux * 500.f - vx * 2.f, cy + uy * 500.f - vy * 2.f, cz + uz * 500.f - vz * 2.f);
        glColor4f(sR, sG * 0.4f, 0.0f, 0.0f);
        glVertex3f(cx + ux * 500.f + vx * 15.f, cy + uy * 500.f + vy * 15.f, cz + uz * 500.f + vz * 15.f);
        glVertex3f(cx - ux * 500.f + vx * 15.f, cy - uy * 500.f + vy * 15.f, cz - uz * 500.f + vz * 15.f);
        glEnd();
    }

    if (horizonFactor > 0.25f) {
        float bandAlpha = (horizonFactor - 0.25f) / 0.75f * 0.65f * sunAlpha;
        float bandR2 = 1000.f;

        for (int layer = 0; layer < 4; layer++) {
            float layerH = 25.f + layer * 55.f;
            float layerAlpha = bandAlpha * (1.f - layer * 0.22f);
            float layerR = sR * (1.f - layer * 0.15f);
            float layerG = sG * (0.5f - layer * 0.08f);
            float layerB = sB * 0.1f;

            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= 72; i++) {
                float a = i * 2.f * M_PI / 72;
                glColor4f(layerR, layerG, layerB, layerAlpha * (1.f - layer * 0.15f));
                glVertex3f(insideCamX + cos(a) * bandR2, -4.f, insideCamZ + sin(a) * bandR2);
                glColor4f(layerR * 0.6f, layerG * 0.3f, 0.0f, 0.0f);
                glVertex3f(insideCamX + cos(a) * bandR2, layerH + 15.f, insideCamZ + sin(a) * bandR2);
            }
            glEnd();
        }

        float sunScreenAngle = atan2(sunDirX, sunDirZ);
        float glowWidth = M_PI * 0.5f + horizonFactor * M_PI * 0.4f;
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(sR, sG * 0.7f, sB * 0.1f, bandAlpha * 0.8f);
        glVertex3f(insideCamX + sunDirX * 200.f, -4.f, insideCamZ + sunDirZ * 200.f);
        for (int i = 0; i <= 32; i++) {
            float a = sunScreenAngle - glowWidth + i * 2.f * glowWidth / 32;
            float dist = 900.f;
            glColor4f(sR * 0.5f, sG * 0.3f, 0.0f, 0.0f);
            glVertex3f(insideCamX + sin(a) * dist, 5.f, insideCamZ + cos(a) * dist);
        }
        glEnd();
    }

    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawMoonInSky(float eDay) {
    float moonAngle = eDay * 2.f * M_PI + M_PI;
    float moonHeight = sin(moonAngle);
    if (moonHeight < -0.1f) return;

    float dx = -cos(moonAngle), dy = moonHeight, dz = 0.0f;
    float len = sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 0.001f) return;
    dx /= len; dy /= len; dz /= len;
    if (dy < 0.03f) dy = 0.03f;

    float cx = insideCamX + dx * 1300.f;
    float cy = insideCamY + dy * 1300.f;
    float cz = insideCamZ + dz * 1300.f;

    float ux = 0.f, uy = 0.f, uz = 1.f;
    float vx = dy * uz - dz * uy, vy = dz * ux - dx * uz, vz = dx * uy - dy * ux;
    float vl = sqrt(vx * vx + vy * vy + vz * vz);
    if (vl > 0.001f) { vx /= vl; vy /= vl; vz /= vl; }

    float moonSz = 14.f;
    float moonAlpha = min(1.f, moonHeight * 5.f + 0.3f);

    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.7f, 0.75f, 0.9f, 0.0f);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= 24; i++) {
        float a = i * 2.f * M_PI / 24;
        glColor4f(0.55f, 0.60f, 0.75f, 0.07f * moonAlpha);
        glVertex3f(cx + ux * cos(a) * moonSz * 3.f + vx * sin(a) * moonSz * 3.f,
            cy + uy * cos(a) * moonSz * 3.f + vy * sin(a) * moonSz * 3.f,
            cz + uz * cos(a) * moonSz * 3.f + vz * sin(a) * moonSz * 3.f);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.85f, 0.88f, 0.95f, 0.18f * moonAlpha);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= 24; i++) {
        float a = i * 2.f * M_PI / 24;
        glColor4f(0.6f, 0.65f, 0.80f, 0.0f);
        glVertex3f(cx + ux * cos(a) * moonSz * 1.8f + vx * sin(a) * moonSz * 1.8f,
            cy + uy * cos(a) * moonSz * 1.8f + vy * sin(a) * moonSz * 1.8f,
            cz + uz * cos(a) * moonSz * 1.8f + vz * sin(a) * moonSz * 1.8f);
    }
    glEnd();

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.93f, 0.93f, 0.88f, 0.98f * moonAlpha);
    glVertex3f(cx, cy, cz);
    for (int i = 0; i <= 32; i++) {
        float a = i * 2.f * M_PI / 32;
        glColor4f(0.72f, 0.72f, 0.67f, 0.90f * moonAlpha);
        glVertex3f(cx + ux * cos(a) * moonSz + vx * sin(a) * moonSz,
            cy + uy * cos(a) * moonSz + vy * sin(a) * moonSz,
            cz + uz * cos(a) * moonSz + vz * sin(a) * moonSz);
    }
    glEnd();

    float craters[][3] = { {0.3f, 0.2f, 2.5f},{-0.4f, -0.1f, 1.8f},{0.1f, -0.35f, 1.2f},{-0.2f, 0.35f, 1.5f} };
    for (auto& cr : craters) {
        float cpx = cx + ux * (cr[0] * moonSz) + vx * (cr[1] * moonSz);
        float cpy = cy + uy * (cr[0] * moonSz) + vy * (cr[1] * moonSz);
        float cpz = cz + uz * (cr[0] * moonSz) + vz * (cr[1] * moonSz);
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(0.58f, 0.58f, 0.54f, 0.55f * moonAlpha);
        glVertex3f(cpx, cpy, cpz);
        for (int i = 0; i <= 10; i++) {
            float a = i * 2.f * M_PI / 10;
            glColor4f(0.62f, 0.62f, 0.58f, 0.20f * moonAlpha);
            glVertex3f(cpx + ux * cos(a) * cr[2] + vx * sin(a) * cr[2],
                cpy + uy * cos(a) * cr[2] + vy * sin(a) * cr[2],
                cpz + uz * cos(a) * cr[2] + vz * sin(a) * cr[2]);
        }
        glEnd();
    }

    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    float moonGlow = moonHeight * moonAlpha * 0.18f;
    if (moonGlow > 0.01f) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 64; i++) {
            float a = i * 2.f * M_PI / 64;
            glColor4f(0.55f, 0.60f, 0.80f, moonGlow);
            glVertex3f(insideCamX + cos(a) * 900.f, -4.f, insideCamZ + sin(a) * 900.f);
            glColor4f(0.4f, 0.45f, 0.65f, 0.0f);
            glVertex3f(insideCamX + cos(a) * 900.f, 35.f, insideCamZ + sin(a) * 900.f);
        }
        glEnd();
    }

    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawSunCoronaSpikes(float px, float py, float pz, float radius) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    int numSpikes = 24;
    float baseGlow = radius * 1.1f;
    GLUquadric* hq = gluNewQuadric();
    glPushMatrix(); glTranslatef(px, py, pz);
    float pulse = 1.f + 0.03f * sin(orbitAngle * 1.5f);
    glColor4f(1.0f, 0.95f, 0.75f, 0.18f); gluSphere(hq, radius * 1.15f * pulse, 32, 32);
    glColor4f(1.0f, 0.85f, 0.50f, 0.10f); gluSphere(hq, radius * 1.40f * pulse, 28, 28);
    glColor4f(0.95f, 0.70f, 0.30f, 0.05f); gluSphere(hq, radius * 1.85f * pulse, 24, 24);
    glColor4f(0.90f, 0.55f, 0.15f, 0.025f); gluSphere(hq, radius * 2.60f * pulse, 20, 20);
    glPopMatrix(); gluDeleteQuadric(hq);
    for (int s = 0; s < numSpikes; s++) {
        float baseAng = s * 2.f * M_PI / numSpikes;
        float spikeAng = baseAng + orbitAngle * (0.02f + s * 0.001f);
        float spikeLen = radius * (1.6f + 0.5f * sin(orbitAngle * 1.8f + s * 0.7f));
        float spikeW = radius * 0.08f;
        float dx2 = cos(spikeAng), dz2 = sin(spikeAng);
        float perpX = -dz2, perpZ = dx2;
        float tipX = px + dx2 * spikeLen, tipZ = pz + dz2 * spikeLen;
        float b1X = px + dx2 * baseGlow + perpX * spikeW, b1Z = pz + dz2 * baseGlow + perpZ * spikeW;
        float b2X = px + dx2 * baseGlow - perpX * spikeW, b2Z = pz + dz2 * baseGlow - perpZ * spikeW;
        float alpha = 0.25f + 0.12f * sin(orbitAngle * 2.2f + s * 1.1f);
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 0.90f, 0.55f, alpha);
        glVertex3f(b1X, py, b1Z); glVertex3f(b2X, py, b2Z);
        glColor4f(1.0f, 0.75f, 0.30f, 0.0f);
        glVertex3f(tipX, py, tipZ);
        glEnd();
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawSaturnRingsInSky() {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    struct RingDef { float r, g, b, a, inner, outer; };
    RingDef rings[] = {
        {0.95f,0.88f,0.62f,0.55f, 500.f,580.f},
        {0.88f,0.80f,0.55f,0.48f, 620.f,720.f},
        {0.75f,0.68f,0.45f,0.38f, 760.f,860.f},
        {0.82f,0.76f,0.52f,0.30f, 900.f,1000.f},
        {0.65f,0.58f,0.38f,0.20f,1040.f,1120.f},
    };
    float ry = 60.f + insideCamY;
    for (auto& rg : rings) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 180; i++) {
            float a = i * 2.f * M_PI / 180;
            glColor4f(rg.r, rg.g, rg.b, rg.a);
            glVertex3f(insideCamX + cos(a) * rg.inner, ry, insideCamZ + sin(a) * rg.inner);
            glVertex3f(insideCamX + cos(a) * rg.outer, ry, insideCamZ + sin(a) * rg.outer);
        }
        glEnd();
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawGradientSky(float topR, float topG, float topB,
    float horR, float horG, float horB) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    int slices = 64, stacks = 20; float R = 1500.f;
    for (int j = 0; j < stacks; j++) {
        float phi0 = (float)j / stacks * M_PI * 0.5f, phi1 = (float)(j + 1) / stacks * M_PI * 0.5f;
        float t0 = (float)j / stacks, t1 = (float)(j + 1) / stacks;
        float r0 = horR + (topR - horR) * t0, g0 = horG + (topG - horG) * t0, b0 = horB + (topB - horB) * t0;
        float r1 = horR + (topR - horR) * t1, g1 = horG + (topG - horG) * t1, b1 = horB + (topB - horB) * t1;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= slices; i++) {
            float th = (float)i / slices * 2.f * M_PI;
            glColor3f(r0, g0, b0);
            glVertex3f(R * cos(phi0) * cos(th), R * sin(phi0), R * cos(phi0) * sin(th));
            glColor3f(r1, g1, b1);
            glVertex3f(R * cos(phi1) * cos(th), R * sin(phi1), R * cos(phi1) * sin(th));
        }
        glEnd();
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= slices; i++) {
            float th = (float)i / slices * 2.f * M_PI;
            glColor3f(horR * 0.4f, horG * 0.4f, horB * 0.4f);
            glVertex3f(R * cos(phi0) * cos(th), -R * sin(phi0), R * cos(phi0) * sin(th));
            glColor3f(horR * 0.2f, horG * 0.2f, horB * 0.2f);
            glVertex3f(R * cos(phi1) * cos(th), -R * sin(phi1), R * cos(phi1) * sin(th));
        }
        glEnd();
    }
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void getGroundColor(int pi, float h, float& r, float& g, float& b) {
    switch (pi) {
    case 0: r = 0.95f; g = 0.45f; b = 0.05f; break;
    case 1: r = 0.42f; g = 0.41f; b = 0.40f; break;
    case 2: r = 0.72f; g = 0.48f; b = 0.15f; break;
    case 3: r = 0.12f; g = 0.42f; b = 0.12f; break;
    case 4: r = 0.62f; g = 0.22f; b = 0.08f; break;
    default: r = 0.5f; g = 0.5f; b = 0.5f; break;
    }
}

static bool isNearRiver(float wx, float wz) {
    float riverX = -180.f;
    float halfW = 80.f;
    return (fabs(wx - riverX) < halfW);
}

// =====================================================================
// TREE - شجرة كونية (Pine) بـ 3 طبقات زي الصورة
// =====================================================================
void drawTree(float tx, float ty, float tz, float scale, float rT, float gT) {
    GLUquadric* q = gluNewQuadric();
    glEnable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);

    float wind = sin(orbitAngle * 1.1f + tx * 0.04f + tz * 0.03f) * 0.3f * scale;
    float wind2 = sin(orbitAngle * 0.8f + tx * 0.05f) * 0.2f * scale;

    // الجذع
    glPushMatrix();
    glTranslatef(tx + wind * 0.05f, ty - 5.f, tz + wind2 * 0.05f);
    glRotatef(-90, 1, 0, 0);
    glColor3f(0.30f * rT, 0.18f, 0.09f);
    gluCylinder(q, scale * 0.5f, scale * 0.35f, scale * 4.f, 8, 2);
    glPopMatrix();

    // 3 طبقات كونية من أكبر (أسفل) لأصغر (أعلى)
    struct TierDef { float yBase, coneBaseR, coneTopR, coneH; };
    TierDef tiers[] = {
        { ty - 5.f + scale * 2.0f,  scale * 4.8f, 0.2f, scale * 5.5f },  // الطبقة السفلية - أكبر
        { ty - 5.f + scale * 5.5f,  scale * 3.4f, 0.15f, scale * 4.5f }, // الطبقة الوسطى
        { ty - 5.f + scale * 8.2f,  scale * 2.1f, 0.1f,  scale * 4.0f }, // الطبقة العليا - أصغر
    };

    for (int t = 0; t < 3; t++) {
        auto& tier = tiers[t];
        float tw = wind * (0.06f + t * 0.04f);
        float tw2 = wind2 * (0.06f + t * 0.04f);

        // لون أخضر نابض بحسب الطبقة
        float greenShade = 0.42f + t * 0.05f;
        glColor3f(0.05f * rT, greenShade * gT, 0.06f);

        glPushMatrix();
        glTranslatef(tx + tw, tier.yBase, tz + tw2);
        glRotatef(-90, 1, 0, 0);
        gluCylinder(q, tier.coneBaseR, tier.coneTopR, tier.coneH, 14, 3);

        // قاع كل طبقة (disk مغلق)
        glColor3f(0.04f * rT, (greenShade - 0.06f) * gT, 0.04f);
        gluDisk(q, 0, tier.coneBaseR, 14, 1);
        glPopMatrix();
    }

    // قمة مدببة صغيرة
    float topW = wind * 0.1f, topW2 = wind2 * 0.1f;
    glPushMatrix();
    glTranslatef(tx + topW, tiers[2].yBase + tiers[2].coneH, tz + topW2);
    glRotatef(-90, 1, 0, 0);
    glColor3f(0.04f * rT, 0.50f * gT, 0.05f);
    gluCylinder(q, scale * 0.4f, 0.f, scale * 1.5f, 8, 1);
    glPopMatrix();

    gluDeleteQuadric(q);
    glEnable(GL_LIGHTING); glEnable(GL_TEXTURE_2D);
}

// =====================================================================
// FLOWER - ورود تتحرك بالهواء
// =====================================================================
void drawFlower(float fx, float fy, float fz, float scale,
    float pr, float pg, float pb, int sizeVariant = 1) {
    glDisable(GL_TEXTURE_2D); glDisable(GL_LIGHTING);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float szMul = (sizeVariant == 0) ? 0.35f : (sizeVariant == 2) ? 0.90f : 0.60f;
    float sc = scale * szMul;

    float windSway = sin(orbitAngle * 1.8f + fx * 0.08f + fz * 0.06f) * sc * 0.4f;
    float windSway2 = sin(orbitAngle * 1.3f + fx * 0.05f + fz * 0.09f) * sc * 0.3f;

    float stemTopX = fx + windSway, stemTopZ = fz + windSway2;
    float stemTopY = fy + sc * 4.2f;
    glColor4f(0.12f, 0.52f, 0.09f, 0.9f); glLineWidth(1.8f);
    glBegin(GL_LINE_STRIP);
    glVertex3f(fx, fy, fz);
    glVertex3f(fx + windSway * 0.4f, fy + sc * 2.f, fz + windSway2 * 0.4f);
    glVertex3f(stemTopX, stemTopY, stemTopZ);
    glEnd(); glLineWidth(1.f);

    int numPetals = 5 + (sizeVariant == 2 ? 1 : 0);
    float petalR = sc * 1.6f;

    for (int p = 0; p < numPetals; p++) {
        float pa = p * 2.f * M_PI / numPetals;
        float petalSway = sin(orbitAngle * 2.2f + pa * 3.f + fx * 0.09f) * sc * 0.15f;
        float pcx = stemTopX + cos(pa) * petalR + petalSway;
        float pcz = stemTopZ + sin(pa) * petalR + petalSway;
        float pcy = stemTopY + abs(petalSway) * 0.3f;

        glBegin(GL_TRIANGLE_FAN);
        glColor4f(pr, pg, pb, 0.92f); glVertex3f(pcx, pcy, pcz);
        for (int j = 0; j <= 10; j++) {
            float ja = j * 2.f * M_PI / 10;
            float pSz = petalR * 0.55f;
            glColor4f(min(1.f, pr * 1.2f), min(1.f, pg * 1.15f), min(1.f, pb * 1.1f), 0.55f);
            glVertex3f(pcx + cos(ja) * pSz, pcy + sin(ja) * pSz * 0.20f, pcz + sin(ja) * pSz);
        }
        glEnd();
    }

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 0.90f, 0.05f, 1.0f); glVertex3f(stemTopX, stemTopY + 0.2f, stemTopZ);
    for (int j = 0; j <= 10; j++) {
        float ja = j * 2.f * M_PI / 10;
        glVertex3f(stemTopX + cos(ja) * petalR * 0.22f, stemTopY, stemTopZ + sin(ja) * petalR * 0.22f);
    }
    glEnd();

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING); glEnable(GL_TEXTURE_2D);
}

void drawGrassBlade(float gx, float gy, float gz, float height, float lean, float leanDir, float gr, float gg, float gb) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glColor3f(gr, gg, gb); glLineWidth(1.1f);
    glBegin(GL_LINE_STRIP);
    glVertex3f(gx, gy, gz);
    float mx = gx + cos(leanDir) * lean * 0.5f, mz = gz + sin(leanDir) * lean * 0.5f;
    glColor3f(gr * 1.1f, gg * 1.15f, gb * 0.9f);
    glVertex3f(mx, gy + height * 0.6f, mz);
    float tx = gx + cos(leanDir) * lean, tz2 = gz + sin(leanDir) * lean;
    glColor3f(gr * 1.2f, gg * 1.3f, gb * 0.7f);
    glVertex3f(tx, gy + height, tz2);
    glEnd();
    glLineWidth(1.0f); glEnable(GL_LIGHTING); glEnable(GL_TEXTURE_2D);
}

void drawGrassPatch(float cx, float cz, float radius, float density, float eDay) {
    float baseY = -4.9f;
    // ضمان حد أدنى للسطوع حتى بالليل
    float brightness = 0.30f + 0.70f * eDay;
    srand((int)(cx * 13.7f + cz * 7.3f) & 0xFFFF);
    int count = (int)(density * radius * 0.8f);
    for (int i = 0; i < count; i++) {
        float angle = (rand() % 360) * M_PI / 180.f;
        float dist = (rand() % 100) / 100.f * radius;
        float gx = cx + cos(angle) * dist, gz = cz + sin(angle) * dist;
        float height = 2.5f + (rand() % 40) / 10.f;
        float lean = (rand() % 20) / 10.f;
        float windAngle = M_PI * 0.5f;
        float windStrength = sin(orbitAngle * 1.5f + gx * 0.05f) * 1.2f;
        lean += windStrength;
        float leanDir = windAngle + windStrength * 0.1f;

        int cv = rand() % 5;
        float gr, gg, gb;
        if (cv == 0) { gr = 0.07f; gg = 0.42f * brightness; gb = 0.07f; }
        else if (cv == 1) { gr = 0.10f; gg = 0.50f * brightness; gb = 0.09f; }
        else if (cv == 2) { gr = 0.05f; gg = 0.36f * brightness; gb = 0.05f; }
        else if (cv == 3) { gr = 0.15f; gg = 0.55f * brightness; gb = 0.10f; }
        else { gr = 0.08f; gg = 0.46f * brightness; gb = 0.07f; }
        drawGrassBlade(gx, baseY, gz, height, lean, leanDir, gr, gg, gb);
    }
}

// =====================================================================
// RIVER
// =====================================================================
void drawRiver(float camX, float camZ) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    float riverX = -180.f;
    float riverLen = 2000.f;
    float riverW = 45.f;
    int segments = 120;
    float flowOffset = orbitAngle * 1.5f;

    for (int layer = 0; layer < 4; layer++) {
        float layerY = -4.5f + layer * 0.03f;
        float layerW = riverW * (1.f - layer * 0.12f);
        float speedMul = 0.8f + layer * 0.4f;
        float layerAlpha = 0.75f - layer * 0.12f;

        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segments; i++) {
            float t = (float)i / segments;
            float z = -riverLen * 0.5f + t * riverLen;
            float xOff = 18.f * sin(t * M_PI * 2.2f + 0.4f) + 8.f * sin(t * 5.3f + 0.7f);

            float wave1 = 3.f * sin(t * 15.f + flowOffset * speedMul);
            float wave2 = 1.8f * sin(t * 23.f + flowOffset * speedMul * 1.3f + 0.5f);
            float wave3 = 0.9f * sin(t * 37.f + flowOffset * speedMul * 0.7f + 1.1f);
            float wave = wave1 + wave2 + wave3;

            float depthFactor = 0.3f + 0.7f * sin(t * M_PI);
            float wR, wG, wB;
            if (layer == 0) { wR = 0.02f; wG = 0.12f; wB = 0.55f; }
            else if (layer == 1) { wR = 0.05f; wG = 0.22f; wB = 0.72f; }
            else if (layer == 2) { wR = 0.08f; wG = 0.35f; wB = 0.82f; }
            else { wR = 0.15f; wG = 0.48f; wB = 0.88f; }

            glColor4f(wR * depthFactor, wG * depthFactor, wB, layerAlpha);
            glVertex3f(riverX + xOff - layerW * 0.5f + wave, layerY, z);
            glVertex3f(riverX + xOff + layerW * 0.5f - wave, layerY, z);
        }
        glEnd();
    }

    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int wl = 0; wl < 3; wl++) {
        float wSpeed = 1.0f + wl * 0.5f;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segments * 2; i++) {
            float t = (float)i / (segments * 2);
            float z = -riverLen * 0.5f + t * riverLen;
            float xOff = 18.f * sin(t * M_PI * 2.2f + 0.4f) + 8.f * sin(t * 5.3f + 0.7f);
            float glint = sin(t * 28.f + flowOffset * wSpeed + wl * 1.1f) * sin(t * 11.f + flowOffset * wSpeed * 0.6f);
            float alpha = max(0.f, glint) * 0.5f;
            glColor4f(0.80f, 0.92f, 1.0f, alpha);
            glVertex3f(riverX + xOff - riverW * 0.08f - wl * 4.f, -4.35f, z);
            glVertex3f(riverX + xOff + riverW * 0.08f + wl * 4.f, -4.35f, z);
        }
        glEnd();
    }

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int side = -1; side <= 1; side += 2) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segments; i++) {
            float t = (float)i / segments;
            float z = -riverLen * 0.5f + t * riverLen;
            float xOff = 18.f * sin(t * M_PI * 2.2f + 0.4f) + 8.f * sin(t * 5.3f + 0.7f);
            float edge = side * riverW * 0.5f;
            float bankW = 14.f;
            glColor4f(0.52f, 0.44f, 0.26f, 0.90f);
            glVertex3f(riverX + xOff + edge, -4.9f, z);
            glColor4f(0.38f, 0.32f, 0.16f, 0.0f);
            glVertex3f(riverX + xOff + edge + side * bankW, -4.9f, z);
        }
        glEnd();
    }

    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_LIGHTING); glEnable(GL_TEXTURE_2D);
}

// =====================================================================
// EARTH GROUND
// =====================================================================
void drawEarthGround(float eDay) {
    return; // Scene removed
    glDisable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);

    // حد أدنى للسطوع حتى الليل يظهر بيه الأرض
    float minBright = 0.20f;
    float gr = minBright * 0.09f + (1.f - minBright) * (0.09f + 0.05f * eDay);
    float gg = minBright * 0.34f + (1.f - minBright) * (0.34f + 0.18f * eDay);
    float gb = minBright * 0.08f + (1.f - minBright) * (0.08f + 0.04f * eDay);
    gr = 0.09f + 0.05f * eDay;
    gg = 0.34f + 0.18f * eDay;
    gb = 0.08f + 0.04f * eDay;

    const int GW = 32, TILE = 80;
    int offTileX = (int)floor(insideCamX / TILE), offTileZ = (int)floor(insideCamZ / TILE);
    float baseX = offTileX * TILE - (GW / 2) * TILE, baseZ = offTileZ * TILE - (GW / 2) * TILE;
    glNormal3f(0, 1, 0);
    glColor3f(gr, gg, gb);
    glBegin(GL_QUADS);
    glVertex3f(baseX, -5.f, baseZ);
    glVertex3f(baseX + GW * TILE, -5.f, baseZ);
    glVertex3f(baseX + GW * TILE, -5.f, baseZ + GW * TILE);
    glVertex3f(baseX, -5.f, baseZ + GW * TILE);
    glEnd();

    float grassGridStep = 45.f;
    float grassViewRange = 700.f;
    int grassGridW = (int)(grassViewRange * 2 / grassGridStep);

    for (int gxi = 0; gxi < grassGridW; gxi++) {
        for (int gzi = 0; gzi < grassGridW; gzi++) {
            float gcx = insideCamX - grassViewRange + gxi * grassGridStep;
            float gcz = insideCamZ - grassViewRange + gzi * grassGridStep;
            gcx += (((int)(gcx * 7.f + gcz * 3.f)) % 22) - 11.f;
            gcz += (((int)(gcx * 5.f + gcz * 11.f)) % 22) - 11.f;
            if (isNearRiver(gcx, gcz)) continue;
            drawGrassPatch(gcx, gcz, 28.f, 3.0f, eDay);
        }
    }

    glDisable(GL_LIGHTING); glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    srand(42);
    for (int g2 = 0; g2 < 80; g2++) {
        float gx = (rand() % 2800 - 1400);
        float gz = (rand() % 2800 - 1400);
        if (isNearRiver(gx, gz)) continue;
        float gsz = 20.f + rand() % 40;
        // حد أدنى للسطوع للعشب
        float grassAlpha = 0.07f + 0.28f * eDay;
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(0.09f, 0.38f + (rand() % 15) / 100.f, 0.08f, grassAlpha);
        glVertex3f(gx, -4.9f, gz);
        for (int j = 0; j <= 12; j++) {
            float a = j * 2.f * M_PI / 12;
            glColor4f(0.05f, 0.24f, 0.05f, 0.0f);
            glVertex3f(gx + cos(a) * gsz, -4.9f, gz + sin(a) * gsz);
        }
        glEnd();
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);

    drawRiver(insideCamX, insideCamZ);

    // الأشجار - سطوع بحد أدنى
    float tdm = 0.35f + 0.65f * eDay;
    struct TP { float x, z, sc, rt, gt; };
    TP trees[] = {
        {-350.f, -200.f, 5.5f, 1.f,  1.f  }, {-420.f,  120.f, 4.8f, 0.95f,1.05f},
        {-550.f, -320.f, 6.2f, 1.f,  0.95f}, { 300.f, -350.f, 5.f,  1.f,  1.f  },
        { 450.f,  200.f, 5.8f, 0.9f, 1.1f }, {-600.f,  350.f, 4.5f, 1.f,  1.f  },
        {-700.f, -120.f, 6.f,  1.f,  1.f  }, { 150.f, -500.f, 5.2f, 0.95f,1.f  },
        {-100.f,  500.f, 4.9f, 1.f,  1.05f}, {-500.f, -550.f, 5.5f, 1.f,  1.f  },
        { 600.f,  420.f, 5.f,  1.f,  0.95f}, {-280.f, -700.f, 4.7f, 1.f,  1.f  },
        { 700.f, -250.f, 5.8f, 1.f,  1.f  }, {-750.f,  -50.f, 5.3f, 1.f,  1.05f},
        { 500.f, -600.f, 6.f,  0.95f,1.f  }, {-650.f,  600.f, 5.5f, 1.f,  1.f  },
        {  50.f,  700.f, 7.f,  1.f,  0.9f }, { 800.f,  100.f, 6.5f, 1.f,  0.95f},
        {-800.f, -400.f, 7.2f, 0.95f,0.9f }, { 350.f,  600.f, 5.f,  1.f,  1.f  },
    };
    for (auto& tr : trees) {
        if (isNearRiver(tr.x, tr.z)) continue;
        drawTree(tr.x, -5.f, tr.z, tr.sc, tr.rt * tdm, tr.gt * tdm);
    }

    // الورود - سطوع بحد أدنى
    float fdm = 0.25f + 0.75f * eDay;
    struct FlowerPatch {
        float cx, cz; int count; float r, g, b, spread;
    };
    FlowerPatch patches[] = {
        {  80.f, -80.f,  55, 1.0f, 0.08f, 0.08f, 75.f },
        { 200.f,  150.f, 50, 0.15f,0.3f,  1.0f,  70.f },
        { -50.f,  200.f, 48, 1.0f, 0.88f, 0.05f, 65.f },
        { 150.f, -200.f, 60, 1.0f, 1.0f,  0.95f, 80.f },
        { -50.f, -150.f, 65, 0.65f,0.15f, 0.95f, 90.f },
        {-300.f,  180.f, 48, 1.0f, 0.4f,  0.65f, 70.f },
        { 350.f, -100.f, 42, 1.0f, 0.55f, 0.05f, 60.f },
        { 220.f, -320.f, 52, 0.9f, 0.5f,  0.7f,  72.f },
        {-200.f,  350.f, 48, 0.85f,0.05f, 0.2f,  68.f },
        { 400.f,  380.f, 42, 0.1f, 0.85f, 0.85f, 62.f },
        {-300.f, -200.f, 48, 0.95f,0.1f,  0.75f, 70.f },
        { 250.f,  450.f, 52, 1.0f, 0.7f,  0.75f, 75.f },
        {-100.f,  100.f, 60, 1.0f, 0.75f, 0.1f,  85.f },
        { 500.f,  100.f, 42, 0.5f, 0.05f, 0.9f,  62.f },
        {-500.f,  100.f, 40, 0.8f, 0.3f,  0.6f,  68.f },
        {-110.f,  -50.f, 50, 1.0f, 0.95f, 0.5f,  58.f },
        { 600.f, -300.f, 35, 1.0f, 0.15f, 0.15f, 64.f },
        {-600.f,  200.f, 38, 0.2f, 0.4f,  1.0f,  62.f },
        {-300.f, -400.f, 42, 0.9f, 0.3f,  0.8f,  65.f },
        { 500.f,  400.f, 38, 0.3f, 0.9f,  0.4f,  58.f },
    };
    srand(99);
    for (auto& patch : patches) {
        if (isNearRiver(patch.cx, patch.cz)) continue;
        for (int fi = 0; fi < patch.count; fi++) {
            float angle = (rand() % 360) * M_PI / 180.f;
            float dist2 = (rand() % (int)(patch.spread * 100)) / 100.f;
            float fx2 = patch.cx + cos(angle) * dist2;
            float fz2 = patch.cz + sin(angle) * dist2;
            if (isNearRiver(fx2, fz2)) continue;
            float rv = max(0.f, min(1.f, patch.r + (rand() % 20 - 10) / 100.f));
            float gv = max(0.f, min(1.f, patch.g + (rand() % 20 - 10) / 100.f));
            float bv = max(0.f, min(1.f, patch.b + (rand() % 20 - 10) / 100.f));
            float sc = 0.8f + (rand() % 35) / 100.f;
            int sizeV = rand() % 10;
            int sizeVariant = (sizeV < 4) ? 0 : (sizeV < 8) ? 1 : 2;
            drawFlower(fx2, -5.f, fz2, sc, rv * fdm, gv * fdm, bv * fdm, sizeVariant);
        }
    }
    srand(1234);
    for (int fi = 0; fi < 280; fi++) {
        float fx2 = (rand() % 2400 - 1200);
        float fz2 = (rand() % 2400 - 1200);
        if (isNearRiver(fx2, fz2)) continue;
        float rv = (rand() % 100) / 100.f;
        float gv = (rand() % 55) / 100.f;
        float bv = (rand() % 100) / 100.f;
        float sc = 0.7f + (rand() % 40) / 100.f;
        int sizeV = rand() % 10;
        int sizeVariant = (sizeV < 5) ? 0 : (sizeV < 9) ? 1 : 2;
        drawFlower(fx2, -5.f, fz2, sc, rv * fdm, gv * fdm, bv * fdm, sizeVariant);
    }

    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawWindCloud(float cx, float cy, float cz, float scale, float alpha, float tintR, float tintG, float tintB) {
    GLUquadric* q = gluNewQuadric();
    glColor4f(0.60f * tintR, 0.62f * tintG, 0.70f * tintB, alpha * 0.20f);
    glPushMatrix(); glTranslatef(cx, cy - scale * 0.28f, cz); glScalef(scale * 2.3f, scale * 0.08f, scale * 1.5f); gluSphere(q, 1.f, 10, 5); glPopMatrix();
    glColor4f(0.92f * tintR, 0.94f * tintG, 0.98f * tintB, alpha * 0.92f);
    glPushMatrix(); glTranslatef(cx, cy, cz); glScalef(scale * 2.2f, scale * 0.38f, scale * 1.5f); gluSphere(q, 1.f, 12, 7); glPopMatrix();
    glColor4f(0.88f * tintR, 0.90f * tintG, 0.95f * tintB, alpha);
    glPushMatrix(); glTranslatef(cx - scale * 1.1f, cy + scale * 0.20f, cz + scale * 0.1f); glScalef(scale * 0.88f, scale * 0.70f, scale * 0.90f); gluSphere(q, 1.f, 10, 7); glPopMatrix();
    glColor4f(0.86f * tintR, 0.88f * tintG, 0.93f * tintB, alpha * 0.95f);
    glPushMatrix(); glTranslatef(cx + scale * 1.05f, cy + scale * 0.14f, cz - scale * 0.15f); glScalef(scale * 0.82f, scale * 0.65f, scale * 0.84f); gluSphere(q, 1.f, 10, 7); glPopMatrix();
    glColor4f(1.00f * tintR, 1.00f * tintG, 1.00f * tintB, alpha);
    glPushMatrix(); glTranslatef(cx + scale * 0.15f, cy + scale * 0.72f, cz + scale * 0.05f); glScalef(scale * 1.00f, scale * 1.10f, scale * 1.00f); gluSphere(q, 1.f, 12, 8); glPopMatrix();
    glColor4f(0.95f * tintR, 0.96f * tintG, 0.99f * tintB, alpha * 0.90f);
    glPushMatrix(); glTranslatef(cx - scale * 0.65f, cy + scale * 0.60f, cz + scale * 0.2f); glScalef(scale * 0.75f, scale * 0.80f, scale * 0.72f); gluSphere(q, 1.f, 10, 7); glPopMatrix();
    glColor4f(0.92f * tintR, 0.94f * tintG, 0.97f * tintB, alpha * 0.88f);
    glPushMatrix(); glTranslatef(cx + scale * 0.88f, cy + scale * 0.52f, cz - scale * 0.1f); glScalef(scale * 0.68f, scale * 0.70f, scale * 0.65f); gluSphere(q, 1.f, 10, 7); glPopMatrix();
    glColor4f(1.00f, 1.00f, 1.00f, alpha * 0.78f);
    glPushMatrix(); glTranslatef(cx + scale * 0.10f, cy + scale * 1.42f, cz); glScalef(scale * 0.52f, scale * 0.58f, scale * 0.52f); gluSphere(q, 1.f, 8, 6); glPopMatrix();
    gluDeleteQuadric(q);
}

void drawEarthAtmosphericFX_Enhanced(float eDay) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glDepthMask(GL_FALSE);

    float sunriseGlow = max(0.f, 1.0f - fabs(eDay - 0.25f) * 10.f);
    float sunsetGlow = max(0.f, 1.0f - fabs(eDay - 0.75f) * 10.f);
    float horizonGlow = sunriseGlow + sunsetGlow;

    if (horizonGlow > 0.01f) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        float hG = 0.38f + sunsetGlow * 0.18f;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 64; i++) {
            float a = i * 2.f * M_PI / 64; float r = 950.f;
            glColor4f(1.f, hG * 0.6f, 0.02f, 0.0f);
            glVertex3f(insideCamX + cos(a) * r, 220.f, insideCamZ + sin(a) * r);
            glColor4f(1.f, hG, 0.04f, horizonGlow * 0.50f);
            glVertex3f(insideCamX + cos(a) * r, -5.f, insideCamZ + sin(a) * r);
        }
        glEnd();
    }

    float windSpeed = 22.f;
    float windOffset = fmod(orbitAngle * windSpeed, 1000.f);

    float cAlpha = min(0.75f, 0.52f * eDay + 0.08f);
    float tintFactor = 0.25f + 0.75f * eDay;
    float tintR = 1.0f, tintG = tintFactor * (1.0f - horizonGlow * 0.30f), tintB = tintFactor * (1.0f - horizonGlow * 0.55f);

    if (eDay < 0.12f || eDay > 0.88f) {
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING); return;
    }

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    struct CloudDef { float bx, bz, y, sc; };
    CloudDef cds[] = {
        {-300,-100,105,28},{-100,50,112,22},{200,-200,108,32},
        {400,100,115,19},{-500,300,102,25},{600,-300,120,30},
        {-700,-400,110,24},{800,200,118,20},{-200,400,106,26},
        {350,-450,114,21},{-600,80,116,18},{100,500,109,29},
        {-400,-500,107,23},{700,350,111,27},{-150,-600,113,20},
        {500,-150,108,24},{-800,150,104,31},{250,450,117,22},
    };

    for (auto& cd : cds) {
        float cx2 = cd.bx;
        float cz2 = fmod(cd.bz + windOffset + 1500.f, 3000.f) - 1500.f;
        float cy2 = cd.y + 6.f * sin(orbitAngle * 0.12f + cd.bz * 0.008f);
        drawWindCloud(insideCamX + cx2, cy2, insideCamZ + cz2,
            cd.sc, cAlpha, tintR, tintG, tintB);
    }

    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

// =====================================================================
// MERCURY TERRAIN
// =====================================================================
void drawMercuryTerrain() {
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
    glBindTexture(GL_TEXTURE_2D, texMercSurf);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glColor3f(1.f, 1.f, 1.f);
    glNormal3f(0, 1, 0);
    float half = 1500.f;
    float cx = insideCamX, cz = insideCamZ;

    // Using world coordinates for texture mapping to prevent the texture from sliding with the camera.
    // texScale = 1.0f / 3000.0f ensures it's 1 photo spread across the entire 3000x3000 surface area.
    float texScale = 1.0f / 3000.0f;

    glBegin(GL_QUADS);
    glTexCoord2f((cx - half) * texScale, (cz - half) * texScale); glVertex3f(cx - half, -5.f, cz - half);
    glTexCoord2f((cx + half) * texScale, (cz - half) * texScale); glVertex3f(cx + half, -5.f, cz - half);
    glTexCoord2f((cx + half) * texScale, (cz + half) * texScale); glVertex3f(cx + half, -5.f, cz + half);
    glTexCoord2f((cx - half) * texScale, (cz + half) * texScale); glVertex3f(cx - half, -5.f, cz + half);
    glEnd();
}

void drawGasGiantInterior(int pi) {
    struct BandDef { float r, g, b, a, y1, y2; float speedMul; };
    vector<BandDef> bands;
    if (pi == 5) {
        bands = { {0.72f,0.52f,0.32f,0.65f,-500,-300,0.8f},{0.95f,0.80f,0.58f,0.72f,-300,-150,1.2f},
               {0.55f,0.38f,0.20f,0.68f,-150,-50,0.6f},{0.88f,0.75f,0.55f,0.75f,-50,50,1.0f},
               {0.62f,0.42f,0.22f,0.68f,50,150,1.4f},{0.92f,0.80f,0.60f,0.72f,150,260,0.5f},
               {0.55f,0.35f,0.18f,0.65f,260,370,1.1f},{0.80f,0.65f,0.45f,0.70f,370,500,0.9f} };
    }
    else if (pi == 6) {
        bands = { {0.88f,0.78f,0.48f,0.70f,-500,-300,0.7f},{0.95f,0.88f,0.62f,0.68f,-300,-150,1.1f},
               {0.78f,0.66f,0.36f,0.65f,-150,50,0.9f},{0.95f,0.85f,0.58f,0.72f,50,200,1.3f},
               {0.72f,0.62f,0.35f,0.68f,200,350,0.6f},{0.85f,0.76f,0.50f,0.65f,350,500,1.0f} };
    }
    else if (pi == 7) {
        bands = { {0.12f,0.62f,0.72f,0.70f,-500,-250,0.5f},{0.18f,0.72f,0.82f,0.75f,-250,0,0.8f},
               {0.22f,0.78f,0.85f,0.78f,0,250,1.0f},{0.10f,0.58f,0.72f,0.70f,250,500,0.7f} };
    }
    else if (pi == 8) {
        bands = { {0.03f,0.08f,0.50f,0.72f,-500,-250,1.2f},{0.06f,0.14f,0.68f,0.78f,-250,0,0.9f},
               {0.08f,0.18f,0.75f,0.80f,0,250,1.5f},{0.04f,0.10f,0.60f,0.72f,250,400,0.7f},
               {0.02f,0.06f,0.50f,0.65f,400,500,1.1f} };
    }
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    {
        float bgR, bgG, bgB;
        if (pi == 5) { bgR = 0.55f; bgG = 0.38f; bgB = 0.20f; }
        else if (pi == 6) { bgR = 0.65f; bgG = 0.55f; bgB = 0.30f; }
        else if (pi == 7) { bgR = 0.08f; bgG = 0.45f; bgB = 0.55f; }
        else { bgR = 0.03f; bgG = 0.06f; bgB = 0.35f; }
        GLUquadric* bgq = gluNewQuadric();
        glPushMatrix(); glTranslatef(insideCamX, 0.f, insideCamZ);
        glColor4f(bgR, bgG, bgB, 1.0f); gluSphere(bgq, 1050.f, 32, 32);
        glPopMatrix(); gluDeleteQuadric(bgq);
    }
    GLUquadric* gq = gluNewQuadric(); gluQuadricNormals(gq, GLU_SMOOTH);
    {
        float baseR, baseG, baseB;
        if (pi == 5) { baseR = 0.75f; baseG = 0.55f; baseB = 0.32f; }
        else if (pi == 6) { baseR = 0.88f; baseG = 0.78f; baseB = 0.48f; }
        else if (pi == 7) { baseR = 0.15f; baseG = 0.65f; baseB = 0.75f; }
        else { baseR = 0.04f; baseG = 0.10f; baseB = 0.55f; }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (int shell = 0; shell < 6; shell++) {
            float shellR = 600.f + shell * 120.f;
            float shellPulse = 1.0f + 0.02f * sin(orbitAngle * (0.3f + shell * 0.15f) + shell * 1.7f);
            float shellAlpha = 0.28f - shell * 0.03f;
            float cShift = 0.06f * sin(orbitAngle * 0.25f + shell * 0.9f);
            glPushMatrix(); glTranslatef(insideCamX, 0.0f, insideCamZ);
            glRotatef(orbitAngle * (1.5f + shell * 0.8f) * (shell % 2 ? 1.f : -1.f), 0.2f, 1.0f, 0.1f);
            glColor4f(baseR + cShift, baseG + cShift * 0.5f, baseB - cShift * 0.3f, shellAlpha * shellPulse);
            gluSphere(gq, shellR * shellPulse, 48, 48); glPopMatrix();
        }
    }
    gluDeleteQuadric(gq);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int bi = 0; bi < (int)bands.size(); bi++) {
        auto& b = bands[bi];
        float scroll = orbitAngle * 0.12f * b.speedMul;
        float turbMult = (pi == 5) ? 1.5f : (pi == 8 ? 1.3f : 0.9f);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 120; i++) {
            float a = i * 2.f * M_PI / 120.f + scroll;
            float turb1 = sin(a * 5 + orbitAngle * 0.35f + bi * 1.3f) * 60.f * turbMult;
            float turb2 = sin(a * 8 + orbitAngle * 0.55f + bi * 0.7f) * 25.f * turbMult;
            float turb3 = sin(a * 13 + orbitAngle * 0.18f + bi * 2.1f) * 15.f * turbMult;
            float rr = 980.f + turb1 + turb2 + turb3;
            float cvar = 0.05f * sin(a * 6 + orbitAngle * 0.2f);
            glColor4f(b.r + cvar, b.g + cvar * 0.5f, b.b - cvar * 0.3f, b.a);
            glVertex3f(insideCamX + cos(a) * rr, b.y1, insideCamZ + sin(a) * rr);
            glVertex3f(insideCamX + cos(a) * rr, b.y2, insideCamZ + sin(a) * rr);
        }
        glEnd();
    }

    if (pi == 5) {
        float stAngle = orbitAngle * 0.6f;
        float spotX = insideCamX + 200.f, spotZ = insideCamZ + 100.f;
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (int arm = 0; arm < 5; arm++) {
            float armA = arm * 72.f * M_PI / 180.f + stAngle;
            glBegin(GL_TRIANGLE_STRIP);
            for (int s = 0; s <= 20; s++) {
                float t = (float)s / 20.f, spiral = armA + t * 4.f * M_PI;
                float sr = 20.f + t * 110.f, sw = 8.f * (1.f - t * 0.5f);
                float sx = spotX + cos(spiral) * sr, sz = spotZ + sin(spiral) * sr;
                float alph = 0.30f * (1.f - t * 0.8f);
                glColor4f(0.92f - t * 0.2f, 0.45f - t * 0.15f, 0.25f - t * 0.1f, alph);
                glVertex3f(sx - sw, 60.f, sz); glVertex3f(sx + sw, 60.f + 2.f, sz);
            }
            glEnd();
        }
    }
    if (pi == 6) {
        float hexY = 320.f, hexR = 150.f + 20.f * sin(orbitAngle * 0.3f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        glColor4f(0.92f, 0.85f, 0.55f, 0.45f);
        for (int h = 0; h < 6; h++) {
            float ha = h * 60.f * M_PI / 180.f + orbitAngle * 0.05f;
            glVertex3f(insideCamX + cos(ha) * hexR, hexY, insideCamZ + sin(ha) * hexR);
        }
        glEnd(); glLineWidth(1.0f);
    }

    for (int cc = 0; cc < 5; cc++) {
        float ca = cc * 72.f * M_PI / 180.f + orbitAngle * 0.03f * (cc % 2 ? 1 : -1);
        float cr = 400.f + cc * 80.f;
        float cx2 = insideCamX + cos(ca) * cr, cz2 = insideCamZ + sin(ca) * cr;
        float colH = 200.f + 60.f * sin(orbitAngle * 0.5f + cc);
        float colW = 35.f + 15.f * sin(orbitAngle * 0.7f + cc * 1.5f);
        float pr, pg, pb;
        if (pi == 5) { pr = 0.85f; pg = 0.65f; pb = 0.40f; }
        else if (pi == 6) { pr = 0.90f; pg = 0.82f; pb = 0.55f; }
        else if (pi == 7) { pr = 0.20f; pg = 0.75f; pb = 0.82f; }
        else { pr = 0.06f; pg = 0.15f; pb = 0.65f; }
        glBegin(GL_QUAD_STRIP);
        for (int s = 0; s <= 10; s++) {
            float t = (float)s / 10.f, sy = -80.f + t * colH;
            float sw = colW * (1.f - t * 0.6f), soff = sin(t * 2.f + orbitAngle * 0.8f) * sw * 0.3f;
            glColor4f(pr, pg, pb, 0.18f * (1.f - t * 0.7f));
            glVertex3f(cx2 - sw + soff, sy, cz2); glVertex3f(cx2 + sw + soff, sy, cz2);
        }
        glEnd();
    }

    float lt = sin(orbitAngle * 17.f) * sin(orbitAngle * 23.f);
    if (lt > 0.92f) {
        float la = (float)(((int)(orbitAngle * 100)) % 360) * M_PI / 180.f;
        float lr = 300.f + 200.f * sin(orbitAngle * 7.f);
        float lx = insideCamX + cos(la) * lr, lz = insideCamZ + sin(la) * lr;
        float ly = -50.f + 200.f * sin(orbitAngle * 11.f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        float fi = (lt - 0.92f) / 0.08f;
        float lr2, lg2, lb2;
        if (pi == 5 || pi == 6) { lr2 = 1.0f; lg2 = 0.9f; lb2 = 0.6f; }
        else { lr2 = 0.6f; lg2 = 0.8f; lb2 = 1.0f; }
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(lr2, lg2, lb2, 0.6f * fi); glVertex3f(lx, ly, lz);
        for (int j = 0; j <= 12; j++) {
            float ja = j * 2.f * M_PI / 12; float jr = 90.f * fi;
            glColor4f(lr2, lg2, lb2, 0.0f);
            glVertex3f(lx + cos(ja) * jr, ly + sin(ja) * jr * 0.5f, lz + sin(ja) * jr);
        }
        glEnd();
    }
    if (pi == 7 || pi == 8) {
        float hr, hg, hb;
        if (pi == 7) { hr = 0.10f; hg = 0.60f; hb = 0.70f; }
        else { hr = 0.03f; hg = 0.08f; hb = 0.50f; }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (int layer = 0; layer < 3; layer++) {
            float lAlpha = 0.12f + layer * 0.04f, lRad = 850.f - layer * 180.f;
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= 60; i++) {
                float a = i * 2.f * M_PI / 60.f + orbitAngle * 0.02f * (layer + 1);
                glColor4f(hr, hg, hb, lAlpha);
                glVertex3f(insideCamX + cos(a) * lRad, -200.f + layer * 50.f, insideCamZ + sin(a) * lRad);
                glColor4f(hr * 1.2f, hg * 1.1f, hb, lAlpha * 0.5f);
                glVertex3f(insideCamX + cos(a) * lRad, 300.f - layer * 30.f, insideCamZ + sin(a) * lRad);
            }
            glEnd();
        }
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawEarthInterior(int pi) {
    return; // Scene removed
    if (pi != 3) return;
    glDisable(GL_TEXTURE_2D); glEnable(GL_BLEND); glDepthMask(GL_FALSE);
    GLUquadric* q = gluNewQuadric(); gluQuadricNormals(q, GLU_SMOOTH);
    float pulse = sin(orbitAngle * 0.8f) * 0.02f, pulse2 = sin(orbitAngle * 1.2f + 1.0f) * 0.015f;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    float icGlow = 0.85f + 0.15f * sin(orbitAngle * 2.0f);
    glPushMatrix(); glTranslatef(insideCamX, -350.0f, insideCamZ);
    glColor4f(1.0f, 0.95f, 0.5f, 0.08f * icGlow); gluSphere(q, 220.0f, 48, 48);
    glColor4f(1.0f, 0.92f, 0.65f, 0.95f * icGlow); gluSphere(q, 120.0f * (1.0f + pulse), 48, 48);
    glColor4f(1.0f, 1.0f, 0.95f, 0.7f); gluSphere(q, 60.0f * (1.0f + pulse * 2.0f), 32, 32);
    glPopMatrix();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPushMatrix(); glTranslatef(insideCamX, -350.0f, insideCamZ);
    for (int s = 0; s < 3; s++) {
        float sOff = s * 0.7f, swirl = orbitAngle * 0.15f + sOff;
        float ocR = 200.0f + s * 30.0f + sin(swirl) * 8.0f, alpha = 0.35f - s * 0.08f;
        float rr = 1.0f - s * 0.08f, gg = 0.55f - s * 0.1f, bb = 0.1f + s * 0.05f;
        glColor4f(rr, gg, bb, alpha); gluSphere(q, ocR * (1.0f + pulse2), 48, 48);
    }
    glPopMatrix(); gluDeleteQuadric(q); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_TEXTURE_2D);
}

void drawPlanetGround(int pi, GLuint tex) {
    if (pi >= 5) { drawGasGiantInterior(pi); return; }
    if (pi == 3) return;
    if (pi == 4) {
        glDisable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
        glNormal3f(0, 1, 0);
        glColor3f(0.52f, 0.20f, 0.07f);
        glBegin(GL_QUADS);
        glVertex3f(insideCamX - 1500.f, -5.f, insideCamZ - 1500.f);
        glVertex3f(insideCamX + 1500.f, -5.f, insideCamZ - 1500.f);
        glVertex3f(insideCamX + 1500.f, -5.f, insideCamZ + 1500.f);
        glVertex3f(insideCamX - 1500.f, -5.f, insideCamZ + 1500.f);
        glEnd();
        glEnable(GL_TEXTURE_2D);
        return;
    }
    if (pi == 1) { drawMercuryTerrain(); return; }

    glDisable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
    const int GW = 32, TILE = 80;
    int offTileX = (int)floor(insideCamX / TILE), offTileZ = (int)floor(insideCamZ / TILE);
    float baseX = offTileX * TILE - (GW / 2) * TILE, baseZ = offTileZ * TILE - (GW / 2) * TILE;
    float gr, gg, gb; getGroundColor(pi, 0.f, gr, gg, gb);
    glNormal3f(0, 1, 0); glColor3f(gr, gg, gb);
    glBegin(GL_QUADS);
    glVertex3f(baseX, -5.f, baseZ); glVertex3f(baseX + GW * TILE, -5.f, baseZ);
    glVertex3f(baseX + GW * TILE, -5.f, baseZ + GW * TILE); glVertex3f(baseX, -5.f, baseZ + GW * TILE);
    glEnd();
    glEnable(GL_TEXTURE_2D);
}

void drawPlanetAtmosphericFX(int pi, float eDay = 1.0f) {
    if (pi == 3) { drawEarthAtmosphericFX_Enhanced(eDay); return; }
    if (pi == 4) {
        glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND); glDepthMask(GL_FALSE);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (int dd = 0; dd < 3; dd++) {
            float dda = dd * 120.f * M_PI / 180.f + orbitAngle * 0.02f;
            float ddr = 300.f + dd * 100.f;
            float ddx = insideCamX + cos(dda) * ddr, ddz = insideCamZ + sin(dda) * ddr;
            for (int h2 = 0; h2 < 12; h2++) {
                float spiral = h2 * 0.4f + orbitAngle * 0.8f;
                float rr = 15.f - h2 * 0.8f, alpha = 0.12f - h2 * 0.008f;
                glBegin(GL_QUADS);
                glColor4f(0.70f, 0.28f, 0.09f, alpha);
                glVertex3f(ddx + cos(spiral) * rr, h2 * 5.f, ddz + sin(spiral) * rr);
                glVertex3f(ddx + cos(spiral + 0.4f) * rr, h2 * 5.f, ddz + sin(spiral + 0.4f) * rr);
                glColor4f(0.62f, 0.22f, 0.07f, 0.f);
                glVertex3f(ddx + cos(spiral + 0.4f) * (rr - 2), h2 * 5.f + 8.f, ddz + sin(spiral + 0.4f) * (rr - 2));
                glVertex3f(ddx + cos(spiral) * (rr - 2), h2 * 5.f + 8.f, ddz + sin(spiral) * (rr - 2));
                glEnd();
            }
        }
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
        return;
    }
    if (pi == 0) {
        glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
        for (int f = 0; f < 8; f++) {
            float a = f * 45.f * M_PI / 180.f + orbitAngle * 0.4f;
            float r2 = 220.f + 90.f * sin(orbitAngle * 1.5f + f);
            float fx2 = insideCamX + cos(a) * r2, fz2 = insideCamZ + sin(a) * r2;
            float fh = 90.f + 70.f * sin(orbitAngle * 2.f + f * 1.3f);
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(1.0f, 0.8f, 0.1f, 0.55f); glVertex3f(fx2, -5.f, fz2);
            for (int j = 0; j <= 12; j++) {
                float ba = j * 2.f * M_PI / 12; float rr = 35.f + 12.f * sin(ba * 3 + orbitAngle);
                glColor4f(1.f, 0.3f, 0.f, 0.f);
                glVertex3f(fx2 + cos(ba) * rr, fh, fz2 + sin(ba) * rr);
            }
            glEnd();
        }
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
    }
    else if (pi == 2) {
        glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
        for (int c = 0; c < 8; c++) {
            float ca = c * 45.f * M_PI / 180.f + orbitAngle * 0.05f;
            float cr = 220.f + (c % 3) * 90.f;
            float cx2 = insideCamX + cos(ca) * cr, cz2 = insideCamZ + sin(ca) * cr;
            float cy2 = 95.f + 18.f * sin(orbitAngle * 0.3f + c);
            GLUquadric* q = gluNewQuadric();
            glColor4f(0.90f, 0.75f, 0.35f, 0.38f + 0.08f * sin(orbitAngle * 0.5f + c));
            glPushMatrix(); glTranslatef(cx2, cy2, cz2);
            glScalef(35.f, 12.f, 25.f); gluSphere(q, 1.f, 10, 6); glPopMatrix();
            gluDeleteQuadric(q);
        }
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
    }
}

// ===================================================
// EXPLOSION SYSTEM  (Enhanced - Cinematic Edition)
// ===================================================

// ----- Laser Beam State -----
struct LaserBeam {
    float x, y, z;           // planet center
    float life, maxLife;     // countdown
    float radius;            // planet radius for sizing
    bool  active;
};
LaserBeam g_laser = { 0,0,0,0,0,0,false };

void triggerLaser(int planetIdx) {
    PlanetInfo& p = solarSystem[planetIdx];
    g_laser.x = p.currentX;
    g_laser.y = p.currentY;
    g_laser.z = p.currentZ;
    g_laser.radius = p.size;
    g_laser.maxLife = 1.4f;
    g_laser.life    = 1.4f;
    g_laser.active  = true;
}

void drawLaserBeam() {
    if (!g_laser.active || g_laser.life <= 0.f) return;
    float t        = g_laser.life / g_laser.maxLife;  // 1→0
    float alpha    = (t > 0.5f) ? 1.0f : t * 2.f;    // fade out
    float beamTop  = g_laser.y + 1500.f;
    float beamBot  = g_laser.y;
    float r0       = g_laser.radius * 0.12f * t;      // beam radius shrinks

    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    int seg = 32;
    
    // --- رسم أسطوانة شعاع الليزر العمودي ---
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= seg; i++) {
        float a = i * 2.f * M_PI / seg;
        float ca = cos(a), sa = sin(a);
        
        // التوهج الخارجي
        glColor4f(0.3f, 0.6f, 1.0f, alpha * 0.15f);
        glVertex3f(g_laser.x + ca * r0 * 4.0f, beamTop, g_laser.z + sa * r0 * 4.0f);
        glVertex3f(g_laser.x + ca * r0 * 4.0f, beamBot, g_laser.z + sa * r0 * 4.0f);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= seg; i++) {
        float a = i * 2.f * M_PI / seg;
        float ca = cos(a), sa = sin(a);
        
        // القلب الأبيض الساطع
        glColor4f(1.0f, 1.0f, 1.0f, alpha * 0.95f);
        glVertex3f(g_laser.x + ca * r0 * 0.6f, beamTop, g_laser.z + sa * r0 * 0.6f);
        glColor4f(0.7f, 0.9f, 1.0f, alpha * 0.95f);
        glVertex3f(g_laser.x + ca * r0 * 0.6f, beamBot, g_laser.z + sa * r0 * 0.6f);
    }
    glEnd();

    // --- بقعة طاقة متوهجة على سطح الكوكب (بدل الدائرة الصلبة) ---
    float glowPoolRadius = g_laser.radius * 1.5f;
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.8f, 0.9f, 1.0f, alpha * 0.8f); // مركز ساطع
    glVertex3f(g_laser.x, g_laser.y, g_laser.z);
    for (int i = 0; i <= 64; i++) {
        float a = i * 2.f * M_PI / 64;
        glColor4f(0.1f, 0.4f, 1.0f, 0.0f); // أطراف تتلاشى بنعومة
        glVertex3f(g_laser.x + cos(a) * glowPoolRadius, g_laser.y, g_laser.z + sin(a) * glowPoolRadius);
    }
    glEnd();

    // --- موجة صغيرة تتمدد على الأرض نتيجة ضغط الليزر ---
    float spreadingR = g_laser.radius * (1.0f + (1.0f - t) * 3.5f);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 64; i++) {
        float a = i * 2.f * M_PI / 64;
        float ca = cos(a), sa = sin(a);
        glColor4f(0.3f, 0.7f, 1.0f, alpha * 0.4f);
        glVertex3f(g_laser.x + ca * (spreadingR * 0.8f), g_laser.y, g_laser.z + sa * (spreadingR * 0.8f));
        glColor4f(0.1f, 0.3f, 1.0f, 0.0f);
        glVertex3f(g_laser.x + ca * spreadingR, g_laser.y, g_laser.z + sa * spreadingR);
    }
    glEnd();

    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

struct IncomingMeteor {
    float x, y, z, tx, ty, tz, dx, dy, dz;
    float speed, totalDist, travelledDist;
    int targetIdx; bool active;
    float vx[10], vy[10]; int nv;
    float colR, colG, colB, glowR, glowG, glowB;
    static const int TMAX = 40;
    float trx[40], try_[40], trz[40];
    int trHead, trCount;
};
IncomingMeteor inMeteor = { 0 };

// Particle types
enum ParticleType {
    PTYPE_FIRE      = 1,
    PTYPE_SMOKE     = 2,
    PTYPE_SHOCKWAVE = 3,
    PTYPE_DEBRIS    = 4,   // NEW: solid chunk with fire trail
    PTYPE_EMBER     = 5,
    PTYPE_FLASH     = 8
};

// Fire-trail ring buffer per debris particle
#define MAX_TRAIL 30
struct Trail { float x[MAX_TRAIL], y[MAX_TRAIL], z[MAX_TRAIL]; int count, head; };
void trailInit(Trail& t, float px, float py, float pz) {
    t.count = 0; t.head = 0;
    for (int i = 0; i < MAX_TRAIL; i++) { t.x[i] = px; t.y[i] = py; t.z[i] = pz; }
}
void trailPush(Trail& t, float px, float py, float pz) {
    t.x[t.head] = px; t.y[t.head] = py; t.z[t.head] = pz;
    t.head = (t.head + 1) % MAX_TRAIL;
    if (t.count < MAX_TRAIL) t.count++;
}

// Main particle
struct Particle {
    float x, y, z;           // position
    float vx, vy, vz;        // velocity  (physics: pos += vel * dt)
    float life, maxLife, size;
    float r, g, b;
    int   planetIdx, type;
    Trail trail;             // fire trail history
    float spinAngle, pulsePhase;
    bool  trailEnabled;      // debris particles record trail
    int   trailTimer;        // sub-frame counter for trail spawning
};
vector<Particle> explosionParticles;

// Instanced-style debris instance data (position + scale uploaded each frame)
struct DebrisInstance {
    float x, y, z, scale;
    float r, g, b;
    float rotAngle;           // for tumbling
};
vector<DebrisInstance> debrisInstances;  // rebuilt every frame from live PTYPE_DEBRIS

struct Flash { float x, y, z, life, maxSize, r, g, b; bool active; };
Flash explosionFlash = { 0,0,0,0,0,1,1,1,false };

// Expanding shockwave ring on the horizontal plane
struct ShockRing {
    float x, y, z;
    float radius, maxRadius;
    float life, maxLife;
    float r, g, b;
    bool  active;
};
vector<ShockRing> shockRings;

void drawShockRings() {
    if (shockRings.empty()) return;
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    for (auto& ring : shockRings) {
        if (!ring.active || ring.life <= 0.f) continue;
        
        float t = ring.life / ring.maxLife; // 1 -> 0
        float alpha = t * 0.85f;
        float baseR = ring.maxRadius * (1.f - t);
        float thickness = baseR * 0.2f + 10.f;
        
        int segments = 128;
        // Ripple effect for cinematic wavy movement
        float rippleIntensity = baseR * 0.04f;
        float rippleFreq = 10.0f;
        float rippleSpeed = 12.0f;

        // Pass 1: Inner edge to Bright center
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segments; i++) {
            float angle = i * 2.f * (float)M_PI / segments;
            float ca = cos(angle), sa = sin(angle);
            
            float ripple = sin(angle * rippleFreq + ring.life * rippleSpeed) * rippleIntensity;
            float r_center = baseR + ripple;
            float r_inner = r_center - thickness;

            glColor4f(ring.r * 0.4f, ring.g * 0.2f, 0.0f, 0.0f);
            glVertex3f(ring.x + ca * r_inner, ring.y, ring.z + sa * r_inner);
            
            glColor4f(ring.r, ring.g, ring.b, alpha);
            glVertex3f(ring.x + ca * r_center, ring.y, ring.z + sa * r_center);
        }
        glEnd();

        // Pass 2: Bright center to Outer edge
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segments; i++) {
            float angle = i * 2.f * (float)M_PI / segments;
            float ca = cos(angle), sa = sin(angle);
            
            float ripple = sin(angle * rippleFreq + ring.life * rippleSpeed) * rippleIntensity;
            float r_center = baseR + ripple;
            float r_outer = r_center + thickness * 1.8f;

            glColor4f(ring.r, ring.g, ring.b, alpha);
            glVertex3f(ring.x + ca * r_center, ring.y, ring.z + sa * r_center);
            
            glColor4f(ring.r * 0.6f, ring.g * 0.1f, 0.0f, 0.0f);
            glVertex3f(ring.x + ca * r_outer, ring.y, ring.z + sa * r_outer);
        }
        glEnd();
    }

    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void getPlanetColor(int idx, float& r, float& g, float& b) {
    switch (idx) {
    case 0:r = 1.0f; g = 0.8f; b = 0.2f; break; case 1:r = 0.6f; g = 0.6f; b = 0.6f; break;
    case 2:r = 0.9f; g = 0.7f; b = 0.4f; break; case 3:r = 0.2f; g = 0.5f; b = 0.8f; break;
    case 4:r = 0.8f; g = 0.3f; b = 0.2f; break; case 5:r = 0.8f; g = 0.6f; b = 0.4f; break;
    case 6:r = 0.85f; g = 0.7f; b = 0.45f; break; case 7:r = 0.5f; g = 0.8f; b = 0.9f; break;
    case 8:r = 0.2f; g = 0.4f; b = 0.9f; break; default:r = 0.7f; g = 0.7f; b = 0.7f;
    }
}

void drawGodRays(float sunX, float sunY, float sunZ) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    int numRays = 16;
    for (int i = 0; i < numRays; i++) {
        float ang = i * 2.f * M_PI / numRays + orbitAngle * 0.01f;
        float rayLen = 120.f + 40.f * sin(orbitAngle * 0.8f + i * 0.9f);
        float rayW = 8.f + 4.f * sin(orbitAngle * 1.2f + i * 1.5f);
        float alpha = 0.06f + 0.04f * sin(orbitAngle * 0.5f + i * 0.7f);
        float dx = cos(ang) * rayLen, dy = sin(ang * 0.3f) * rayLen * 0.4f, dz = sin(ang) * rayLen;
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 0.95f, 0.75f, alpha);
        glVertex3f(sunX - sin(ang) * rayW, sunY, sunZ + cos(ang) * rayW);
        glVertex3f(sunX + sin(ang) * rayW, sunY, sunZ - cos(ang) * rayW);
        glColor4f(1.0f, 0.85f, 0.50f, 0.0f);
        glVertex3f(sunX + dx, sunY + dy, sunZ + dz);
        glEnd();
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawLensFlare(float sunScreenX, float sunScreenY, float intensity) {
    if (intensity < 0.01f)return;
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    float cx = winW * 0.5f, cy = winH * 0.5f;
    float dx = cx - sunScreenX, dy = cy - sunScreenY;
    struct FlareElem { float posT, sz, r, g, b, a; };
    FlareElem elems[] = {
        {0.0f,40.f,1.0f,0.95f,0.80f,0.20f},{0.2f,15.f,0.8f,0.85f,1.00f,0.12f},
        {0.35f,25.f,1.0f,0.80f,0.50f,0.08f},{0.5f,12.f,0.6f,0.70f,1.00f,0.10f},
        {0.7f,35.f,1.0f,0.90f,0.60f,0.06f},{0.85f,18.f,0.5f,0.80f,1.00f,0.08f},
        {1.0f,50.f,1.0f,0.85f,0.65f,0.04f},
    };
    for (auto& e : elems) {
        float ex = sunScreenX + dx * e.posT, ey = sunScreenY + dy * e.posT;
        float s = e.sz * intensity;
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(e.r, e.g, e.b, e.a * intensity); glVertex2f(ex, ey);
        for (int j = 0; j <= 16; j++) { float a = j * 2.f * M_PI / 16; glColor4f(e.r, e.g, e.b, 0.0f); glVertex2f(ex + cos(a) * s, ey + sin(a) * s); }
        glEnd();
    }
    glBegin(GL_QUADS);
    glColor4f(1, 0.95f, 0.8f, 0.08f * intensity);
    glVertex2f(sunScreenX - 200 * intensity, sunScreenY - 3); glVertex2f(sunScreenX + 200 * intensity, sunScreenY - 3);
    glVertex2f(sunScreenX + 200 * intensity, sunScreenY + 3); glVertex2f(sunScreenX - 200 * intensity, sunScreenY + 3);
    glEnd();
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawPlanetRimGlow(float px, float py, float pz, float radius, int planetIdx) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    GLUquadric* q = gluNewQuadric();
    float gr, gg, gb;
    if (planetIdx == 3) { gr = 0.3f; gg = 0.5f; gb = 0.9f; }
    else if (planetIdx == 2) { gr = 0.8f; gg = 0.6f; gb = 0.2f; }
    else if (planetIdx == 5) { gr = 0.7f; gg = 0.5f; gb = 0.3f; }
    else if (planetIdx == 7) { gr = 0.3f; gg = 0.7f; gb = 0.8f; }
    else if (planetIdx == 8) { gr = 0.15f; gg = 0.25f; gb = 0.75f; }
    else { gr = 0.5f; gg = 0.5f; gb = 0.5f; }
    glPushMatrix(); glTranslatef(px, py, pz);
    glColor4f(gr, gg, gb, 0.08f); gluSphere(q, radius * 1.08f, 24, 24);
    glColor4f(gr, gg, gb, 0.04f); gluSphere(q, radius * 1.18f, 20, 20);
    glPopMatrix(); gluDeleteQuadric(q);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawScreenFlash(float alpha) {
    if (alpha < 0.005f)return;
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glColor4f(1.0f, 0.95f, 0.8f, alpha);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(winW, 0); glVertex2f(winW, winH); glVertex2f(0, winH);
    glEnd();
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix();
}

void renderSmartText(float x, float y, string text, void* font, float r = 1, float g = 1, float b = 1) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glColor3f(0, 0, 0); glRasterPos2f(x + 1, y - 1);
    for (char c : text)glutBitmapCharacter(font, c);
    glColor3f(r, g, b); glRasterPos2f(x, y);
    for (char c : text)glutBitmapCharacter(font, c);
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

GLuint loadTexture(const char* filename) {
    int w, h, c; unsigned char* data = stbi_load(filename, &w, &h, &c, 0);
    if (data) {
        GLuint tid; glGenTextures(1, &tid); glBindTexture(GL_TEXTURE_2D, tid);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        GLenum fmt = (c == 4) ? GL_RGBA : (c == 3 ? GL_RGB : GL_LUMINANCE);
        gluBuild2DMipmaps(GL_TEXTURE_2D, c, w, h, fmt, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data); return tid;
    }
    cout << "Failed to load: " << filename << endl; return 0;
}

void setCamera() {
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    if (selectedPlanet == -1) {
        float cx = camRadius * sin(camPhi) * cos(camTheta);
        float cy = camRadius * cos(camPhi);
        float cz = camRadius * sin(camPhi) * sin(camTheta);
        gluLookAt(cx, cy, cz, 0, 0, 0, 0, 1, 0);
    }
    else {
        PlanetInfo& p = solarSystem[selectedPlanet];
        float orbitRad = p.orbitAngleLocal * (float)M_PI / 180.f;
        float va = orbitRad + 0.8f;
        float cox = cos(va) * (p.size * planetZoom), coz = sin(va) * (p.size * planetZoom);
        gluLookAt(p.currentX + cox, p.size * planetZoom * 0.5f, p.currentZ + coz,
            p.currentX, p.currentY, p.currentZ, 0, 1, 0);
    }
}

void calcPlanetPos(PlanetInfo& p, float& ox, float& oy, float& oz) {
    float rad = p.orbitAngleLocal * (float)M_PI / 180.f;
    float inc = p.inclination * (float)M_PI / 180.f;
    float ex = cos(rad) * p.dist, ez = sin(rad) * (p.dist * (1.f - p.eccen));
    ox = ex; oy = -ez * sin(inc); oz = ez * cos(inc);
}

void drawSaturnRing(float ps) {
    glDisable(GL_LIGHTING); glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texRing);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glColor4f(1, 1, 1, 1);
    float ir = ps * 1.22f, or2 = ps * 2.45f;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 128; i++) {
        float a = i * 2.f * (float)M_PI / 128;
        glTexCoord2f(0, 0.5f); glVertex3f(ir * cos(a), 0, ir * sin(a));
        glTexCoord2f(1, 0.5f); glVertex3f(or2 * cos(a), 0, or2 * sin(a));
    }
    glEnd();
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_LIGHTING);
}

void launchMeteorAt(int planetIdx) {
    if (!inMeteor.active) {
        PlanetInfo& p = solarSystem[planetIdx];
        inMeteor.targetIdx = planetIdx;
        float theta = (rand() % 360) * (float)M_PI / 180.f;
        float phi = (rand() % 60 + 15) * (float)M_PI / 180.f;
        float spawnDist = 800.f + (planetIdx == 0 ? 400.f : 0.f);
        inMeteor.tx = p.currentX; inMeteor.ty = p.currentY; inMeteor.tz = p.currentZ;
        inMeteor.x = p.currentX + spawnDist * sin(phi) * cos(theta);
        inMeteor.y = p.currentY + spawnDist * cos(phi) + 50.f;
        inMeteor.z = p.currentZ + spawnDist * sin(phi) * sin(theta);
        
        float len = sqrt((inMeteor.tx - inMeteor.x) * (inMeteor.tx - inMeteor.x)
            + (inMeteor.ty - inMeteor.y) * (inMeteor.ty - inMeteor.y)
            + (inMeteor.tz - inMeteor.z) * (inMeteor.tz - inMeteor.z));
        inMeteor.dx = (inMeteor.tx - inMeteor.x) / len;
        inMeteor.dy = (inMeteor.ty - inMeteor.y) / len;
        inMeteor.dz = (inMeteor.tz - inMeteor.z) / len;
        
        inMeteor.totalDist = len; inMeteor.travelledDist = 0;
        
        // تسريع حركة النيزك قليلاً لجعل الارتطام يحدث بشكل أسرع
        inMeteor.speed = 6.0f + (planetIdx == 0 ? 3.0f : 0.f); 
        
        inMeteor.active = true;
        srand((int)(p.currentX * 1000));
        inMeteor.nv = 7 + (rand() % 3);
        float sz = p.size * 0.35f;
        for (int i = 0; i < inMeteor.nv; i++) {
            float a = i * 2.f * (float)M_PI / inMeteor.nv;
            float r2 = sz * (0.65f + (rand() % 35) / 100.f);
            inMeteor.vx[i] = cos(a) * r2; inMeteor.vy[i] = sin(a) * r2;
        }
        inMeteor.colR = 0.15f; inMeteor.colG = 0.12f; inMeteor.colB = 0.10f; // لون صخري داكن
        inMeteor.glowR = 1.f; inMeteor.glowG = 0.45f; inMeteor.glowB = 0.1f; // نار حمراء/برتقالية
        inMeteor.trHead = 0; inMeteor.trCount = 0;
        for (int i = 0; i < 40; i++) { inMeteor.trx[i] = inMeteor.x; inMeteor.try_[i] = inMeteor.y; inMeteor.trz[i] = inMeteor.z; }
    }
}

void triggerExplosion(int planetIdx) {
    PlanetInfo& p = solarSystem[planetIdx];
    if (p.exploded) return;
    p.exploded = true; insidePlanet = false;
    if (planetIdx == 0) sunExploded = true;
    screenFlashAlpha = 1.0f;
    
    mciSendStringA("play explodeAudio from 0", nullptr, 0, nullptr);

    triggerLaser(planetIdx);

    for (int sw = 0; sw < 4; sw++) {
        ShockRing ring = {p.currentX, p.currentY, p.currentZ, 0, p.size * (10.f + sw * 6.f), 1.2f + sw * 0.4f, 1.2f + sw * 0.4f, 1.0f, 0.8f - sw * 0.15f, 0.3f + sw * 0.1f, true};
        shockRings.push_back(ring);
    }

    // ---------------------------------------------------------
    // التعديل الثاني والثالث: شظايا صخرية ضخمة وسريعة تتأثر بالجاذبية
    // ---------------------------------------------------------
    for (int i = 0; i < 400; i++) {
        Particle pt;
        pt.x = p.currentX; pt.y = p.currentY; pt.z = p.currentZ;
        float speed = (rand() % 100) / 2.f + 30.0f; // سرعة هائلة
        float theta = (rand() % 360) * (float)M_PI / 180.f, phi = (rand() % 180) * (float)M_PI / 180.f;
        pt.vx = speed * sin(phi) * cos(theta); pt.vy = speed * cos(phi) + 8.0f; pt.vz = speed * sin(phi) * sin(theta);
        pt.maxLife = 3.5f + (rand() % 100) / 25.f; pt.life = pt.maxLife;
        pt.size = p.size * (0.05f + (rand() % 60) / 500.f);
        pt.r = 0.2f; pt.g = 0.18f; pt.b = 0.15f; 
        pt.type = PTYPE_DEBRIS; pt.spinAngle = (float)(rand() % 360); pt.trailTimer = 0;
        trailInit(pt.trail, pt.x, pt.y, pt.z);
        explosionParticles.push_back(pt);
    }

    for (int i = 0; i < 600; i++) {
        Particle pt;
        pt.x = p.currentX + ((rand() % 100) / 50.f - 1.f) * p.size * 0.5f;
        pt.y = p.currentY + ((rand() % 100) / 50.f - 1.f) * p.size * 0.5f;
        pt.z = p.currentZ + ((rand() % 100) / 50.f - 1.f) * p.size * 0.5f;
        float speed = (rand() % 100) / 3.f + 20.0f;
        float theta = (rand() % 360) * (float)M_PI / 180.f, phi = (rand() % 180) * (float)M_PI / 180.f;
        pt.vx = speed * sin(phi) * cos(theta); pt.vy = speed * cos(phi) + 5.0f; pt.vz = speed * sin(phi) * sin(theta);
        pt.maxLife = 1.8f + (rand() % 100) / 20.f; pt.life = pt.maxLife;
        pt.size = p.size * 1.2f; pt.r = 1.0f; pt.g = 1.0f; pt.b = 0.9f;
        pt.type = PTYPE_FIRE;
        explosionParticles.push_back(pt);
    }

    // ---------------------------------------------------------
    // التعديل الرابع: إضافة دخان كثيف وأسود للانفجار
    // ---------------------------------------------------------
    for (int i = 0; i < 350; i++) {
        Particle pt;
        pt.x = p.currentX + ((rand() % 100) / 50.f - 1.f) * p.size * 0.8f;
        pt.y = p.currentY + ((rand() % 100) / 50.f - 1.f) * p.size * 0.8f;
        pt.z = p.currentZ + ((rand() % 100) / 50.f - 1.f) * p.size * 0.8f;
        float speed = (rand() % 100) / 5.f + 10.0f; 
        float theta = (rand() % 360) * (float)M_PI / 180.f, phi = (rand() % 180) * (float)M_PI / 180.f;
        pt.vx = speed * sin(phi) * cos(theta); pt.vy = speed * cos(phi) + 4.0f; pt.vz = speed * sin(phi) * sin(theta);
        pt.maxLife = 6.5f + (rand() % 100) / 20.f; pt.life = pt.maxLife; 
        pt.size = p.size * 1.5f; 
        float gray = 0.05f + (rand() % 25) / 100.f; // ألوان رمادية متفاوتة
        pt.r = gray; pt.g = gray; pt.b = gray;
        pt.type = PTYPE_SMOKE;
        explosionParticles.push_back(pt);
    }
}

void restorePlanet(int idx) {
    if (idx < 0 || idx >= (int)solarSystem.size())return;
    solarSystem[idx].exploded = false;
    if (idx == 0)sunExploded = false;
    explosionParticles.erase(
        std::remove_if(explosionParticles.begin(), explosionParticles.end(),
            [idx](const Particle& pt) {return pt.planetIdx == idx; }),
        explosionParticles.end());
}
void restoreAllPlanets() {
    for (auto& pl : solarSystem)pl.exploded = false;
    sunExploded = false;
    explosionParticles.clear();
    explosionFlash.active = false;
    inMeteor.active = false;
    shockRings.clear();
    g_laser.active = false;
}

void playMusic(int pi) {
    mciSendStringA("close currentAudio", nullptr, 0, nullptr);
    string f = "galaxy.mp3";
    if (pi != -1) {
        switch (pi) {
        case 0:f = "sun.mp3"; break; case 1:f = "mercury.mp3"; break;
        case 2:f = "venus.mp3"; break; case 3:f = "earth.mp3"; break;
        case 4:f = "mars.mp3"; break; case 5:f = "jupiter.mp3"; break;
        case 6:f = "saturn.mp3"; break; case 7:f = "uranus.mp3"; break;
        case 8:f = "neptune.mp3"; break;
        }
    }
    string cmd = "open \"" + f + "\" type mpegvideo alias currentAudio";
    mciSendStringA(cmd.c_str(), nullptr, 0, nullptr);
    mciSendStringA("play currentAudio repeat", nullptr, 0, nullptr);
}

void drawIncomingMeteor() {
    if (!inMeteor.active)return;
    glDisable(GL_TEXTURE_2D); glDisable(GL_LIGHTING);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    GLfloat m[16]; glGetFloatv(GL_MODELVIEW_MATRIX, m);
    if (inMeteor.trCount >= 2) {
        glLineWidth(3.5f);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i < inMeteor.trCount; i++) {
            int idx = (inMeteor.trHead - inMeteor.trCount + i + 80) % 40;
            float tf = (float)i / inMeteor.trCount;
            float rr = inMeteor.glowR * tf + inMeteor.colR * (1 - tf);
            float rg = inMeteor.glowG * tf + inMeteor.colG * (1 - tf);
            float rb = inMeteor.glowB * tf + inMeteor.colB * (1 - tf);
            glColor4f(rr, rg, rb, tf * 0.85f);
            glVertex3f(inMeteor.trx[idx], inMeteor.try_[idx], inMeteor.trz[idx]);
        }
        glColor4f(1, 0.75f, 0.35f, 0.9f);
        glVertex3f(inMeteor.x, inMeteor.y, inMeteor.z);
        glEnd(); glLineWidth(1);
    }
    glTranslatef(inMeteor.x, inMeteor.y, inMeteor.z);
    float angle = (float)(atan2(inMeteor.dz, inMeteor.dx) * 180.0 / M_PI);
    glRotatef(angle, 0, 1, 0);
    glRotatef((float)(asin(inMeteor.dy) * 180.0 / M_PI), 0, 0, 1);
    glRotatef(orbitAngle * 30, 0, 0, 1);
    glColor4f(inMeteor.glowR, inMeteor.glowG, inMeteor.glowB, 0.20f);
    glBegin(GL_TRIANGLE_FAN); glVertex3f(0, 0, 0);
    for (int i = 0; i < inMeteor.nv; i++)glVertex3f(inMeteor.vx[i] * 2.f, inMeteor.vy[i] * 2.f, 0);
    glVertex3f(inMeteor.vx[0] * 2.f, inMeteor.vy[0] * 2.f, 0); glEnd();
    glColor4f(inMeteor.colR, inMeteor.colG, inMeteor.colB, 1.f);
    glBegin(GL_TRIANGLE_FAN); glVertex3f(0, 0, 0);
    for (int i = 0; i < inMeteor.nv; i++)glVertex3f(inMeteor.vx[i], inMeteor.vy[i], 0);
    glVertex3f(inMeteor.vx[0], inMeteor.vy[0], 0); glEnd();
    glColor4f(1.0f, 0.9f, 0.6f, 0.9f);
    glBegin(GL_TRIANGLE_FAN); glVertex3f(0, 0, 0);
    for (int i = 0; i < inMeteor.nv; i++)glVertex3f(inMeteor.vx[i] * 0.25f, inMeteor.vy[i] * 0.25f, 0);
    glVertex3f(inMeteor.vx[0] * 0.25f, inMeteor.vy[0] * 0.25f, 0); glEnd();
    glLoadMatrixf(m);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void initEnvironmentalEffects() {
    g_snowParticles.clear(); g_sandParticles.clear(); g_cloudParticles.clear();
    for (int i = 0; i < 2000; i++) {
        EnvironmentalParticle p;
        p.x = (float)(rand() % 2000 - 1000); p.y = (float)(rand() % 2000 - 1000); p.z = (float)(rand() % 2000 - 1000);
        p.vy = -1.0f - (rand() % 100) / 50.f; p.vx = (rand() % 100 - 50) / 100.f; p.vz = (rand() % 100 - 50) / 100.f;
        p.size = 1.0f + (rand() % 100) / 40.f;
        g_snowParticles.push_back(p);
    }
    for (int i = 0; i < 1500; i++) {
        EnvironmentalParticle p;
        p.x = (float)(rand() % 2000 - 1000); p.y = (float)(rand() % 1000 - 500); p.z = (float)(rand() % 2000 - 1000);
        p.vx = 2.0f + (rand() % 100) / 30.f; p.vy = (rand() % 100 - 50) / 400.f; p.vz = (rand() % 100 - 50) / 400.f;
        p.size = 1.5f + (rand() % 100) / 30.f;
        g_sandParticles.push_back(p);
    }
    for (int i = 0; i < 25; i++) {
        EnvironmentalParticle p;
        p.x = (float)(rand() % 4000 - 2000); p.y = 400.f + (rand() % 300); p.z = (float)(rand() % 4000 - 2000);
        p.vx = 0.2f + (rand() % 100) / 400.f; p.size = 150.f + (rand() % 250); p.life = 0.2f + (rand() % 100) / 400.f;
        g_cloudParticles.push_back(p);
    }
}

void updateAndDrawSnow(float cx, float cy, float cz) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (auto& p : g_snowParticles) {
        p.x += p.vx; p.y += p.vy; p.z += p.vz;
        if (p.y < -1000.f) p.y = 1000.f; if (p.x < -1000.f) p.x = 1000.f; if (p.x > 1000.f) p.x = -1000.f;
        if (p.z < -1000.f) p.z = 1000.f; if (p.z > 1000.f) p.z = -1000.f;
        glPointSize(p.size); glBegin(GL_POINTS); glColor4f(1, 1, 1, 0.7f); glVertex3f(cx + p.x, cy + p.y, cz + p.z); glEnd();
    }
}

void updateAndDrawSand(float cx, float cy, float cz) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (auto& p : g_sandParticles) {
        p.x += p.vx; p.y += p.vy; p.z += p.vz;
        if (p.x > 1000.f) p.x = -1000.f; if (p.y < -500.f) p.y = 500.f; if (p.y > 500.f) p.y = -500.f;
        if (p.z < -1000.f) p.z = 1000.f; if (p.z > 1000.f) p.z = -1000.f;
        glPointSize(p.size); glBegin(GL_POINTS); glColor4f(0.85f, 0.75f, 0.45f, 0.35f); glVertex3f(cx + p.x, cy + p.y, cz + p.z); glEnd();
    }
}

void updateAndDrawClouds(float cx, float cy, float cz) {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    GLUquadric* q = gluNewQuadric();
    for (auto& p : g_cloudParticles) {
        p.x += p.vx; if (p.x > 2000.f) p.x = -2000.f;
        glPushMatrix(); glTranslatef(cx + p.x, cy + p.y, cz + p.z);
        glColor4f(1.0f, 1.0f, 1.0f, p.life); gluSphere(q, p.size, 16, 16); glPopMatrix();
    }
    gluDeleteQuadric(q);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (currentBiome != 0) {
        float cx, cy, cz;
        if (insidePlanet && selectedPlanet != -1) {
            cx = insideCamX; cy = insideCamY; cz = insideCamZ;
            glMatrixMode(GL_MODELVIEW); glLoadIdentity();
            float yr2 = insideCamYaw * (float)M_PI / 180.f, pr2 = insideCamPitch * (float)M_PI / 180.f;
            float lx2 = cos(pr2) * cos(yr2), ly2 = sin(pr2), lz2 = cos(pr2) * sin(yr2);
            gluLookAt(insideCamX, insideCamY, insideCamZ, insideCamX + lx2, insideCamY + ly2, insideCamZ + lz2, 0, 1, 0);
        }
        else {
            if (selectedPlanet == -1) {
                cx = camRadius * cos(camPhi) * sin(camTheta);
                cy = camRadius * sin(camPhi);
                cz = camRadius * cos(camPhi) * cos(camTheta);
            }
            else {
                PlanetInfo& p = solarSystem[selectedPlanet];
                cx = p.currentX + planetZoom * p.size * cos(camPhi) * sin(camTheta);
                cy = p.currentY + planetZoom * p.size * sin(camPhi);
                cz = p.currentZ + planetZoom * p.size * cos(camPhi) * cos(camTheta);
            }
            setCamera();
        }
        glDepthMask(GL_FALSE);
        glPushMatrix();
        glTranslatef(cx, cy, cz);
        GLuint tex = 0;
        if (currentBiome == 1) tex = g_grassSkyboxTex;
        else if (currentBiome == 2) tex = g_snowSkyboxTex;
        else if (currentBiome == 3) tex = g_desertSkyboxTex;
        else if (currentBiome == 4) tex = g_seaSkyboxTex;
        else if (currentBiome == 5) tex = g_venusSkyboxTex;
        else if (currentBiome == 6) tex = g_marsSkyboxTex;
        drawSkybox(5000.0f, tex);
        if (currentBiome == 1) updateAndDrawClouds(0, 0, 0);
        else if (currentBiome == 2) updateAndDrawSnow(0, 0, 0);
        else if (currentBiome == 3) updateAndDrawSand(0, 0, 0);
        glPopMatrix();
        glDepthMask(GL_TRUE);
        glutSwapBuffers();
        return;
    }

    if (insidePlanet && selectedPlanet != -1 && !solarSystem[selectedPlanet].exploded) {
        PlanetInfo& cur = solarSystem[selectedPlanet];
        int pi = selectedPlanet;
        PlanetInsideDesc desc = insideDesc[pi];

        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float yr2 = insideCamYaw * (float)M_PI / 180.f, pr2 = insideCamPitch * (float)M_PI / 180.f;
        float lx2 = cos(pr2) * cos(yr2), ly2 = sin(pr2), lz2 = cos(pr2) * sin(yr2);
        gluLookAt(insideCamX, insideCamY, insideCamZ, insideCamX + lx2, insideCamY + ly2, insideCamZ + lz2, 0, 1, 0);

        {
            GLfloat mBg[16]; glGetFloatv(GL_MODELVIEW_MATRIX, mBg);
            glTranslatef(insideCamX, insideCamY, insideCamZ);
            drawGradientSky(desc.skyTopR, desc.skyTopG, desc.skyTopB, desc.skyHorR, desc.skyHorG, desc.skyHorB);
            glLoadMatrixf(mBg);
        }

        float starVisibility = (desc.hasStars) ? 1.0f : 0.0f;
        if (starVisibility > 0.01f)drawStars(starVisibility, insideCamX, insideCamY, insideCamZ);
        if (desc.sunSize > 0.5f) { drawSunInSky(desc.sunR, desc.sunG, desc.sunB, desc.sunSize); }

        if (pi == 6) { GLfloat mR[16]; glGetFloatv(GL_MODELVIEW_MATRIX, mR); drawSaturnRingsInSky(); glLoadMatrixf(mR); }

        if (desc.fog) {
            glEnable(GL_FOG); GLfloat fc[] = { desc.fogR,desc.fogG,desc.fogB,1 };
            glFogi(GL_FOG_MODE, GL_EXP); glFogfv(GL_FOG_COLOR, fc); glFogf(GL_FOG_DENSITY, desc.fogDensity);
        }

        {
            GLfloat amb[] = { desc.ambR,desc.ambG,desc.ambB,1 }; glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
            float lpx = insideCamX - 500.f, lpy = 500.f + 30.f, lpz = insideCamZ - 500.f;
            if (pi == 1) { lpx = insideCamX + 300.f; lpy = 800.f; lpz = insideCamZ + 200.f; }
            GLfloat lp[] = { lpx,lpy,lpz,1 }; glLightfv(GL_LIGHT0, GL_POSITION, lp);
            float lm = 1.2f; if (pi == 1)lm = 1.8f;
            GLfloat ld[] = { desc.ambR * lm,desc.ambG * lm,desc.ambB * lm,1 };
            if (pi == 1) { GLfloat mercD[] = { 1.8f,1.75f,1.65f,1 }; glLightfv(GL_LIGHT0, GL_DIFFUSE, mercD); }
            else glLightfv(GL_LIGHT0, GL_DIFFUSE, ld);
            GLfloat ls[] = { 1.f,0.95f,0.85f,1 };
            if (pi == 1) { GLfloat mercS[] = { 1.f,0.98f,0.92f,1 }; glLightfv(GL_LIGHT0, GL_SPECULAR, mercS); }
            else glLightfv(GL_LIGHT0, GL_SPECULAR, ls);
        }

        glColor3f(desc.gndR, desc.gndG, desc.gndB);
        drawPlanetGround(pi, cur.texture);
        drawPlanetAtmosphericFX(pi, 1.0f);
        if (desc.fog)glDisable(GL_FOG);

        glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0, winW, 0, winH);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING);
        renderSmartText(10, winH - 30, desc.label, GLUT_BITMAP_HELVETICA_12, 1, 0.85f, 0.2f);
        renderSmartText(10, winH - 50, "WASD: move   Arrows: look   I: exit   [ / ]: time speed   +/-: move speed   Space/Z: up/down", GLUT_BITMAP_HELVETICA_12, 0.9f, 0.9f, 1);

        char posStr[128]; sprintf(posStr, "Pos: %.0f, %.0f, %.0f  |  Time: %.2fx", insideCamX, insideCamY, insideCamZ, timeScale);
        renderSmartText(10, 40, posStr, GLUT_BITMAP_HELVETICA_12, 0.5f, 0.8f, 0.5f);
        char speedStr[64]; sprintf(speedStr, "Move Speed: %.1f  (+/-: change speed)", insideMoveSpeed);
        renderSmartText(10, 20, speedStr, GLUT_BITMAP_HELVETICA_12, 0.7f, 1.f, 0.7f);

        {
            PlanetInfo& p = solarSystem[selectedPlanet]; int rX = winW - 300, rY = winH - 40;
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0.02f, 0.04f, 0.12f, 0.70f);
            glBegin(GL_QUADS); glVertex2i(rX - 8, winH - 30); glVertex2i(winW - 4, winH - 30); glVertex2i(winW - 4, winH - 390); glVertex2i(rX - 8, winH - 390); glEnd();
            glColor4f(0.3f, 0.6f, 1, 0.45f);
            glBegin(GL_LINE_LOOP); glVertex2i(rX - 8, winH - 30); glVertex2i(winW - 4, winH - 30); glVertex2i(winW - 4, winH - 390); glVertex2i(rX - 8, winH - 390); glEnd(); glDisable(GL_BLEND);
            string st = ">> " + p.name + " <<"; renderSmartText(rX, rY, st, GLUT_BITMAP_HELVETICA_18, 1, 0.8f, 0.2f);
            renderSmartText(rX, rY - 22, "----------------------------", GLUT_BITMAP_HELVETICA_12, 0.3f, 0.4f, 0.6f);
            int lh = 18, cy = rY - 42;
            renderSmartText(rX, cy, "Type:    " + p.type, GLUT_BITMAP_HELVETICA_12, 0.5f, 0.9f, 1); cy -= lh;
            renderSmartText(rX, cy, "Desc:    " + p.desc, GLUT_BITMAP_HELVETICA_12, 0.85f, 0.85f, 0.85f); cy -= lh + 2;
            renderSmartText(rX, cy, "Mass:    " + p.mass, GLUT_BITMAP_HELVETICA_12, 0.95f, 0.95f, 0.7f); cy -= lh;
            renderSmartText(rX, cy, "Gravity: " + p.gravity, GLUT_BITMAP_HELVETICA_12, 0.95f, 0.95f, 0.7f); cy -= lh;
            renderSmartText(rX, cy, "Temp:    " + p.temp, GLUT_BITMAP_HELVETICA_12, 1, 0.55f, 0.25f); cy -= lh + 2;
            renderSmartText(rX, cy, "Dist Sun:" + p.distFromSun, GLUT_BITMAP_HELVETICA_12, 0.6f, 1, 0.6f); cy -= lh;
            renderSmartText(rX, cy, "Fact: " + p.funFact, GLUT_BITMAP_HELVETICA_12, 1, 0.85f, 0.4f);
        }
        glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glMatrixMode(GL_PROJECTION); glLoadIdentity();
        gluPerspective(65, (float)winW / winH, 0.5, 5000); glMatrixMode(GL_MODELVIEW);
        glutSwapBuffers(); return;
    }

    float cxCam = 0, cyCam = 0, czCam = 0;
    if (selectedPlanet == -1) {
        cxCam = camRadius * sin(camPhi) * cos(camTheta);
        cyCam = camRadius * cos(camPhi);
        czCam = camRadius * sin(camPhi) * sin(camTheta);
    }
    else {
        PlanetInfo& p = solarSystem[selectedPlanet];
        float orbitRad = p.orbitAngleLocal * (float)M_PI / 180.f;
        float va = orbitRad + 0.8f;
        cxCam = p.currentX + cos(va) * (p.size * planetZoom);
        czCam = p.currentZ + sin(va) * (p.size * planetZoom);
        cyCam = p.size * planetZoom * 0.5f;
    }
    drawStars(1.0f, cxCam, cyCam, czCam);
    glEnable(GL_LIGHTING);

    for (int i = 0; i < (int)solarSystem.size(); i++) {
        PlanetInfo& p = solarSystem[i];
        calcPlanetPos(p, p.currentX, p.currentY, p.currentZ);
        setCamera();
        {
            GLfloat m[16]; glGetFloatv(GL_MODELVIEW_MATRIX, m);
            glRotatef(p.inclination, 1, 0, 0);
            glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
            glColor3f(0.2f, 0.2f, 0.3f);
            glBegin(GL_LINE_LOOP);
            for (int a = 0; a < 360; a++) {
                float r2 = a * (float)M_PI / 180.f;
                glVertex3f(cos(r2) * p.dist, 0, sin(r2) * (p.dist * (1 - p.eccen)));
            }
            glEnd();
            glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING); glLoadMatrixf(m);
        }
        setCamera();
        if (!p.exploded) {
            GLfloat mp[16]; glGetFloatv(GL_MODELVIEW_MATRIX, mp);
            glRotatef(p.inclination, 1, 0, 0);
            {
                float rad = p.orbitAngleLocal * (float)M_PI / 180.f;
                float ex = cos(rad) * p.dist, ez = sin(rad) * (p.dist * (1 - p.eccen));
                glTranslatef(ex, 0, ez);
            }
            glRotatef(p.axialTilt, 0, 0, 1);
            glRotatef(p.rotAngleLocal, 0, 1, 0);
            glRotatef(90, 1, 0, 0);
            glColor3f(1, 1, 1);
            glBindTexture(GL_TEXTURE_2D, p.texture);
            if (i == 0) {
                glDisable(GL_LIGHTING);
                GLUquadric* q = gluNewQuadric(); gluQuadricTexture(q, GL_TRUE); gluQuadricNormals(q, GLU_SMOOTH);
                glColor3f(1, 1, 1); gluSphere(q, p.size, 64, 64);
                glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
                float pulse = 1 + 0.015f * sin(orbitAngle * 1.2f);
                glColor4f(1.0f, 0.98f, 0.88f, 0.28f); gluSphere(q, p.size * 1.08f * pulse, 40, 40);
                glColor4f(1.0f, 0.92f, 0.72f, 0.18f); gluSphere(q, p.size * 1.22f * pulse, 36, 36);
                glColor4f(0.98f, 0.80f, 0.50f, 0.10f); gluSphere(q, p.size * 1.48f * pulse, 32, 32);
                glColor4f(0.90f, 0.60f, 0.25f, 0.04f); gluSphere(q, p.size * 2.00f * pulse, 24, 24);
                glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_LIGHTING);
                gluDeleteQuadric(q); glLoadMatrixf(mp); setCamera();
                drawSunCoronaSpikes(p.currentX, p.currentY, p.currentZ, p.size);
                drawGodRays(p.currentX, p.currentY, p.currentZ);
            }
            else {
                GLUquadric* q = gluNewQuadric(); gluQuadricTexture(q, GL_TRUE); gluQuadricNormals(q, GLU_SMOOTH);
                glColor3f(1, 1, 1); gluSphere(q, p.size, 64, 64);
                if (i >= 5 && i <= 8) {
                    glEnable(GL_BLEND); glDepthMask(GL_FALSE); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                    float gPulse = 1.0f + 0.008f * sin(orbitAngle * 1.5f + i * 0.7f);
                    float gr2, gg2, gb2;
                    if (i == 5) { gr2 = 0.8f; gg2 = 0.6f; gb2 = 0.35f; }
                    else if (i == 6) { gr2 = 0.85f; gg2 = 0.75f; gb2 = 0.45f; }
                    else if (i == 7) { gr2 = 0.3f; gg2 = 0.7f; gb2 = 0.8f; }
                    else { gr2 = 0.15f; gg2 = 0.25f; gb2 = 0.75f; }
                    glColor4f(gr2, gg2, gb2, 0.12f); gluSphere(q, p.size * 1.03f * gPulse, 64, 64);
                    glColor4f(gr2 * 0.9f, gg2 * 0.85f, gb2 * 0.8f, 0.08f); gluSphere(q, p.size * 1.07f * gPulse, 48, 48);
                    glColor4f(gr2 * 0.7f, gg2 * 0.7f, gb2 * 0.7f, 0.04f); gluSphere(q, p.size * 1.14f * gPulse, 40, 40);
                    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
                }
                gluDeleteQuadric(q); glLoadMatrixf(mp); setCamera();
                drawPlanetRimGlow(p.currentX, p.currentY, p.currentZ, p.size, i);
            }
        }
        if (i == 6 && !p.exploded) {
            setCamera(); GLfloat mr[16]; glGetFloatv(GL_MODELVIEW_MATRIX, mr);
            glRotatef(p.inclination, 1, 0, 0);
            { float rad = p.orbitAngleLocal * (float)M_PI / 180.f; float ex = cos(rad) * p.dist, ez = sin(rad) * (p.dist * (1 - p.eccen)); glTranslatef(ex, 0, ez); }
            glRotatef(p.axialTilt, 0, 0, 1); drawSaturnRing(p.size); glLoadMatrixf(mr);
        }
    }
    setCamera(); drawIncomingMeteor();

    if (!explosionParticles.empty() || explosionFlash.active || !shockRings.empty()) {
        setCamera();
        glDisable(GL_TEXTURE_2D); glDisable(GL_LIGHTING); glEnable(GL_BLEND);

        if (explosionFlash.active && explosionFlash.life > 0) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
            GLfloat mf[16]; glGetFloatv(GL_MODELVIEW_MATRIX, mf);
            glTranslatef(explosionFlash.x, explosionFlash.y, explosionFlash.z);
            float fs = explosionFlash.maxSize * (1.8f - explosionFlash.life);
            GLUquadric* fq = gluNewQuadric();
            glColor4f(1, 1, 0.95f, explosionFlash.life * 0.95f); gluSphere(fq, fs * 0.35f, 28, 28);
            glColor4f(1, 0.7f, 0.25f, explosionFlash.life * 0.6f);  gluSphere(fq, fs * 0.7f,  22, 22);
            glColor4f(0.9f, 0.35f, 0.1f, explosionFlash.life * 0.25f); gluSphere(fq, fs * 1.3f, 18, 18);
            gluDeleteQuadric(fq); glDepthMask(GL_TRUE); glLoadMatrixf(mf);
        }

        GLUquadric* pq = gluNewQuadric();
        for (auto& pt : explosionParticles) {
            float alpha = pt.life / pt.maxLife;
            glPushMatrix();
            if (pt.type == PTYPE_FIRE) {
                glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
                glTranslatef(pt.x, pt.y, pt.z);
                glColor4f(1.0f, 0.6f * alpha, 0.2f * alpha, alpha * 0.08f);
                gluSphere(pq, pt.size, 12, 12);
                glDepthMask(GL_TRUE); glDisable(GL_BLEND);
            } else if (pt.type == PTYPE_DEBRIS) {
                glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                glLineWidth(4.0f);
                glBegin(GL_LINE_STRIP);
                if (pt.trail.count > 0) {
                    for (int ti = 0; ti < pt.trail.count; ti++) {
                        int idx = (pt.trail.head - pt.trail.count + ti + MAX_TRAIL) % MAX_TRAIL;
                        float tf = (float)ti / pt.trail.count;
                        glColor4f(1.0f, 0.2f + tf * 0.6f, 0.0f, alpha * tf * 0.8f);
                        glVertex3f(pt.trail.x[idx], pt.trail.y[idx], pt.trail.z[idx]);
                    }
                }
                glEnd();
                glLoadIdentity();
                setCamera();
                glTranslatef(pt.x, pt.y, pt.z);
                glRotatef(pt.spinAngle, 1, 1, 1);
                glColor4f(pt.r, pt.g, pt.b, alpha);
                gluSphere(pq, pt.size, 6, 6);
                glDisable(GL_BLEND); glEnable(GL_LIGHTING);
            } else if (pt.type == PTYPE_SMOKE) {
                glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
                glTranslatef(pt.x, pt.y, pt.z);
                float fade = (alpha > 0.8f) ? (1.0f - alpha) / 0.2f : alpha / 0.8f;
                glColor4f(pt.r, pt.g, pt.b, fade * 0.7f);
                gluSphere(pq, pt.size, 8, 8);
                glDepthMask(GL_TRUE); glDisable(GL_BLEND);
            }
            glPopMatrix();
        }
        gluDeleteQuadric(pq);

        drawShockRings();

        glDisable(GL_BLEND); glEnable(GL_LIGHTING); glEnable(GL_TEXTURE_2D);
    }

    setCamera(); drawLaserBeam();

    drawScreenFlash(screenFlashAlpha);
    glDisable(GL_FOG);

    if (!sunExploded && !insidePlanet) {
        PlanetInfo& sunP = solarSystem[0];
        GLdouble mvmat[16], projmat[16]; GLint viewport[4];
        glGetDoublev(GL_MODELVIEW_MATRIX, mvmat); glGetDoublev(GL_PROJECTION_MATRIX, projmat); glGetIntegerv(GL_VIEWPORT, viewport);
        GLdouble sx, sy, sz;
        gluProject(sunP.currentX, sunP.currentY, sunP.currentZ, mvmat, projmat, viewport, &sx, &sy, &sz);
        if (sz > 0 && sz < 1 && sx > -100 && sx < winW + 100 && sy > -100 && sy < winH + 100) {
            float flareInt = 0.6f; if (selectedPlanet != -1)flareInt = 0.3f;
            drawLensFlare((float)sx, (float)sy, flareInt);
        }
    }




    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING);
    renderSmartText(20, winH - 30, "S O L A R  S Y S T E M", GLUT_BITMAP_HELVETICA_18, 0.4f, 0.8f, 1.f);
    renderSmartText(20, winH - 55, "________________________________", GLUT_BITMAP_HELVETICA_12, 0.5f, 0.5f, 0.5f);
    renderSmartText(20, winH - 75, "[0]-[8]: Sun to Neptune", GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
    renderSmartText(20, winH - 95, "Camera: W/S A/D   +/- = zoom", GLUT_BITMAP_HELVETICA_12, 0.8f, 0.8f, 0.8f);
    renderSmartText(20, winH - 115, "[Q] Back to Solar System", GLUT_BITMAP_HELVETICA_12, 0.6f, 1, 0.6f);
    renderSmartText(20, winH - 135, "[T] Restore ALL planets", GLUT_BITMAP_HELVETICA_12, 0.4f, 1, 0.8f);
    char tsBuf[128]; sprintf(tsBuf, "[ / ]: Time Speed (Current: %.2fx)", timeScale);
    renderSmartText(20, winH - 155, tsBuf, GLUT_BITMAP_HELVETICA_12, 1, 0.7f, 0.3f);
    if (sunExploded) {
        renderSmartText(winW / 2 - 180, winH / 2 + 40, "*** THE SUN HAS BEEN DESTROYED ***", GLUT_BITMAP_HELVETICA_18, 1, 0.2f, 0.1f);
        renderSmartText(winW / 2 - 200, winH / 2 + 15, "Planets dimmed  -  Press [T] to restore", GLUT_BITMAP_HELVETICA_12, 0.7f, 0.5f, 0.5f);
    }
    if (inMeteor.active) {
        float pct = (inMeteor.travelledDist / inMeteor.totalDist) * 100.f;
        char buf[64]; sprintf(buf, "Meteor incoming: %.0f%%", pct);
        renderSmartText(winW / 2 - 100, winH - 30, buf, GLUT_BITMAP_HELVETICA_18, 1, 0.4f, 0.1f);
    }
    if (selectedPlanet != -1) {
        if (!solarSystem[selectedPlanet].exploded) {
            renderSmartText(20, winH - 185, "[I] Enter Planet (WASD + Arrows inside)", GLUT_BITMAP_HELVETICA_12, 1, 0.8f, 0.2f);
            if (!insidePlanet) {
                renderSmartText(20, winH - 205, "[E] Explode Planet", GLUT_BITMAP_HELVETICA_12, 1, 0.2f, 0.2f);
                renderSmartText(20, winH - 225, "[M] Launch Meteor at this Planet", GLUT_BITMAP_HELVETICA_12, 1, 0.5f, 0.1f);
            }
        }
        else {
            renderSmartText(20, winH - 185, "[R] Restore this Planet", GLUT_BITMAP_HELVETICA_12, 0.4f, 1, 0.4f);
        }
    }

    int rX = winW - 300, rY = winH - 40;
    if (selectedPlanet != -1) {
        PlanetInfo& p = solarSystem[selectedPlanet];
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.02f, 0.04f, 0.12f, 0.75f);
        glBegin(GL_QUADS);
        glVertex2i(rX - 8, winH - 30); glVertex2i(winW - 4, winH - 30);
        glVertex2i(winW - 4, winH - 390); glVertex2i(rX - 8, winH - 390);
        glEnd();
        glColor4f(0.3f, 0.6f, 1, 0.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2i(rX - 8, winH - 30); glVertex2i(winW - 4, winH - 30);
        glVertex2i(winW - 4, winH - 390); glVertex2i(rX - 8, winH - 390);
        glEnd(); glDisable(GL_BLEND);
        string st = ">> " + p.name + " <<";
        if (p.exploded)st = ">> " + p.name + " (DESTROYED) <<";
        renderSmartText(rX, rY, st, GLUT_BITMAP_HELVETICA_18, 1, 0.8f, 0.2f);
        renderSmartText(rX, rY - 22, "----------------------------", GLUT_BITMAP_HELVETICA_12, 0.3f, 0.4f, 0.6f);
        int lh = 18, cy = rY - 42;
        renderSmartText(rX, cy, "Type:    " + p.type, GLUT_BITMAP_HELVETICA_12, 0.5f, 0.9f, 1); cy -= lh;
        renderSmartText(rX, cy, "Desc:    " + p.desc, GLUT_BITMAP_HELVETICA_12, 0.85f, 0.85f, 0.85f); cy -= lh + 2;
        renderSmartText(rX, cy, "- - - - - - - - - - - - - -", GLUT_BITMAP_HELVETICA_12, 0.2f, 0.3f, 0.5f); cy -= lh;
        renderSmartText(rX, cy, "Diameter:" + p.diameter, GLUT_BITMAP_HELVETICA_12, 0.95f, 0.95f, 0.7f); cy -= lh;
        renderSmartText(rX, cy, "Mass:    " + p.mass, GLUT_BITMAP_HELVETICA_12, 0.95f, 0.95f, 0.7f); cy -= lh;
        renderSmartText(rX, cy, "Gravity: " + p.gravity, GLUT_BITMAP_HELVETICA_12, 0.95f, 0.95f, 0.7f); cy -= lh;
        renderSmartText(rX, cy, "Temp:    " + p.temp, GLUT_BITMAP_HELVETICA_12, 1, 0.55f, 0.25f); cy -= lh + 2;
        renderSmartText(rX, cy, "- - - - - - - - - - - - - -", GLUT_BITMAP_HELVETICA_12, 0.2f, 0.3f, 0.5f); cy -= lh;
        renderSmartText(rX, cy, "Dist Sun:" + p.distFromSun, GLUT_BITMAP_HELVETICA_12, 0.6f, 1, 0.6f); cy -= lh;
        renderSmartText(rX, cy, "Year:    " + p.yearLength, GLUT_BITMAP_HELVETICA_12, 0.6f, 1, 0.6f); cy -= lh;
        renderSmartText(rX, cy, "Day:     " + p.dayLength, GLUT_BITMAP_HELVETICA_12, 0.6f, 1, 0.6f); cy -= lh;
        renderSmartText(rX, cy, "Moons:   " + p.moons, GLUT_BITMAP_HELVETICA_12, 0.6f, 1, 0.6f); cy -= lh;
        renderSmartText(rX, cy, "Atmo:    " + p.atmosphere, GLUT_BITMAP_HELVETICA_12, 0.6f, 0.85f, 1); cy -= lh + 2;
        renderSmartText(rX, cy, "- - - - - - - - - - - - - -", GLUT_BITMAP_HELVETICA_12, 0.2f, 0.3f, 0.5f); cy -= lh;
        renderSmartText(rX, cy, "Fact: " + p.funFact, GLUT_BITMAP_HELVETICA_12, 1, 0.85f, 0.4f);
    }
    else {
        renderSmartText(rX, rY, "STATUS: Free Exploration", GLUT_BITMAP_HELVETICA_12, 0.6f, 0.6f, 1);
    }
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(45, (float)winW / winH, 0.1, 5000);
    glMatrixMode(GL_MODELVIEW);
    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    if (key == 'a' || key == 'A') { currentBiome = 1; glutPostRedisplay(); return; }
    if (key == 'b' || key == 'B') { currentBiome = 2; glutPostRedisplay(); return; }
    if (key == 'c' || key == 'C') { currentBiome = 3; glutPostRedisplay(); return; }
    if (key == 'd' || key == 'D') { currentBiome = 4; glutPostRedisplay(); return; }
    if (key == 'v' || key == 'V') { currentBiome = 5; glutPostRedisplay(); return; }
    if (key == 'q' || key == 'Q') { currentBiome = 0; selectedPlanet = -1; insidePlanet = false; playMusic(-1); glutPostRedisplay(); return; }
    if (key >= '0' && key <= '8') {
        int ns = key - '0';
        if (selectedPlanet != ns) { selectedPlanet = ns; planetZoom = 7; playMusic(ns); insidePlanet = false; }
        glutPostRedisplay(); return;
    }
    if (key == 27 || key == 'f' || key == 'F') { selectedPlanet = -1; insidePlanet = false; playMusic(-1); glutPostRedisplay(); return; }
    if (key == 'i' || key == 'I') {
        if (selectedPlanet != -1 && !solarSystem[selectedPlanet].exploded) {
            insidePlanet = !insidePlanet;
            if (insidePlanet) {
                insideCamX = 0; insideCamY = 10; insideCamZ = 30; insideCamYaw = -90; insideCamPitch = 0;
                if (selectedPlanet == 3) currentBiome = 1; // Earth -> Grass
                else if (selectedPlanet == 2) currentBiome = 5; // Venus -> Venus Biome
                else if (selectedPlanet == 4) currentBiome = 6; // Mars -> Mars Biome
            } else {
                currentBiome = 0;
            }
        }
        glutPostRedisplay(); return;
    }
    if (key == 'e' || key == 'E') { if (selectedPlanet != -1 && !solarSystem[selectedPlanet].exploded && !insidePlanet)triggerExplosion(selectedPlanet); glutPostRedisplay(); return; }
    if (key == 'm' || key == 'M') { if (selectedPlanet != -1 && !solarSystem[selectedPlanet].exploded && !insidePlanet)launchMeteorAt(selectedPlanet); glutPostRedisplay(); return; }
    if (key == 'r' || key == 'R') { if (selectedPlanet != -1)restorePlanet(selectedPlanet); glutPostRedisplay(); return; }
    if (key == 't' || key == 'T') { restoreAllPlanets(); glutPostRedisplay(); return; }
    if (key == '[') { timeScale *= 0.5f; if (timeScale < 0.125f)timeScale = 0.125f; glutPostRedisplay(); return; }
    if (key == ']') { timeScale *= 2.0f; if (timeScale > 64.0f)timeScale = 64.0f; glutPostRedisplay(); return; }

    char k = tolower(key);

    if (insidePlanet) {
        // =====================================================================
        // التحكم في السرعة داخل الكواكب بـ + و -
        // =====================================================================
        if (k == '+' || key == '=') {
            insideMoveSpeed = min(150.f, insideMoveSpeed * 1.5f);
            glutPostRedisplay(); return;
        }
        if (k == '-' || key == '_') {
            insideMoveSpeed = max(1.f, insideMoveSpeed / 1.5f);
            glutPostRedisplay(); return;
        }

        float yr2 = insideCamYaw * (float)M_PI / 180.f;
        float fx2 = cos(yr2), fz2 = sin(yr2);
        float rx2 = -sin(yr2), rz2 = cos(yr2);
        if (k == 'w' || k == 's' || k == 'a' || k == 'd') {
            walkTimer += 0.2f;
            insideCamY = 10.0f + sin(walkTimer) * 0.5f;
        }
        if (k == 'w') { insideCamX += fx2 * insideMoveSpeed; insideCamZ += fz2 * insideMoveSpeed; }
        if (k == 's') { insideCamX -= fx2 * insideMoveSpeed; insideCamZ -= fz2 * insideMoveSpeed; }
        if (k == 'a') { insideCamX -= rx2 * insideMoveSpeed; insideCamZ -= rz2 * insideMoveSpeed; }
        if (k == 'd') { insideCamX += rx2 * insideMoveSpeed; insideCamZ += rz2 * insideMoveSpeed; }
        // Space للصعود، Z للنزول
        if (key == ' ') insideCamY += insideMoveSpeed * 0.5f;
        if (k == 'z') insideCamY -= insideMoveSpeed * 0.5f;
        glutPostRedisplay(); return;
    }

    if (selectedPlanet == -1) {
        float mv = 0.05f;
        if (k == 'w')camPhi -= mv; if (k == 's')camPhi += mv;
        if (k == 'a')camTheta -= mv; if (k == 'd')camTheta += mv;
        if (camPhi < 0.01f)camPhi = 0.01f; if (camPhi > 3.14f)camPhi = 3.14f;
        if (k == '+' || k == '=')camRadius -= 20; if (k == '-' || k == '_')camRadius += 20;
    }
    else {
        if (k == 'w' || k == '+' || k == '=')planetZoom -= 0.5f;
        if (k == 's' || k == '-' || k == '_')planetZoom += 0.5f;
    }
    if (planetZoom < 1.1f)planetZoom = 1.1f;
    if (camRadius < 50)camRadius = 50;
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    if (!insidePlanet)return;
    float ls = 2.5f;
    if (key == GLUT_KEY_LEFT)insideCamYaw -= ls;
    if (key == GLUT_KEY_RIGHT)insideCamYaw += ls;
    if (key == GLUT_KEY_UP)insideCamPitch += ls;
    if (key == GLUT_KEY_DOWN)insideCamPitch -= ls;
    if (insideCamPitch > 89)insideCamPitch = 89;
    if (insideCamPitch < -89)insideCamPitch = -89;
    glutPostRedisplay();
}

void idle() {

    for (auto& p : solarSystem) {
        if (!p.exploded) {
            p.orbitAngleLocal += p.speed * 0.1f * timeScale;
            p.rotAngleLocal += p.rotSpeed * 0.2f * timeScale;
        }
    }
    orbitAngle += 0.02f * timeScale;
    if (explosionFlash.active) { explosionFlash.life -= 0.05f; if (explosionFlash.life <= 0)explosionFlash.active = false; }
    if (inMeteor.active) {
        if (inMeteor.targetIdx >= 0) {
            PlanetInfo& tp = solarSystem[inMeteor.targetIdx];
            inMeteor.tx = tp.currentX; inMeteor.ty = tp.currentY; inMeteor.tz = tp.currentZ;
            float dx = inMeteor.tx - inMeteor.x, dy = inMeteor.ty - inMeteor.y, dz = inMeteor.tz - inMeteor.z;
            float len = sqrt(dx * dx + dy * dy + dz * dz);
            if (len > 0.1f) { inMeteor.dx = dx / len; inMeteor.dy = dy / len; inMeteor.dz = dz / len; }
        }
        inMeteor.x += inMeteor.dx * inMeteor.speed;
        inMeteor.y += inMeteor.dy * inMeteor.speed;
        inMeteor.z += inMeteor.dz * inMeteor.speed;
        inMeteor.travelledDist += inMeteor.speed;
        inMeteor.trx[inMeteor.trHead] = inMeteor.x;
        inMeteor.try_[inMeteor.trHead] = inMeteor.y;
        inMeteor.trz[inMeteor.trHead] = inMeteor.z;
        inMeteor.trHead = (inMeteor.trHead + 1) % 40;
        if (inMeteor.trCount < 40)inMeteor.trCount++;
        float dx = inMeteor.tx - inMeteor.x, dy = inMeteor.ty - inMeteor.y, dz = inMeteor.tz - inMeteor.z;
        float dist2 = dx * dx + dy * dy + dz * dz;
        float hitRadius = solarSystem[inMeteor.targetIdx].size * 1.5f;
        if (dist2 < hitRadius * hitRadius) {
            if (!solarSystem[inMeteor.targetIdx].exploded)triggerExplosion(inMeteor.targetIdx);
            inMeteor.active = false;
        }
    }
    // --- DeltaTime calculation for physics (pos = pos + vel * dt) ---
    static int  lastTime_idle = 0;
    int   nowTime = glutGet(GLUT_ELAPSED_TIME);
    float dt      = (lastTime_idle == 0) ? 0.016f : (nowTime - lastTime_idle) / 1000.f;
    if (dt > 0.05f) dt = 0.05f;   // clamp for window drag / stalls
    lastTime_idle = nowTime;

    // --- Laser beam fade ---
    if (g_laser.active) {
        g_laser.life -= dt;
        if (g_laser.life <= 0.f) g_laser.active = false;
    }

    // --- Shockwave ring expansion ---
    for (auto& ring : shockRings) {
        if (!ring.active) continue;
        ring.life -= dt;
        if (ring.life <= 0.f) { ring.active = false; continue; }
    }
    // Clean dead rings
    shockRings.erase(
        std::remove_if(shockRings.begin(), shockRings.end(),
            [](const ShockRing& r) { return !r.active; }),
        shockRings.end());

    // تحديث فيزياء الانفجار الواقعية
    for (auto it = explosionParticles.begin(); it != explosionParticles.end(); ) {
        it->life -= dt;
        if (it->life <= 0) { it = explosionParticles.erase(it); continue; }
        
        it->x += it->vx * dt * 60.f; it->y += it->vy * dt * 60.f; it->z += it->vz * dt * 60.f;
        
        if (it->type == PTYPE_FIRE) {
            it->vx *= 0.80f; it->vy *= 0.80f; it->vz *= 0.80f; // تتباطأ بعد الانفجار
            it->size += dt * 50.f; 
        } else if (it->type == PTYPE_DEBRIS) {
            it->vx *= 0.99f; it->vz *= 0.99f; 
            it->vy -= 0.25f * dt * 60.f; // جاذبية قوية تسقط الصخور
            it->spinAngle += 18.0f;
            trailPush(it->trail, it->x, it->y, it->z);
        } else if (it->type == PTYPE_SMOKE) {
            it->vx *= 0.88f; it->vy *= 0.88f; it->vz *= 0.88f;
            it->vy += 0.8f * dt * 60.f; // الدخان يتصاعد لأعلى
            it->size += dt * 35.f; // ينتفخ الدخان
        }
        ++it;
    }
    if (screenFlashAlpha > 0) { screenFlashAlpha -= dt * 1.5f; if (screenFlashAlpha < 0)screenFlashAlpha = 0; }
    // Update Modern Explosion System
    glutPostRedisplay();
}

GLuint loadGrassSkybox() {
    stbi_set_flip_vertically_on_load(false);
    const char* faces[6] = {
        "gress_right.jpg", "gress_left.jpg",
        "gress_top.jpg", "gress_bottom.jpg",
        "gress_front.jpg", "gress_back.jpg"
    };
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
    for (int i = 0; i < 6; i++) {
        int w, h, n;
        unsigned char* data = stbi_load(faces[i], &w, &h, &n, 0);
        if (data) {
            GLenum format = (n == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    g_grassSkyboxTex = texID;
    return texID;
}

GLuint loadSnowSkybox() {
    stbi_set_flip_vertically_on_load(false);
    const char* faces[6] = {
        "snow_right.jpg", "snow_left.jpg",
        "snow_top.jpg", "snow_bottom.jpg",
        "snow_front.jpg", "snow_back.jpg"
    };
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
    for (int i = 0; i < 6; i++) {
        int w, h, n;
        unsigned char* data = stbi_load(faces[i], &w, &h, &n, 0);
        if (data) {
            GLenum format = (n == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    g_snowSkyboxTex = texID;
    return texID;
}

GLuint loadDesertSkybox() {
    stbi_set_flip_vertically_on_load(false);
    const char* faces[6] = {
        "desart_right.jpg", "desart_left.jpg",
        "desart_top.jpg", "desart_bottom.jpg",
        "desart_front.jpg", "desart_back.jpg"
    };
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
    for (int i = 0; i < 6; i++) {
        int w, h, n;
        unsigned char* data = stbi_load(faces[i], &w, &h, &n, 0);
        if (!data) {
            // Fallback for missing top face: use front face
            if (i == 2) {
                data = stbi_load("desart_front.jpg", &w, &h, &n, 0);
            }
        }
        if (data) {
            GLenum format = (n == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        } else {
            printf("Error: Could not load skybox face %s\n", faces[i]);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    g_desertSkyboxTex = texID;
    return texID;
}

GLuint loadSeaSkybox() {
    stbi_set_flip_vertically_on_load(false);
    const char* faces[6] = {
        "sea_right.jpg", "sea_left.jpg",
        "sea_top.jpg", "sea_bottom.jpg",
        "sea_front.jpg", "sea_back.jpg"
    };
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
    for (int i = 0; i < 6; i++) {
        int w, h, n;
        unsigned char* data = stbi_load(faces[i], &w, &h, &n, 0);
        if (data) {
            GLenum format = (n == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        } else {
            printf("Error: Could not load sea skybox face %s\n", faces[i]);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    g_seaSkyboxTex = texID;
    return texID;
}

GLuint loadVenusSkybox() {
    stbi_set_flip_vertically_on_load(false);
    const char* faces[6] = {
        "venus_right.jpg", "venus_left.jpg",
        "venus_top.jpg", "venus_bottom.jpg",
        "venus_front.jpg", "venus_back.jpg"
    };
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
    for (int i = 0; i < 6; i++) {
        int w, h, n;
        unsigned char* data = stbi_load(faces[i], &w, &h, &n, 0);
        if (data) {
            GLenum format = (n == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        } else {
            printf("Error: Could not load venus skybox face %s\n", faces[i]);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    g_venusSkyboxTex = texID;
    return texID;
}

GLuint loadMarsSkybox() {
    stbi_set_flip_vertically_on_load(false);
    const char* faces[6] = {
        "mars_right.jpg", "mars_left.jpg",
        "mars_top.jpg", "mars_bottom.jpg",
        "mars_front.jpg", "mars_back.jpg"
    };
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
    for (int i = 0; i < 6; i++) {
        int w, h, n;
        unsigned char* data = stbi_load(faces[i], &w, &h, &n, 0);
        if (data) {
            GLenum format = (n == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        } else {
            printf("Error: Could not load mars skybox face %s\n", faces[i]);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    g_marsSkyboxTex = texID;
    return texID;
}

void drawSkybox(float size, GLuint texID) {
    if (texID == 0) return;
    glEnable(GL_TEXTURE_CUBE_MAP);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glColor3f(1.0f, 1.0f, 1.0f);
    float hs = size * 0.5f;
    glBegin(GL_QUADS);
    glTexCoord3f(1, -1, -1); glVertex3f(hs, -hs, -hs); glTexCoord3f(1, -1, 1); glVertex3f(hs, -hs, hs);
    glTexCoord3f(1, 1, 1); glVertex3f(hs, hs, hs); glTexCoord3f(1, 1, -1); glVertex3f(hs, hs, -hs);
    glTexCoord3f(-1, -1, 1); glVertex3f(-hs, -hs, hs); glTexCoord3f(-1, -1, -1); glVertex3f(-hs, -hs, -hs);
    glTexCoord3f(-1, 1, -1); glVertex3f(-hs, hs, -hs); glTexCoord3f(-1, 1, 1); glVertex3f(-hs, hs, hs);
    glTexCoord3f(-1, 1, -1); glVertex3f(-hs, hs, -hs); glTexCoord3f(1, 1, -1); glVertex3f(hs, hs, -hs);
    glTexCoord3f(1, 1, 1); glVertex3f(hs, hs, hs); glTexCoord3f(-1, 1, 1); glVertex3f(-hs, hs, hs);
    glTexCoord3f(-1, -1, 1); glVertex3f(-hs, -hs, hs); glTexCoord3f(1, -1, 1); glVertex3f(hs, -hs, hs);
    glTexCoord3f(1, -1, -1); glVertex3f(hs, -hs, -hs); glTexCoord3f(-1, -1, -1); glVertex3f(-hs, -hs, -hs);
    glTexCoord3f(-1, -1, 1); glVertex3f(-hs, -hs, hs); glTexCoord3f(1, -1, 1); glVertex3f(hs, -hs, hs);
    glTexCoord3f(1, 1, 1); glVertex3f(hs, hs, hs); glTexCoord3f(-1, 1, 1); glVertex3f(-hs, hs, hs);
    glTexCoord3f(1, -1, -1); glVertex3f(hs, -hs, -hs); glTexCoord3f(-1, -1, -1); glVertex3f(-hs, -hs, -hs);
    glTexCoord3f(-1, 1, -1); glVertex3f(-hs, hs, -hs); glTexCoord3f(1, 1, -1); glVertex3f(hs, hs, -hs);
    glEnd();
    glEnable(GL_LIGHTING);
    glDisable(GL_TEXTURE_CUBE_MAP);
}

void init() {
    glEnable(GL_DEPTH_TEST); glEnable(GL_TEXTURE_2D);
    glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE); glShadeModel(GL_SMOOTH);
    texSun = loadTexture("sun.jpg"); texGal = loadTexture("galaxy.jpg");
    texMerc = loadTexture("mercury.jpg"); texMercSurf = loadTexture("mercury_surface.jpg"); texVen = loadTexture("venus_atmosphere.jpg");
    texEar = loadTexture("earth.jpg"); texMars = loadTexture("mars.jpg");
    texJup = loadTexture("jupiter.jpg"); texSat = loadTexture("saturn.jpg");
    texRing = loadTexture("saturn_ring_alpha.jpg"); texUra = loadTexture("uranus.jpg"); texNep = loadTexture("neptune.jpg");
    loadGrassSkybox();
    loadSnowSkybox();
    loadDesertSkybox();
    loadSeaSkybox();
    loadVenusSkybox();
    loadMarsSkybox();
    initEnvironmentalEffects();

    solarSystem = {
        {"Sun",  "1.989e30 kg","274 m/s2","5,500 C","Star","Center of solar system",
         "1,391,016 km","0","~25 Earth days","---","0 (center)","H 73%, He 25%","Core temp: 15 million C",
         0,25,0.f,0,0.f,0.15f,0.f,texSun},
        {"Mercury","3.3e23 kg","3.7 m/s2","-180~430 C","Terrestrial","Smallest planet",
         "4,879 km","0","58.6 Earth days","88 days","57.9M km","Trace O2, Na","Year shorter than its day!",
         50,2,4.70f,7,0.20f,0.04f,0.03f,texMerc},
        {"Venus","4.8e24 kg","8.8 m/s2","462 C","Terrestrial","Hottest planet",
         "12,104 km","0","243 Earth days","225 days","108.2M km","CO2 96%, N2 3%","Spins backwards!",
         80,4,1.84f,3.4,0.01f,-0.02f,177.f,texVen},
        {"Earth","5.9e24 kg","9.8 m/s2","15 C avg","Terrestrial","Only known life",
         "12,742 km","1 (Moon)","23h 56min","365.25 days","149.6M km","N2 78%, O2 21%","Not named after a god",
         110,4.2,1.13f,0,0.01f,1.00f,23.44f,texEar},
        {"Mars","6.3e23 kg","3.7 m/s2","-60 C avg","Terrestrial","Red planet",
         "6,779 km","2","24h 37min","687 days","227.9M km","CO2 95%, N2 2%","Tallest volcano",
         140,2.5,0.60f,1.8,0.09f,0.97f,25.19f,texMars},
        {"Jupiter","1.8e27 kg","24 m/s2","-110 C","Gas Giant","Largest planet",
         "139,820 km","95","9h 56min","11.86 years","778.5M km","H2 90%, He 10%","Great Red Spot 350+ yrs",
         200,12,0.30f,1.3,0.04f,2.50f,3.13f,texJup},
        {"Saturn","5.6e26 kg","10 m/s2","-140 C","Gas Giant","Famous ring system",
         "116,460 km","146","10h 42min","29.46 years","1,432M km","H2 96%, He 3%","Less dense than water!",
         260,10,0.20f,2.5,0.05f,2.30f,26.73f,texSat},
        {"Uranus","8.6e25f kg","8.6 m/s2","-195 C","Ice Giant","Rotates on its side",
         "50,724 km","28","17h 14min","84 years","2,867M km","H2 83%, He 15%","Rolls around the Sun!",
         320,7,0.15f,0.8,0.04f,-1.60f,97.77f,texUra},
        {"Neptune","1.0e26 kg","11 m/s2","-200 C","Ice Giant","Strongest winds",
         "49,244 km","16","16h 6min","164.8 years","4,515M km","H2 80%, He 19%","Winds 2,100 km/h!",
         380,7,0.10f,1.8,0.01f,2.90f,28.32f,texNep}
    };

    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
    GLfloat amb[] = { 0.25f,0.25f,0.25f,1 }; GLfloat dif[] = { 1,1,1,1 }; GLfloat spe[] = { 1,1,1,1 };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, dif); glLightfv(GL_LIGHT0, GL_SPECULAR, spe);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    playMusic(-1);
}

void reshape(int w, int h) {
    winW = w; winH = h; glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(45, (float)w / h, 0.1, 5000);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(1280, 720);
    glutCreateWindow("Solar System - Pine Trees | Night Visibility | Speed Control | All Planets");

    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutIdleFunc(idle);
    glutMainLoop();
    return 0;
}
