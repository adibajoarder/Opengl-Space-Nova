// ============================================================
// 🎮 GAME INSTRUCTIONS - SkyNova
// ============================================================
//
// 🕹️ Controls:
//   W / ↑  → Move Up
//   S / ↓  → Move Down
//   A / ←  → Move Left
//   D / →  → Move Right
//   SPACE  → Shoot Bullets
//   P      → Pause / Resume Game
//   R      → Restart Game (after Game Over)
//
// 🎯 Objective:
//   - Control the rocket and survive as long as possible
//   - Destroy meteors using bullets to gain score
//   - Avoid collision with meteors
//
// ❤️ Lives:
//   - You start with 3 lives
//   - Each collision with a meteor reduces 1 life
//   - Game ends when lives reach 0
//
// ⚡ Power-Ups:
//   - SHIELD  → Temporary protection from damage
//   - TRIPLE  → Shoot 3 bullets at once
//   - SPEED   → Increase rocket movement speed
//
// 📈 Scoring & Level:
//   - Score increases over time and by destroying meteors
//   - Level increases automatically based on score
//   - Difficulty increases as level goes up
//
// 💥 Special Effects:
//   - Explosion animation when hit
//   - Particle effects on destruction
//   - Parallax star background for depth effect
//
// 🔊 Sound:
//   - Background music plays continuously
//   - Sound effects for shooting, collision, and power-ups
//
// 🛑 Game States:
//   - PAUSED → Press 'P' to resume
//   - GAME OVER → Press 'R' to restart

// ============================================================

#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

// ======================
// CONSTANTS
// ======================
#define MAX_METEOR   5
#define MAX_STARS_L1 80   // slow (far)
#define MAX_STARS_L2 60   // medium
#define MAX_STARS_L3 40   // fast (near)
#define MAX_BULLET   20
#define MAX_PARTICLE 60

#define SCALE 0.6f

// Power-up types
enum PowerType { POW_SHIELD = 0, POW_TRIPLE, POW_SPEED, POW_COUNT };
const char* powLabel[POW_COUNT] = { "SHIELD", "TRIPLE", "SPEED" };
float powColor[POW_COUNT][3] = {
    {0.2f, 0.6f, 1.0f},  // shield = blue
    {1.0f, 0.4f, 0.0f},  // triple = orange
    {0.2f, 1.0f, 0.4f},  // speed  = green
};

// ======================
// GLOBAL STATE
// ======================
float rocketX = 300.0f, rocketY = 300.0f;
float rocketSpeed = 6.0f;
float flameOffset = 0;

int   lives = 3;
int   score = 0;
int   highScore = 0;
int   level = 1;
bool  gameOver = false;
bool  paused = false;
bool  explode = false;
int   gameOverTime = 0;

// Invincibility frames after a hit
int   invincTimer = 0;       // frames of invincibility remaining
bool  shieldActive = false;
int   shieldTimer = 0;
bool  tripleActive = false;
int   tripleTimer = 0;
bool  speedActive = false;
int   speedTimer = 0;

// Explosion animation
float explodeRadius = 0;

// Delta time
int   lastTime = 0;
float dt = 0;

// Meteors
float meteorX[MAX_METEOR];
float meteorY[MAX_METEOR];
float meteorSize[MAX_METEOR];
float meteorSpeed[MAX_METEOR];

// Parallax star layers
float starL1x[MAX_STARS_L1], starL1y[MAX_STARS_L1];
float starL2x[MAX_STARS_L2], starL2y[MAX_STARS_L2];
float starL3x[MAX_STARS_L3], starL3y[MAX_STARS_L3];

// Power-ups (fixed 3 slots, one per type)
float powerX[POW_COUNT], powerY[POW_COUNT];
float powerAngle = 0;
bool  powerActive[POW_COUNT];

// Bullets
float bulletX[MAX_BULLET], bulletY[MAX_BULLET];
bool  bulletAlive[MAX_BULLET];
float bulletCooldown = 0;

// Particles (explosion debris)
struct Particle {
    float x, y, vx, vy, life, maxLife;
    float r, g, b;
    bool alive;
};
Particle particles[MAX_PARTICLE];

// ======================
// UTILITY DRAWING
// ======================
void drawPixel(float x, float y) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + 2.f, y);
    glVertex2f(x + 2.f, y + 2.f);
    glVertex2f(x, y + 2.f);
    glEnd();
}

void drawText(float x, float y, const char* text, void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    while (*text)
        glutBitmapCharacter(font, *text++);
}

// DDA line
void DDA(int x1, int y1, int x2, int y2) {
    float dx = x2 - x1, dy = y2 - y1;
    int steps = (int)(fabs(dx) > fabs(dy) ? fabs(dx) : fabs(dy));
    if (steps == 0) return;
    float xi = dx / steps, yi = dy / steps;
    float x = x1, y = y1;
    for (int i = 0; i <= steps; i++) {
        drawPixel(round(x), round(y));
        x += xi; y += yi;
    }
}

// Midpoint circle
void circlePoints(int xc, int yc, int x, int y) {
    drawPixel(xc + x, yc + y); drawPixel(xc - x, yc + y);
    drawPixel(xc + x, yc - y); drawPixel(xc - x, yc - y);
    drawPixel(xc + y, yc + x); drawPixel(xc - y, yc + x);
    drawPixel(xc + y, yc - x); drawPixel(xc - y, yc - x);
}
void midpointCircle(int xc, int yc, int r) {
    if (r <= 0) return;
    int x = 0, y = r, p = 1 - r;
    while (x <= y) {
        circlePoints(xc, yc, x, y);
        if (p < 0) p += 2 * x + 3;
        else { p += 2 * (x - y) + 5; y--; }
        x++;
    }
}

void fillRectangle(int x1, int y1, int x2, int y2) {
    for (int y = y1; y <= y2; y++) DDA(x1, y, x2, y);
}

// ======================
// SPAWN HELPERS
// ======================
void spawnMeteor(int i) {
    float baseSpeed = 4.0f + level * 1.2f;
    meteorX[i] = 1210.0f;
    meteorY[i] = (float)(rand() % 760 + 20);
    meteorSize[i] = 10.0f + rand() % 30;
    meteorSpeed[i] = baseSpeed + (rand() % 40) * 0.1f;
}

void spawnPower(int type) {
    powerX[type] = 1300.0f + rand() % 300;
    powerY[type] = (float)(rand() % 720 + 40);
    powerActive[type] = true;
}

void spawnParticle(float cx, float cy) {
    for (int i = 0; i < MAX_PARTICLE; i++) {
        if (!particles[i].alive) {
            particles[i].alive = true;
            particles[i].x = cx;
            particles[i].y = cy;
            float angle = (rand() % 360) * 3.14159f / 180.f;
            float speed = 1.5f + (rand() % 40) * 0.15f;
            particles[i].vx = speed * cos(angle);
            particles[i].vy = speed * sin(angle);
            particles[i].maxLife = 60.0f + rand() % 40;
            particles[i].life = particles[i].maxLife;
            // warm palette
            particles[i].r = 1.0f;
            particles[i].g = 0.2f + (rand() % 60) * 0.01f;
            particles[i].b = 0.0f;
            return;
        }
    }
}

// ======================
// ROCKET DRAWING
// ======================
void drawRocket() {
    // FIRE (animated flame)
    glBegin(GL_TRIANGLES);
    glColor3f(1, 0, 0);
    glVertex2i(150, 200); glVertex2i(150, 300); glVertex2i((int)(80 - flameOffset), 250);
    glColor3f(1, 0.5f, 0);
    glVertex2i(150, 215); glVertex2i(150, 285); glVertex2i((int)(100 - flameOffset), 250);
    glColor3f(1, 1, 0);
    glVertex2i(150, 230); glVertex2i(150, 270); glVertex2i((int)(120 - flameOffset), 250);
    glEnd();

    // BODY
    glColor3f(1, 1, 1);
    fillRectangle(150, 200, 350, 300);
    glColor3f(0, 0, 0);
    DDA(150, 200, 350, 200); DDA(350, 200, 350, 300);
    DDA(350, 300, 150, 300); DDA(150, 300, 150, 200);

    // NOSE
    glColor3f(1, 0, 0);
    glBegin(GL_TRIANGLES);
    glVertex2i(350, 200); glVertex2i(450, 250); glVertex2i(350, 300);
    glEnd();

    // WINDOW
    glColor3f(0, 0, 0);
    midpointCircle(290, 250, 35);
    glColor3f(0.3f, 0.6f, 1.0f);
    for (int r = 0; r < 35; r++) midpointCircle(290, 250, r);

    // FINS
    glColor3f(1, 1, 0);
    glBegin(GL_TRIANGLES);
    glVertex2i(150, 200); glVertex2i(100, 150); glVertex2i(150, 150);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex2i(150, 300); glVertex2i(100, 350); glVertex2i(150, 350);
    glEnd();
}

// Shield glow around the rocket
void drawShieldGlow() {
    float cx = 270 * SCALE;
    float cy = 250 * SCALE;
    float t = glutGet(GLUT_ELAPSED_TIME) * 0.005f;
    float pulse = 0.6f + 0.4f * sin(t * 3.0f);
    glColor4f(0.2f, 0.6f, 1.0f, 0.35f * pulse);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int r = 55; r < 75; r++) midpointCircle((int)cx, (int)cy, r);
    glDisable(GL_BLEND);
    glColor4f(0.4f, 0.8f, 1.0f, 0.8f);
    midpointCircle((int)cx, (int)cy, 72);
    glColor3f(1, 1, 1);
}

// ======================
// METEOR DRAWING
// ======================
void drawMeteor(float x, float y, float r) {
    glColor3f(0.55f, 0.55f, 0.55f);
    for (int i = 0; i < (int)r; i++) midpointCircle((int)x, (int)y, i);
    glColor3f(0.85f, 0.85f, 0.85f);
    midpointCircle((int)x, (int)y, (int)r);
    // Tail fire
    glBegin(GL_TRIANGLES);
    glColor3f(1, 0, 0);
    glVertex2f(x + r, y - r); glVertex2f(x + r, y + r); glVertex2f(x + r + 35, y);
    glColor3f(1, 0.8f, 0);
    glVertex2f(x + r, y - r * 0.4f); glVertex2f(x + r, y + r * 0.4f); glVertex2f(x + r + 20, y);
    glEnd();
}

// ======================
// POWER-UP DRAWING
// ======================
void drawPowerUp(float cx, float cy, int type) {
    float* col = powColor[type];
    int    num = 8;
    float  bigR = 28.0f;
    float  t = glutGet(GLUT_ELAPSED_TIME) * 0.003f;
    // Orbit dots
    for (int i = 0; i < num; i++) {
        float angle = (2 * 3.14159f * i / num) + t;
        float x = cx + bigR * cos(angle);
        float y = cy + bigR * sin(angle);
        glColor3f(col[0], col[1], col[2]);
        for (int r = 0; r < 5; r++) midpointCircle((int)x, (int)y, r);
    }
    // Center label
    glColor3f(col[0], col[1], col[2]);
    drawText(cx - 18, cy - 4, powLabel[type], GLUT_BITMAP_HELVETICA_12);
}

// ======================
// BULLET DRAWING
// ======================
void drawBullets() {
    glColor3f(1, 1, 0.4f);
    for (int i = 0; i < MAX_BULLET; i++) {
        if (!bulletAlive[i]) continue;
        // small rectangle
        glBegin(GL_QUADS);
        glVertex2f(bulletX[i], bulletY[i] - 3);
        glVertex2f(bulletX[i] + 16, bulletY[i] - 3);
        glVertex2f(bulletX[i] + 16, bulletY[i] + 3);
        glVertex2f(bulletX[i], bulletY[i] + 3);
        glEnd();
        // glow tip
        glColor3f(1, 1, 1);
        for (int r = 0; r < 4; r++) midpointCircle((int)(bulletX[i] + 16), (int)bulletY[i], r);
        glColor3f(1, 1, 0.4f);
    }
}

// ======================
// PARTICLES
// ======================
void drawParticles() {
    for (int i = 0; i < MAX_PARTICLE; i++) {
        if (!particles[i].alive) continue;
        float a = particles[i].life / particles[i].maxLife;
        glColor4f(particles[i].r, particles[i].g, particles[i].b, a);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (int r = 0; r < 4; r++) midpointCircle((int)particles[i].x, (int)particles[i].y, r);
        glDisable(GL_BLEND);
    }
}

// ======================
// STARS
// ======================
void drawStars() {
    // Layer 1 – dim, small
    glColor3f(0.4f, 0.4f, 0.5f);
    for (int i = 0; i < MAX_STARS_L1; i++) drawPixel(starL1x[i], starL1y[i]);
    // Layer 2 – medium
    glColor3f(0.7f, 0.7f, 0.8f);
    for (int i = 0; i < MAX_STARS_L2; i++) {
        drawPixel(starL2x[i], starL2y[i]);
        drawPixel(starL2x[i] + 1, starL2y[i]);
    }
    // Layer 3 – bright, fast
    glColor3f(1.0f, 1.0f, 1.0f);
    for (int i = 0; i < MAX_STARS_L3; i++) {
        drawPixel(starL3x[i], starL3y[i]);
        drawPixel(starL3x[i] + 1, starL3y[i]);
        drawPixel(starL3x[i], starL3y[i] + 1);
    }
}

// ======================
// HUD
// ======================
void drawHUD() {
    // Score
    glColor3f(1, 1, 0);
    char buf[80];
    sprintf(buf, "Score: %d", score);
    drawText(10, 770, buf);
    sprintf(buf, "Best: %d", highScore);
    drawText(10, 745, buf);

    // Lives as heart symbols
    for (int i = 0; i < lives; i++) {
        glColor3f(1, 0.2f, 0.2f);
        float hx = 10.0f + i * 28.0f;
        float hy = 715.0f;
        // simple heart = 2 circles + triangle
        midpointCircle((int)(hx + 5), (int)(hy + 5), 5);
        midpointCircle((int)(hx + 11), (int)(hy + 5), 5);
        glBegin(GL_TRIANGLES);
        glVertex2f(hx, hy + 5);
        glVertex2f(hx + 16, hy + 5);
        glVertex2f(hx + 8, hy - 5);
        glEnd();
    }

    // Level
    glColor3f(0.4f, 1.0f, 0.8f);
    sprintf(buf, "Level %d", level);
    drawText(550, 770, buf);

    // Active power-up timers
    int yoff = 680;
    if (shieldActive) {
        glColor3f(0.3f, 0.7f, 1.0f);
        sprintf(buf, "SHIELD: %ds", shieldTimer / 60);
        drawText(10, (float)yoff, buf); yoff -= 22;
    }
    if (tripleActive) {
        glColor3f(1.0f, 0.5f, 0.0f);
        sprintf(buf, "TRIPLE: %ds", tripleTimer / 60);
        drawText(10, (float)yoff, buf); yoff -= 22;
    }
    if (speedActive) {
        glColor3f(0.3f, 1.0f, 0.5f);
        sprintf(buf, "SPEED:  %ds", speedTimer / 60);
        drawText(10, (float)yoff, buf);
    }
}

// ======================
// COLLISION
// ======================
bool rectCollision(float mx, float my, float mr,
    float x1, float y1, float x2, float y2) {
    float cx = mx, cy = my;
    if (mx < x1) cx = x1; else if (mx > x2) cx = x2;
    if (my < y1) cy = y1; else if (my > y2) cy = y2;
    float dx = mx - cx, dy = my - cy;
    float r = mr * 0.88f;
    return (dx * dx + dy * dy) < (r * r);
}

bool checkMeteorRocketCollision(float mx, float my, float mr) {
    if (invincTimer > 0 || shieldActive) return false;

    float s = SCALE;
    float rx = rocketX, ry = rocketY;

    // body
    if (rectCollision(mx, my, mr,
        rx + 150 * s, ry + 200 * s, rx + 350 * s, ry + 300 * s)) return true;
    // nose (simple circle approx)
    float nx = rx + 400 * s, ny = ry + 250 * s;
    float dx = mx - nx, dy = my - ny;
    if (dx * dx + dy * dy < (mr + 45 * s) * (mr + 45 * s)) return true;

    return false;
}

// ======================
// DISPLAY
// ======================
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    drawStars();

    if (!explode) {
        glPushMatrix();
        glTranslatef(rocketX, rocketY, 0);
        glScalef(SCALE, SCALE, 1.0f);
        // Blink when invincible
        if (invincTimer == 0 || (invincTimer / 5) % 2 == 0)
            drawRocket();
        if (shieldActive) {
            glPopMatrix();
            glPushMatrix();
            glTranslatef(rocketX, rocketY, 0);
            glScalef(SCALE, SCALE, 1.0f);
            drawShieldGlow();
        }
        glPopMatrix();
    }
    else {
        // Expanding explosion
        float cx = rocketX + 250 * SCALE;
        float cy = rocketY + 250 * SCALE;
        int   ri = (int)explodeRadius;
        glColor3f(1, 0.1f, 0);
        for (int r = ri; r < ri + 30; r++) midpointCircle((int)cx, (int)cy, r);
        glColor3f(1, 0.5f, 0);
        for (int r = ri / 2; r < ri; r++) midpointCircle((int)cx, (int)cy, r);
        glColor3f(1, 1, 0.4f);
        for (int r = 0; r < ri / 2; r++) midpointCircle((int)cx, (int)cy, r);
    }

    // Bullets
    drawBullets();

    // Meteors
    for (int i = 0; i < MAX_METEOR; i++)
        drawMeteor(meteorX[i], meteorY[i], meteorSize[i]);

    // Power-ups
    for (int i = 0; i < POW_COUNT; i++)
        if (powerActive[i]) drawPowerUp(powerX[i], powerY[i], i);

    // Particles
    drawParticles();

    // HUD
    drawHUD();

    // Overlays
    if (paused) {
        glColor3f(0.9f, 0.9f, 0.9f);
        drawText(500, 420, "PAUSED");
        drawText(440, 390, "Press P to resume");
    }

    if (gameOver) {
        glColor3f(1, 0.2f, 0.2f);
        drawText(460, 430, "GAME OVER");
        glColor3f(1, 1, 0);
        char buf[50];
        sprintf(buf, "Final score: %d", score);
        drawText(430, 400, buf);
        glColor3f(0.8f, 0.8f, 0.8f);
        drawText(430, 370, "Press R to restart");
    }

    glutSwapBuffers();
}

// ======================
// INIT / RESET
// ======================
void resetGame() {
    if (score > highScore) highScore = score;

    rocketX = 300.0f; rocketY = 300.0f;
    rocketSpeed = 6.0f;
    flameOffset = 0;
    lives = 3; score = 0; level = 1;
    gameOver = false; paused = false; explode = false;
    invincTimer = 0;
    shieldActive = false; shieldTimer = 0;
    tripleActive = false; tripleTimer = 0;
    speedActive = false; speedTimer = 0;
    explodeRadius = 0;
    bulletCooldown = 0;

    for (int i = 0; i < MAX_BULLET; i++) bulletAlive[i] = false;
    for (int i = 0; i < MAX_PARTICLE; i++) particles[i].alive = false;
    for (int i = 0; i < MAX_METEOR; i++) spawnMeteor(i);
    for (int i = 0; i < POW_COUNT; i++) {
        powerActive[i] = false;
        spawnPower(i);
    }

    lastTime = glutGet(GLUT_ELAPSED_TIME);
}

// ======================
// UPDATE
// ======================
void fireBullet() {
    float bx = rocketX + 450 * SCALE;
    float by = rocketY + 250 * SCALE;

    auto spawn = [&](float bby) {
        for (int i = 0; i < MAX_BULLET; i++) {
            if (!bulletAlive[i]) {
                bulletX[i] = bx; bulletY[i] = bby;
                bulletAlive[i] = true;
                return;
            }
        }
        };
    spawn(by);
    if (tripleActive) { spawn(by + 18); spawn(by - 18); }
    Beep(1400, 40);
}

void update() {
    if (gameOver || paused) return;

    int  now = glutGet(GLUT_ELAPSED_TIME);
    dt = (now - lastTime) / 16.6f;   // normalize to ~60fps
    if (dt > 3.0f) dt = 3.0f;
    lastTime = now;

    flameOffset += 1.2f * dt;
    if (flameOffset > 20) flameOffset = 0;

    // Score + level
    score += (int)dt;
    level = 1 + score / 1500;
    if (score > highScore) highScore = score;

    // Bullet cooldown
    if (bulletCooldown > 0) bulletCooldown -= dt;

    // Move bullets
    float bspeed = (speedActive ? 18.0f : 12.0f);
    for (int i = 0; i < MAX_BULLET; i++) {
        if (!bulletAlive[i]) continue;
        bulletX[i] += bspeed * dt;
        if (bulletX[i] > 1250) bulletAlive[i] = false;
    }

    // Power-up timers
    if (shieldActive && --shieldTimer <= 0) shieldActive = false;
    if (tripleActive && --tripleTimer <= 0) tripleActive = false;
    if (speedActive && --speedTimer <= 0) {
        speedActive = false;
        rocketSpeed = 6.0f;
    }
    if (invincTimer > 0) invincTimer--;

    // Update meteors
    for (int i = 0; i < MAX_METEOR; i++) {
        meteorX[i] -= meteorSpeed[i] * dt;
        if (meteorX[i] < -60) spawnMeteor(i);

        // Bullet hits meteor
        for (int b = 0; b < MAX_BULLET; b++) {
            if (!bulletAlive[b]) continue;
            float dx = bulletX[b] - meteorX[i];
            float dy = bulletY[b] - meteorY[i];
            if (dx * dx + dy * dy < meteorSize[i] * meteorSize[i]) {
                bulletAlive[b] = false;
                score += 50;
                // debris
                for (int p = 0; p < 6; p++) spawnParticle(meteorX[i], meteorY[i]);
                spawnMeteor(i);
                Beep(600, 60);
                break;
            }
        }

        // Meteor hits rocket
        if (checkMeteorRocketCollision(meteorX[i], meteorY[i], meteorSize[i])) {
            Beep(300, 150);
            lives--;
            invincTimer = 120;   // 2 seconds of invincibility
            // spawn debris
            float cx = rocketX + 250 * SCALE;
            float cy = rocketY + 250 * SCALE;
            for (int p = 0; p < 8; p++) spawnParticle(cx, cy);
            spawnMeteor(i);

            if (lives <= 0) {
                explode = true;
                gameOver = true;
                gameOverTime = now;
            }
        }
    }

    // Explosion animation
    if (explode && explodeRadius < 80)
        explodeRadius += 2.0f * dt;

    // Update power-ups
    for (int i = 0; i < POW_COUNT; i++) {
        if (!powerActive[i]) continue;
        powerX[i] -= 1.2f * dt;
        if (powerX[i] < -40) spawnPower(i);

        // Pickup collision
        float cx = rocketX + 250 * SCALE;
        float cy = rocketY + 250 * SCALE;
        float dx = powerX[i] - cx;
        float dy = powerY[i] - cy;
        if (dx * dx + dy * dy < 55 * 55) {
            score += 300;
            Beep(1200, 120);
            if (i == POW_SHIELD) { shieldActive = true; shieldTimer = 600; }
            if (i == POW_TRIPLE) { tripleActive = true; tripleTimer = 480; }
            if (i == POW_SPEED) { speedActive = true; speedTimer = 360; rocketSpeed = 10.0f; }
            spawnPower(i);
        }
    }

    // Parallax stars
    for (int i = 0; i < MAX_STARS_L1; i++) {
        starL1x[i] -= 0.08f * dt;
        if (starL1x[i] < 0) { starL1x[i] = 1210; starL1y[i] = rand() % 800; }
    }
    for (int i = 0; i < MAX_STARS_L2; i++) {
        starL2x[i] -= 0.25f * dt;
        if (starL2x[i] < 0) { starL2x[i] = 1210; starL2y[i] = rand() % 800; }
    }
    for (int i = 0; i < MAX_STARS_L3; i++) {
        starL3x[i] -= 0.6f * dt;
        if (starL3x[i] < 0) { starL3x[i] = 1210; starL3y[i] = rand() % 800; }
    }

    // Particles
    for (int i = 0; i < MAX_PARTICLE; i++) {
        if (!particles[i].alive) continue;
        particles[i].x += particles[i].vx * dt;
        particles[i].y += particles[i].vy * dt;
        particles[i].vy -= 0.05f * dt;   // gravity
        particles[i].life -= dt;
        if (particles[i].life <= 0) particles[i].alive = false;
    }

    glutPostRedisplay();
}

// ======================
// INPUT
// ======================
void clampRocket() {
    if (rocketX < -150 * SCALE) rocketX = -150 * SCALE;
    if (rocketX > 920)        rocketX = 920;
    if (rocketY < -200 * SCALE) rocketY = -200 * SCALE;
    if (rocketY > 640)        rocketY = 640;
}

void keyboard(unsigned char key, int x, int y) {
    if (key == 'r' || key == 'R') { resetGame(); return; }
    if (key == 'p' || key == 'P') { paused = !paused; return; }
    if (gameOver || paused) return;

    float spd = rocketSpeed;
    if (key == 'w' || key == 'W') rocketY += spd;
    if (key == 's' || key == 'S') rocketY -= spd;
    if (key == 'a' || key == 'A') rocketX -= spd;
    if (key == 'd' || key == 'D') rocketX += spd;
    if (key == ' ') {
        if (bulletCooldown <= 0) {
            fireBullet();
            bulletCooldown = tripleActive ? 12.0f : 18.0f;
        }
    }
    clampRocket();
}

void specialKeys(int key, int x, int y) {
    if (gameOver || paused) return;
    float spd = rocketSpeed;
    if (key == GLUT_KEY_UP)    rocketY += spd;
    if (key == GLUT_KEY_DOWN)  rocketY -= spd;
    if (key == GLUT_KEY_LEFT)  rocketX -= spd;
    if (key == GLUT_KEY_RIGHT) rocketX += spd;
    clampRocket();
}

// ======================
// INIT
// ======================
void init() {
    glClearColor(0, 0, 0.05f, 1);
    gluOrtho2D(0, 1200, 0, 800);
    glDisable(GL_BLEND);

    for (int i = 0; i < MAX_STARS_L1; i++) { starL1x[i] = rand() % 1200; starL1y[i] = rand() % 800; }
    for (int i = 0; i < MAX_STARS_L2; i++) { starL2x[i] = rand() % 1200; starL2y[i] = rand() % 800; }
    for (int i = 0; i < MAX_STARS_L3; i++) { starL3x[i] = rand() % 1200; starL3y[i] = rand() % 800; }
    for (int i = 0; i < MAX_BULLET; i++) bulletAlive[i] = false;
    for (int i = 0; i < MAX_PARTICLE; i++) particles[i].alive = false;
    for (int i = 0; i < MAX_METEOR; i++) spawnMeteor(i);
    for (int i = 0; i < POW_COUNT; i++) { powerActive[i] = false; spawnPower(i); }

    lastTime = glutGet(GLUT_ELAPSED_TIME);
}

// ======================
// MAIN
// ======================
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(glutGet(GLUT_SCREEN_WIDTH), glutGet(GLUT_SCREEN_HEIGHT));
    glutCreateWindow("SkyNova");

    init();
    PlaySound(TEXT("music.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);

    glutDisplayFunc(display);
    glutIdleFunc(update);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);

    glutMainLoop();
    return 0;
}
