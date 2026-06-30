#include "doom_engine.h"
#include <MD_MAX72xx.h>
#include <math.h>

extern void pixel32x32(int x, int y);
extern void drawTextCentered5x7(const char* text, int yTop);
/* ======================================================
   ✅ TEXTO 5x7 PARA FRAMEBUFFER (NO hardware directo)
   ====================================================== */

static const uint8_t font5x7_fb[][5] = {
  // P
  { 0x7E, 0x11, 0x11, 0x11, 0x0E },
  // A
  { 0x7E, 0x09, 0x09, 0x09, 0x7E },
  // U
  { 0x3F, 0x40, 0x40, 0x40, 0x3F },
  // S
  { 0x26, 0x49, 0x49, 0x49, 0x32 },
  // E
  { 0x7F, 0x49, 0x49, 0x49, 0x41 },
  // X
  { 0x63, 0x14, 0x08, 0x14, 0x63 },
  // T
  { 0x01, 0x01, 0x7F, 0x01, 0x01 },
  // I ✅ (faltaba)
  { 0x41, 0x41, 0x7F, 0x41, 0x41 },
  // >
  { 0x00, 0x41, 0x22, 0x14, 0x08 },
  // espacio
  { 0x00, 0x00, 0x00, 0x00, 0x00 }
};

static int charIndex(char c) {
  switch (c) {
    case 'P': return 0;
    case 'A': return 1;
    case 'U': return 2;
    case 'S': return 3;
    case 'E': return 4;
    case 'X': return 5;
    case 'T': return 6;
    case 'I': return 7;
    case '>': return 8;
    default: return 9;
  }
}


static unsigned long lastMove = 0;

void DoomEngine::drawTextFrame(const char* txt, int yTop) {
  int len = strlen(txt);
  int width = len * 6;
  int startX = (32 - width) / 2;

  for (int i = 0; i < len; i++) {
    int idx = charIndex(txt[i]);
    for (int col = 0; col < 5; col++) {
      for (int row = 0; row < 7; row++) {
        if (font5x7_fb[idx][col] & (1 << row)) {
          setFramePixel(startX + i * 6 + col, yTop - row, true);
        }
      }
    }
  }
}
extern MD_MAX72XX mx;
extern int mapa[4][4];

void clearPixel32x32(int x, int y) {
  x = constrain(x, 0, 31);
  y = constrain(y, 0, 31);

  int fila = y / 8;
  int col = x / 8;

  int xLocal = x % 8;
  int yLocal = y % 8;

  int modulo = mapa[fila][col];

  if (fila == 1 || fila == 3) {
    xLocal = 7 - xLocal;
    yLocal = 7 - yLocal;
  }

  int xReal = (modulo - 1) * 8 + xLocal;
  mx.setPoint(yLocal, xReal, true);
}

// 🔲 Apagar pixel (para borde)
void offPixel32x32(int x, int y) {
  x = constrain(x, 0, 31);
  y = constrain(y, 0, 31);

  int fila = y / 8;
  int col = x / 8;

  int xLocal = x % 8;
  int yLocal = y % 8;

  int modulo = mapa[fila][col];

  if (fila == 1 || fila == 3) {
    xLocal = 7 - xLocal;
    yLocal = 7 - yLocal;
  }

  int xReal = (modulo - 1) * 8 + xLocal;
  mx.setPoint(yLocal, xReal, false);
}

static inline float degToRad(float deg) {
  return deg * 0.0174532925f;
}

void DoomEngine::init() {
  playerX = 3.5f;
  playerY = 3.5f;
  playerAngle = 0.0f;
  paused = false;
  exitRequested = false;
  shootFlash = false;
  flashFrames = 0;
  showMiniMap = false;

  // 🎮 Sistema de niveles
  currentLevel = 1;
  totalEnemies = currentLevel + 2;  // Nivel 1 = 3 enemigos
  enemiesRemaining = totalEnemies;
  levelStartTime = millis();  // ✅ iniciar timer correctamente
  gameOver = false;
  levelTransition = false;  // ✅ reset transición al iniciar
  exitRequested = false;    // ✅ asegurar estado limpio

  Serial.begin(115200);
  Serial.println("Nivel 1 iniciado");

  // ✅ Reset limpio de framebuffer al iniciar/reiniciar
  for (int y = 0; y < 32; y++) {
    frameCurrent[y] = 0;
    framePrevious[y] = 0;  // mantener sincronizados
  }

  mx.clear();
  mx.update();

  // Copiar mapa original a mapa mutable (✅ mover antes del spawn)
  for (int y = 0; y < DOOM_MAP_HEIGHT; y++) {
    for (int x = 0; x < DOOM_MAP_WIDTH; x++) {
      mapData[y][x] = DOOM_MAP[y][x];
    }
  }

  // 👾 Inicializar enemigos como pared especial (tile = 2)
  for (int i = 0; i < totalEnemies; i++) {

    bool valid = false;

    while (!valid) {

      int rx = random(1, DOOM_MAP_WIDTH - 1);
      int ry = random(1, DOOM_MAP_HEIGHT - 1);

      // solo espacio vacío
      if (mapData[ry][rx] != 0) continue;

      // ✅ Debe estar delante de una pared
      bool nearWall = false;
      if (mapData[ry - 1][rx] == 1) nearWall = true;
      if (mapData[ry + 1][rx] == 1) nearWall = true;
      if (mapData[ry][rx - 1] == 1) nearWall = true;
      if (mapData[ry][rx + 1] == 1) nearWall = true;

      if (!nearWall) continue;

      // no encima del jugador
      if ((int)playerX == rx && (int)playerY == ry) continue;

      mapData[ry][rx] = 2;  // ✅ enemigo-pared
      valid = true;
    }
  }

  // (mapa ya copiado arriba)
}

bool DoomEngine::isPaused() {
  return paused;
}

bool DoomEngine::shouldExit() {
  return exitRequested;
}

void DoomEngine::requestPause() {

  if (!paused) {
    // ✅ Entrando en pausa: congelar tiempo exacto
    pauseFreezeStart = millis();
    paused = true;
  } else {
    // ✅ Saliendo de pausa: compensar tiempo pausado
    unsigned long pausedDuration = millis() - pauseFreezeStart;
    levelStartTime += pausedDuration;
    pauseFreezeStart = 0;
    paused = false;
  }
}

void DoomEngine::requestExit() {
  if (paused) {
    exitRequested = true;
    noTone(4);        // ✅ detener cualquier sonido activo inmediatamente
    flashFrames = 0;  // ✅ cancelar disparos pendientes
  }
}

void DoomEngine::requestShoot() {
  // ✅ No permitir disparos ni sonidos en Game Over
  if (!paused && !gameOver) {

    // 🔊 Escopeta
    tone(4, 2000, 5);
    delay(5);

    for (int i = 0; i < 3; i++) {
      tone(4, random(900, 1500), 6);
      delay(6);
    }

    tone(4, 150, 80);  // golpe grave corto

    shootFlash = true;
    flashFrames = 3;
  }
}

void DoomEngine::toggleMiniMap() {
  showMiniMap = !showMiniMap;
}


bool DoomEngine::update(bool moveF, bool moveB, bool turnL, bool turnR, bool shoot, bool pausePressed, bool exitPressed) {

  //Para q no se mueva tan rapido:
  if (moveF == true || moveB == true || turnL == true || turnR == true) {
    if (millis() - lastMove < 80) return true;
    lastMove = millis();
  }

  static bool forceRedraw = false;  // ✅ fuerza render al salir de pausa

  // ✅ Si se pidió EXIT (solo desde pausa) → apagar DOOM completamente
  if (exitRequested) {
    noTone(4);        // ✅ asegurar que no quede sonido activo
    flashFrames = 0;  // ✅ limpiar estado visual
    paused = false;
    gameOver = false;
    levelTransition = false;
    mx.clear();  // ✅ limpiar pantalla antes de salir
    mx.update();
    return false;  // salir del modo DOOM
  }

  // ✅ GAME OVER (exactamente igual al resto de juegos)
  if (gameOver) {

    static bool gameOverDrawn = false;
    static bool lastStartState = false;

    //Serial.println(">> ESTADO: GAME OVER");
    //Serial.print("pausePressed recibido: ");
    // Serial.println(pausePressed);

    if (!gameOverDrawn) {
      mx.clear();
      drawTextCentered5x7("GAME", 30);
      drawTextCentered5x7("OVER", 22);
      mx.update();
      gameOverDrawn = true;
    }

    // ✅ Detectar flanco de START (igual que otros juegos)
    if (pausePressed && !lastStartState) {

      Serial.println(">> START detectado en GAME OVER");

      // ✅ sonido de confirmación restart
      tone(4, 1500, 80);

      gameOverDrawn = false;
      gameOver = false;
      flashFrames = 0;

      Serial.println(">> Ejecutando init()");
      init();  // reinicio total
      return true;
    }

    lastStartState = pausePressed;

    return true;  // quedarse en Game Over hasta START
  }

  // ✅ NIVEL TRANSITION como estado exclusivo (igual que GAME OVER)
  if (levelTransition) {

    static bool levelScreenDrawn = false;
    static bool lastTriangleState = false;

    if (!levelScreenDrawn) {
      mx.clear();
      drawTextCentered5x7("LEVEL", 30);

      char lvlText[4];
      sprintf(lvlText, "%d", currentLevel);
      drawTextCentered5x7(lvlText, 22);

      mx.update();
      levelScreenDrawn = true;
    }

    // ✅ Continuar con TRIANGLE (shoot), no con START
    if (shoot && !lastTriangleState) {
      levelTransition = false;
      levelScreenDrawn = false;
      forceRedraw = true;

      // ✅ Sincronizar framebuffer después de pantalla LEVEL
      for (int y = 0; y < 32; y++) {
        frameCurrent[y] = 0;
        framePrevious[y] = 0;
      }

      mx.clear();
      mx.update();

      return true;
    }

    lastTriangleState = shoot;
    return true;
  }

  static bool lastPausedState = false;
  bool justEnteredPause = (paused && !lastPausedState);
  lastPausedState = paused;

  if (paused) {

    static bool pauseOnExit = false;
    static bool pauseScreenDrawn = false;

    if (justEnteredPause) {

      Serial.println(">> ENTER PAUSE");

      pauseOnExit = false;
      pauseScreenDrawn = false;

      // ✅ Limpiar pantalla correctamente usando el sistema diferencial
      // (NO tocar framePrevious manualmente)
      clearFrame();      // poner todo en OFF en RAM
      applyFrameDiff();  // apagar físicamente todo lo que estaba encendido
    }

    // ✅ selector con repetición continua (igual comportamiento que otros juegos)
    static unsigned long lastToggleTime = 0;
    const unsigned long toggleInterval = 180;  // velocidad de repetición

    if (justEnteredPause) {
      lastToggleTime = 0;
    }

    if ((moveF || moveB) && millis() - lastToggleTime > toggleInterval) {
      pauseOnExit = !pauseOnExit;  // alternar continuamente
      pauseScreenDrawn = false;
      lastToggleTime = millis();

      // 🔊 sonido cambio selector (igual que otros juegos)
      tone(4, 1400, 40);
    }

    // Dibujar SOLO si hace falta (sin usar hardware directo)
    if (!pauseScreenDrawn) {

      clearFrame();

      // ✅ Mostrar SOLO una opción (más claro en 32x32)
      if (!pauseOnExit) {
        drawTextFrame("PAUSE", 26);
      } else {
        drawTextFrame("EXIT", 26);
      }

      applyFrameDiff();
      pauseScreenDrawn = true;
    }

    // salir de pausa
    if (pausePressed) {

      Serial.println(">> EXIT PAUSE");

      paused = false;
      pauseScreenDrawn = false;

      // ✅ Forzar reconstrucción REAL inmediata
      forceFullRedraw();
      forceRedraw = true;

      return true;
    }

    // salir del juego
    if (shoot && pauseOnExit) {
      Serial.println(">> EXIT GAME FROM PAUSE");
      exitRequested = true;
      return true;
    }

    return true;
  }

  // ✅ Disparo normal en gameplay (TRIANGLE)
  if (shoot && !paused && !gameOver && !levelTransition) {
    requestShoot();
    forceRedraw = true;  // ✅ asegurar render inmediato del disparo
  }

  if (turnL) playerAngle -= rotSpeed;
  if (turnR) playerAngle += rotSpeed;

  if (playerAngle < 0) playerAngle += 360;
  if (playerAngle >= 360) playerAngle -= 360;

  float rad = degToRad(playerAngle);
  float dirX = cos(rad);
  float dirY = sin(rad);

  float nextX = playerX;
  float nextY = playerY;

  if (moveF) {
    nextX += dirX * moveSpeed;
    nextY += dirY * moveSpeed;
  }
  if (moveB) {
    nextX -= dirX * moveSpeed;
    nextY -= dirY * moveSpeed;
  }

  int mapX = (int)nextX;
  int mapY = (int)nextY;

  // ✅ Permitir caminar sobre tile 2 (enemigo no bloquea físicamente)
  if (mapX >= 0 && mapX < DOOM_MAP_WIDTH && mapY >= 0 && mapY < DOOM_MAP_HEIGHT && mapData[mapY][mapX] != 1) {  // solo pared real bloquea
    playerX = nextX;
    playerY = nextY;
  }

  // ⏱ TIMER DE NIVEL (no bloqueante)
  unsigned long elapsed = millis() - levelStartTime;
  unsigned long remaining = (elapsed >= levelTimeLimit) ? 0 : levelTimeLimit - elapsed;

  static bool minuteWarned = false;
  static bool thirtyWarned = false;

  // 🔔 Cuenta regresiva sonora 9 → 0
  static int lastCountdownSecond = -1;

  if (remaining <= 9000) {
    int sec = remaining / 1000;

    if (sec != lastCountdownSecond) {

      if (sec > 3) {
        tone(4, 1800, 60);  // tick normal
      } else if (sec > 0) {
        tone(4, 2200, 120);  // más agudo y más largo
      }

      lastCountdownSecond = sec;
    }
  } else {
    lastCountdownSecond = -1;  // reset cuando no está en countdown
  }

  if (remaining == 0) {

    static bool bombStarted = false;
    static int bombPhase = 0;
    static unsigned long bombTimer = 0;

    unsigned long now = millis();

    if (!bombStarted) {
      bombStarted = true;
      bombPhase = 0;
      bombTimer = now;
    }

    // 💣 Explosión NO bloqueante (sin delay)
    if (bombPhase == 0 && now - bombTimer >= 0) {
      tone(4, 400, 80);
      bombTimer = now;
      bombPhase = 1;
    } else if (bombPhase == 1 && now - bombTimer >= 100) {
      tone(4, 250, 120);
      bombTimer = now;
      bombPhase = 2;
    } else if (bombPhase == 2 && now - bombTimer >= 150) {
      tone(4, 120, 200);
      bombPhase = 3;
    }

    gameOver = true;
    return true;  // dejar que el próximo ciclo entre al bloque GAME OVER
  }

  // 🏆 PASAR DE NIVEL si todos los enemigos murieron
  bool& waitingNextLevel = levelTransition;  // ✅ usar miembro de clase
  bool levelChangedNow = false;

  if (!gameOver && enemiesRemaining <= 0 && !waitingNextLevel) {

    Serial.println(">>> CAMBIO DE NIVEL <<<");

    currentLevel++;
    totalEnemies = currentLevel + 2;
    if (totalEnemies > MAX_ENEMIES) totalEnemies = MAX_ENEMIES;

    enemiesRemaining = totalEnemies;

    Serial.print("Nuevo nivel: ");
    Serial.println(currentLevel);
    Serial.print("Enemigos a generar: ");
    Serial.println(totalEnemies);

    // ✅ Restaurar mapa original COMPLETO antes de generar enemigos
    for (int y = 0; y < DOOM_MAP_HEIGHT; y++) {
      for (int x = 0; x < DOOM_MAP_WIDTH; x++) {
        mapData[y][x] = DOOM_MAP[y][x];
      }
    }

    // ✅ Spawn fijo seguro al iniciar nuevo nivel
    playerX = 3.5f;
    playerY = 3.5f;
    playerAngle = 0.0f;

    // Resetear enemigos (spawn aleatorio seguro)
    for (int i = 0; i < totalEnemies; i++) {

      bool valid = false;

      while (!valid) {

        int rx = random(1, DOOM_MAP_WIDTH - 1);
        int ry = random(1, DOOM_MAP_HEIGHT - 1);

        if (mapData[ry][rx] != 0) continue;

        // ✅ Debe estar delante de una pared
        bool nearWall = false;
        if (mapData[ry - 1][rx] == 1) nearWall = true;
        if (mapData[ry + 1][rx] == 1) nearWall = true;
        if (mapData[ry][rx - 1] == 1) nearWall = true;
        if (mapData[ry][rx + 1] == 1) nearWall = true;

        if (!nearWall) continue;

        if ((int)playerX == rx && (int)playerY == ry) continue;

        mapData[ry][rx] = 2;  // enemigo-pared
        valid = true;
      }
    }

    // Reiniciar timer
    levelStartTime = millis();

    // Sonido subida de nivel
    tone(4, 800, 100);
    tone(4, 1200, 120);

    waitingNextLevel = true;  // ✅ entrar en pantalla de transición
    levelChangedNow = true;
    forceRedraw = true;  // ✅ forzar mostrar pantalla LEVEL inmediatamente

    // ✅ Dibujar pantalla LEVEL inmediatamente y salir
    mx.clear();
    drawTextCentered5x7("LEVEL", 30);

    char lvlText[4];
    sprintf(lvlText, "%d", currentLevel);
    drawTextCentered5x7(lvlText, 22);

    mx.update();

    return true;
  }


  // 🔔 Alerta 1 minuto
  if (remaining <= 60000 && !minuteWarned) {
    tone(4, 1000, 80);
    minuteWarned = true;
  }

  // 🔔 Alerta 30 segundos
  if (remaining <= 30000 && !thirtyWarned) {
    tone(4, 1200, 80);
    thirtyWarned = true;
  }

  // ❤️ Latido adaptado a enemigo‑pared (tile 2)
  static unsigned long lastHeartbeat = 0;
  static int heartPhase = 0;

  float minDist = 9999.0f;
  bool enemyFound = false;

  for (int y = 0; y < DOOM_MAP_HEIGHT; y++) {
    for (int x = 0; x < DOOM_MAP_WIDTH; x++) {

      if (mapData[y][x] == 2) {

        enemyFound = true;

        float dx = (x + 0.5f) - playerX;
        float dy = (y + 0.5f) - playerY;
        float d = sqrt(dx * dx + dy * dy);

        if (d < minDist) {
          minDist = d;
        }
      }
    }
  }

  float heartThreshold = 1.5f;

  if (enemyFound && minDist < heartThreshold) {

    unsigned long now = millis();

    if (heartPhase == 0 && now - lastHeartbeat > 3000) {
      tone(4, 120, 80);
      heartPhase = 1;
      lastHeartbeat = now;
    } else if (heartPhase == 1 && now - lastHeartbeat > 120) {
      tone(4, 95, 120);
      heartPhase = 2;
      lastHeartbeat = now;
    } else if (heartPhase == 2 && now - lastHeartbeat > 200) {
      heartPhase = 0;
      lastHeartbeat = now;
    }

  } else {
    heartPhase = 0;
    noTone(4);
  }

  // ✅ ahora usamos variables miembro lastX, lastY, lastAngle, lastFlash
  static bool lastEnemyAlive[MAX_ENEMIES];

  bool anyBlinking = false;
  bool anyAliveChanged = false;

  for (int i = 0; i < totalEnemies; i++) {
    if (enemyBlink[i] > 0) anyBlinking = true;
    if (enemyAlive[i] != lastEnemyAlive[i]) anyAliveChanged = true;
  }

  // ✅ Forzar actualización cuando cambia el segundo del contador
  static int lastSecondGlobal = -1;
  int currentSecondGlobal = remaining / 1000;
  bool secondChanged = (currentSecondGlobal != lastSecondGlobal);
  if (secondChanged) {
    lastSecondGlobal = currentSecondGlobal;
  }

  bool changed =
    (playerX != lastX) || (playerY != lastY) || (playerAngle != lastAngle) || (flashFrames != lastFlash) || (flashFrames > 0) || anyAliveChanged || anyBlinking || levelChangedNow || forceRedraw || shoot || secondChanged;  // ✅ forzar actualización cuando cambia el segundo

  if (changed) {

    render();          // ✅ construir frame 3D en RAM
    drawHUD();         // ✅ ahora HUD debe formar parte del framebuffer
    applyFrameDiff();  // ✅ aplicar TODO junto (3D + HUD)

    if (flashFrames > 0) {
      flashFrames--;
    }

    lastX = playerX;
    lastY = playerY;
    lastAngle = playerAngle;
    lastFlash = flashFrames;
    forceRedraw = false;  // ✅ reset flag
    for (int i = 0; i < totalEnemies; i++) {

      lastEnemyAlive[i] = enemyAlive[i];

      if (enemyBlink[i] > 0) {
        enemyBlink[i]--;
        if (enemyBlink[i] == 0) {
          enemyAlive[i] = false;
        }
      }
    }

    return true;
  }

  // ✅ aunque no haya cambios 3D, no tocar HUD directamente
  return false;
}

void DoomEngine::drawHUD() {

  // ✅ Forzar HUD en módulo 13 (fila superior derecha real)
  // módulo 13 corresponde a y 24‑31 / x 24‑31
  for (int y = 24; y <= 31; y++) {
    for (int x = 24; x <= 31; x++) {
      setFramePixel(x, y, false);
    }
  }

  unsigned long elapsed = millis() - levelStartTime;
  unsigned long remaining = (elapsed >= levelTimeLimit) ? 0 : levelTimeLimit - elapsed;

  int baseX = 25;  // dentro de 24‑31
  int baseY = 31;  // parte más alta real

  // 🔢 Si quedan 9 segundos o menos → mostrar countdown
  if (remaining <= 9000) {

    int sec = remaining / 1000;

    // ✅ NUEVA FUENTE 3x5 (todos ocupan 5 alto x 3 ancho)
    const byte digits[10][5][3] = {
      { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },  //0
      { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } },  //1
      { { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 } },  //2
      { { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } },  //3
      { { 1, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 0, 0, 1 } },  //4 (más alto)
      { { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } },  //5
      { { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },  //6
      { { 1, 1, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 } },  //7 (más alto)
      { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },  //8
      { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } }   //9
    };

    for (int r = 0; r < 5; r++) {
      for (int c = 0; c < 3; c++) {
        if (digits[sec][r][c]) {
          setFramePixel(baseX + c, baseY - r, true);
        }
      }
    }
  } else {
    // ✅ L y número usando misma fuente 3x5, pegados sin espacio

    const byte digits[10][5][3] = {
      { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },  //0
      { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } },  //1
      { { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 } },  //2
      { { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } },  //3
      { { 1, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 0, 0, 1 } },  //4
      { { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } },  //5
      { { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },  //6
      { { 1, 1, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 } },  //7
      { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },  //8
      { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } }   //9
    };

    // L en 3x5
    const byte letterL[5][3] = {
      { 1, 0, 0 },
      { 1, 0, 0 },
      { 1, 0, 0 },
      { 1, 0, 0 },
      { 1, 1, 1 }
    };

    // Dibujar L
    for (int r = 0; r < 5; r++) {
      for (int c = 0; c < 3; c++) {
        if (letterL[r][c]) {
          setFramePixel(baseX + c, baseY - r, true);
        }
      }
    }

    // Dibujar número pegado (sin espacio)
    int lvl = currentLevel;
    int numX = baseX + 3;  // inmediatamente después de la L

    for (int r = 0; r < 5; r++) {
      for (int c = 0; c < 3; c++) {
        if (digits[lvl][r][c]) {
          setFramePixel(numX + c, baseY - r, true);
        }
      }
    }
  }
}

/* ===============================
   ✅ FRAMEBUFFER IMPLEMENTACIÓN
   =============================== */

void DoomEngine::clearFrame() {
  for (int y = 0; y < 32; y++) {
    frameCurrent[y] = 0;
  }
}

void DoomEngine::setFramePixel(int x, int y, bool on) {
  if (x < 0 || x >= 32 || y < 0 || y >= 32) return;

  if (on)
    frameCurrent[y] |= (1UL << x);
  else
    frameCurrent[y] &= ~(1UL << x);
}

void DoomEngine::forceFullRedraw() {

  // ✅ Obliga a reconstruir completamente el próximo frame
  for (int y = 0; y < 32; y++) {
    framePrevious[y] = 0;
  }

  // ✅ También invalidar estado anterior de control
  lastX = -1;
  lastY = -1;
  lastAngle = -1;
  lastFlash = -1;
}

void DoomEngine::applyFrameDiff() {
  for (int y = 0; y < 32; y++) {

    uint32_t diff = frameCurrent[y] ^ framePrevious[y];
    if (diff == 0) continue;

    for (int x = 0; x < 32; x++) {
      if (diff & (1UL << x)) {

        bool on = (frameCurrent[y] & (1UL << x)) != 0;

        if (on)
          pixel32x32(x, y);
        else
          offPixel32x32(x, y);
      }
    }

    framePrevious[y] = frameCurrent[y];
  }
}

void DoomEngine::render() {

  clearFrame();

  // ✅ Datos del enemigo detectado
  float enemyDistanceCentral = -1.0f;
  int enemyStart = 0;
  int enemyEnd = 0;
  int enemyMapX = -1;
  int enemyMapY = -1;
  int enemyRayCol = -1;  // ✅ columna real del rayo que lo vio

  float depthBuffer[32];  // ✅ guardar distancia real por columna
  for (int col = 0; col < 32; col++) {

    float rayAngle = playerAngle - (fov / 2.0f) + ((float)col / 32.0f) * fov;
    float rayRad = degToRad(rayAngle);

    float rayDirX = cos(rayRad);
    float rayDirY = sin(rayRad);

    float distance = 0.0f;
    bool hit = false;
    int hitType = 0;  // ✅ iniciar como vacío real

    float enemyDistance = -1.0f;  // ✅ guardar distancia del enemigo
    int tempEnemyMapX = -1;
    int tempEnemyMapY = -1;

    while (!hit && distance < 8.0f) {

      distance += 0.02f;

      int testX = (int)(playerX + rayDirX * distance);
      int testY = (int)(playerY + rayDirY * distance);

      if (testX < 0 || testX >= DOOM_MAP_WIDTH || testY < 0 || testY >= DOOM_MAP_HEIGHT) {
        hit = true;
        distance = 8.0f;
      } else {

        int tile = mapData[testY][testX];

        // ✅ Si es enemigo, guardar pero NO frenar rayo
        if (tile == 2 && enemyDistance < 0.0f) {
          enemyDistance = distance;
          tempEnemyMapX = testX;
          tempEnemyMapY = testY;
        }

        // ✅ Solo pared real detiene rayo (tile 1)
        if (tile == 1) {
          hit = true;
          hitType = 1;
        }
      }
    }

    // ✅ Corrección de efecto "ojo de pez"
    float correctedDist = distance * cos(degToRad(rayAngle - playerAngle));
    if (correctedDist < 0.01f) correctedDist = 0.01f;

    depthBuffer[col] = correctedDist;  // ✅ guardar profundidad real

    int wallHeight = (int)(32.0f / (correctedDist + 0.1f));
    if (wallHeight > 32) wallHeight = 32;

    int start = 16 - wallHeight / 2;
    int end = 16 + wallHeight / 2;

    // ✅ Dibujar solo si realmente impactó una pared o enemigo (FRAMEBUFFER)
    if (hitType >= 1) {
      for (int y = start; y < end; y++) {
        if (y >= 0 && y < 32) {
          setFramePixel(col, y, true);
        }
      }
    }

    // ✅ Guardar enemigo usando el rayo MÁS cercano al centro (col 16)
    if (enemyDistance > 0.0f && enemyDistance < distance) {

      if (enemyRayCol == -1 || abs(col - 16) < abs(enemyRayCol - 16)) {

        enemyDistanceCentral = enemyDistance;
        enemyStart = start;
        enemyEnd = end;
        enemyMapX = tempEnemyMapX;
        enemyMapY = tempEnemyMapY;
        enemyRayCol = col;
      }
    }
  }

  // ✅ Dibujar sprite enemigo usando SOLO datos del raycast
  if (enemyDistanceCentral > 0.0f && enemyRayCol >= 0) {

    int enemyScreenCol = enemyRayCol;

    if (enemyScreenCol >= 0 && enemyScreenCol < 32) {

      float correctedEnemyDist = enemyDistanceCentral;
      if (correctedEnemyDist < 0.05f)
        correctedEnemyDist = 0.05f;

      // ✅ Z‑buffer real
      if (correctedEnemyDist >= depthBuffer[enemyScreenCol])
        ;  // no dibujar, pero NO salir del render
      else {

        // ✅ (eliminado: ahora usamos depthBuffer)

        int enemyHeight = (int)(32.0f / (correctedEnemyDist + 0.1f));

        // ✅ Calcular altura REAL de la pared en ESA columna
        int wallHeightCol = (int)(32.0f / (depthBuffer[enemyScreenCol] + 0.1f));
        if (wallHeightCol > 32) wallHeightCol = 32;

        int wallStartCol = 16 - wallHeightCol / 2;
        int wallEndCol = 16 + wallHeightCol / 2;

        // ✅ Nunca ocupar más del 80% de ESA pared
        int maxEnemyHeight = wallHeightCol * 0.8f;
        if (enemyHeight > maxEnemyHeight) enemyHeight = maxEnemyHeight;

        // ✅ Tamaño mínimo visible a distancia
        if (enemyHeight < 2) enemyHeight = 2;

        int enemyWidth = enemyHeight * 5 / 7;
        if (enemyWidth < 2) enemyWidth = 2;
        if (enemyWidth > wallHeightCol) enemyWidth = wallHeightCol;

        // ✅ Sprite 12x12 (más detalle cuadrado)
        const byte enemySprite[12][12] = {
          {0,0,1,0,0,1,1,0,0,1,0,0},
          {0,0,1,1,0,1,1,0,1,1,0,0},
          {0,0,1,1,1,1,1,1,1,1,0,0},
          {0,0,0,1,1,1,1,1,1,0,0,0},
          {0,0,1,1,0,1,1,0,1,1,0,0},
          {0,1,0,1,1,1,1,1,1,0,1,0},
          {1,0,0,1,0,1,1,0,1,0,0,1},
          {1,0,0,0,0,1,1,0,0,0,0,1},
          {0,0,0,0,1,1,1,1,0,0,0,0},
          {0,0,0,1,1,1,1,1,1,0,0,0},
          {0,0,0,1,0,0,0,0,1,0,0,0},
          {0,0,1,1,0,0,0,0,1,1,0,0}
        };

        

        // ✅ Pegado correctamente al piso del muro
        int offsetX = enemyScreenCol - enemyWidth / 2;

        // ✅ Pegado al piso REAL de esa columna
        int offsetY = wallEndCol - enemyHeight;

        for (int r = 0; r < enemyHeight; r++) {
          for (int c = 0; c < enemyWidth; c++) {

            // ✅ Reescalar sprite 12x12 al tamaño dinámico
            int srcR = (enemyHeight - 1 - r) * 12 / enemyHeight;
            int srcC = c * 12 / enemyWidth;

            if (enemySprite[srcR][srcC] == 1) {

              int px = offsetX + c;
              int py = offsetY + r;

              if (px >= 0 && px < 32 && py >= 0 && py < 32) {
                setFramePixel(px, py, false);
              }
            }
          }
        }
      }
    }
  }  // ✅ cerrar bloque sprite enemigo

  // 🎯 Mira simple (1 solo punto)
  setFramePixel(16, 16, true);

  // 🔫 Disparo tipo rayo real (recorre el centro de la vista)
  if (flashFrames > 0) {

    float rayRad = degToRad(playerAngle);
    float rayDirX = cos(rayRad);
    float rayDirY = sin(rayRad);

    float dist = 0.0f;

    while (dist < 8.0f) {
      dist += 0.2f;

      int rx = (int)(playerX + rayDirX * dist);
      int ry = (int)(playerY + rayDirY * dist);

      if (rx < 0 || rx >= DOOM_MAP_WIDTH || ry < 0 || ry >= DOOM_MAP_HEIGHT) {
        break;
      }

      // convertir coordenada mapa a pantalla (mini proyección simple)
      int sx = 16 + (int)(rayDirX * dist * 2.0f);
      int sy = 16 + (int)(rayDirY * dist * 2.0f);

      if (sx >= 0 && sx < 32 && sy >= 0 && sy < 32) {
        setFramePixel(sx, sy, true);
      }

      // ✅ Si impacta enemigo (tile 2)
      if (mapData[ry][rx] == 2) {

        tone(4, 180, 60);

        mapData[ry][rx] = 0;  // ✅ eliminar enemigo (no crear pared 3D)

        if (enemiesRemaining > 0) {
          enemiesRemaining--;
        }

        forceFullRedraw();
        flashFrames = 3;

        break;
      }

      if (mapData[ry][rx] == 1) {

        // 💥 Impacto tipo escopetazo (perdigones visuales)
        int ix = 16 + (int)(rayDirX * dist * 2.0f);
        int iy = 16 + (int)(rayDirY * dist * 2.0f);

        // centro fuerte
        if (ix >= 0 && ix < 32 && iy >= 0 && iy < 32) {
          setFramePixel(ix, iy, true);
        }

        // 8 perdigones mezcla ON/OFF (más contraste visual)
        for (int i = 0; i < 8; i++) {
          int ox = random(-3, 4);
          int oy = random(-3, 4);

          int px = ix + ox;
          int py = iy + oy;

          if (px >= 0 && px < 32 && py >= 0 && py < 32) {

            if (i % 2 == 0) {
              setFramePixel(px, py, true);  // pixel encendido
            } else {
              setFramePixel(px, py, false);  // pixel apagado (contraste)
            }
          }
        }

        break;  // detener en impacto
      }
    }

    // flashFrames se decrementa en update()
  }

  // 🔫 Nueva pistola: base 4px + 3 líneas de 2px

  int gunBaseY = 0;
  int offsetY = 0;
  int offsetX = 0;

  if (flashFrames == 3) {
    offsetY = 1;
    offsetX = 1;
  }

  int gunY = gunBaseY + offsetY;
  int gunX = 14 + offsetX;  // un poco más centrada

  // 🔹 3 líneas inferiores de 4 píxeles (base más sólida)
  for (int y = 0; y < 3; y++) {
    for (int i = 0; i < 4; i++) {
      setFramePixel(gunX + i, gunY + y, true);
    }
  }

  // 🔹 3 líneas superiores de 2 píxeles (cañón)
  for (int y = 3; y < 6; y++) {
    setFramePixel(gunX + 1, gunY + y, true);
    setFramePixel(gunX + 2, gunY + y, true);
  }

  // 🔹 Muzzle flash arriba del cañón
  if (flashFrames == 2) {
    setFramePixel(gunX + 1, gunY + 6, true);
    setFramePixel(gunX + 2, gunY + 6, true);
  }

}  // ✅ cerrar render()
