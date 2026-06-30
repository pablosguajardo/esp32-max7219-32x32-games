#ifndef DOOM_ENGINE_H
#define DOOM_ENGINE_H

#ifdef ARDUINO
#include <Arduino.h>
#endif

#include "doom_map.h"

// Forward declaration del render
void pixel32x32(int x, int y);

class DoomEngine {
public:
  void init();
  bool update(bool moveF, bool moveB, bool turnL, bool turnR, bool shoot, bool pausePressed, bool exitPressed);

  // ✅ Fuerza resincronización completa del framebuffer
  void forceFullRedraw();

  // ✅ texto de pausa usando framebuffer
  void drawTextFrame(const char* txt, int yTop);
  void render();
  void drawHUD();   // ✅ HUD independiente

  bool isPaused();
  bool shouldExit();
  bool isGameOver();   // ✅ exponer estado GAME OVER al .ino
  void requestPause();
  void requestExit();
  void requestShoot();
  void toggleMiniMap();

private:
  // Player
  float playerX;
  float playerY;
  float playerAngle;

  bool paused;
  bool exitRequested;
  bool shootFlash;
  int flashFrames;
  bool showMiniMap;

  // Mapa mutable (copia del original)
  int mapData[DOOM_MAP_HEIGHT][DOOM_MAP_WIDTH];

  // 👾 Sistema de múltiples enemigos
  static const int MAX_ENEMIES = 10;

  float enemyX[MAX_ENEMIES];
  float enemyY[MAX_ENEMIES];
  bool  enemyAlive[MAX_ENEMIES];
  int   enemyBlink[MAX_ENEMIES];

  int totalEnemies;
  int enemiesRemaining;
  int currentLevel;

  // ⏱ Timer por nivel
  unsigned long levelStartTime;
  const unsigned long levelTimeLimit = 120000; // 2 minutos
  bool gameOver;
  bool levelTransition;

  // ✅ Freeze real del timer durante pausa
  unsigned long pauseFreezeStart;

  // Config
  const float moveSpeed = 0.08f;
  const float rotSpeed  = 4.0f;   // grados por frame
  const float fov = 60.0f;

  void castRays();

  // ✅ Framebuffer monocromático 32x32 (1 bit por pixel)
  uint32_t frameCurrent[32];   // cada fila = 32 bits
  uint32_t framePrevious[32];

  void clearFrame();
  void setFramePixel(int x, int y, bool on);
  void applyFrameDiff();

  // ✅ Estado persistente para control de redraw
  float lastX = -1;
  float lastY = -1;
  float lastAngle = -1;
  int   lastFlash = -1;
};

#endif
