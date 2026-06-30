#include <MD_MAX72xx.h>
#include <SPI.h>
#include "BluetoothSerial.h"
#include <Preferences.h>
#include <esp_system.h>
#include "tetris_music.h"
#include "doom_engine.h"

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 16

#define DATA_PIN 23
#define CLK_PIN 18
#define CS_PIN 5
#define BUZZER_PIN 4


int xPos = 0;  //x horizonte
int yPos = 0;  // y vertical


#define FORWARD 'F'
#define BACKWARD 'B'
#define LEFT 'L'
#define RIGHT 'R'
#define CIRCLE 'C'
#define CROSS 'X'
#define TRIANGLE 'T'
#define SQUARE 'S'
#define START 'A'
#define PAUSE 'P'


// Ultimo comando activo
char currentCommand = 'S';
// Flag de movimiento
bool moving = false;
bool moveForward = false;
bool moveBackward = false;
bool moveLeft = false;
bool moveRight = false;

// ✅ START real para DOOM (global, no local)
bool doomStartPressed = false;
// ✅ TRIANGLE real para DOOM (para LEVEL transition)
bool doomTrianglePressed = false;

Preferences preferences;

// Velocidad/logica existente
int valSpeed = 125;  // ejemplo
int velocidad = 30;  // delay entre pasos en ms

bool test = false;

// =========================
// MODO SNAKE (NO BORRAR NADA EXISTENTE)
// =========================
bool snakeMode = false;  // Snake ahora será lanzado desde menú

// =========================
// SISTEMA DE MENU PRINCIPAL
// =========================

enum SystemState {
  STATE_OFF,
  STATE_MENU,
  STATE_SNAKE,
  STATE_TETRIX,
  STATE_PONG,
  STATE_DOOM,
  STATE_TEST
};

SystemState currentState = STATE_OFF;

int menuIndex = 0;
int valMusic = 1;  // 1 = ON, 0 = OFF

bool menuNeedsRedraw = true;
int lastMenuIndex = -1;
int lastValMusic = -1;

const char *menuItems[] = { "SNAKE", "TET&IS", "PONG", "DOOM", "MUSIC", "TEST", "OFF" };
const int MENU_COUNT = 7;

#define MAX_SNAKE 200
int snakeX[MAX_SNAKE];
int snakeY[MAX_SNAKE];
int snakeLength = 3;
int snakeDirX = 1;
int snakeDirY = 0;
unsigned long lastSnakeMove = 0;
unsigned long snakeInterval = 200;
bool gameOver = false;
bool snakePaused = false;
bool pauseExitSelected = false;  // false = PAUSE, true = EXIT
unsigned long gameOverStart = 0;

bool snakeGameOverDrawn = false;
bool pongGameOverDrawn = false;
bool tetGameOverDrawn = false;

bool snakePauseDrawn = false;
bool pongPauseDrawn = false;
bool testPauseDrawn = false;
bool tetPauseDrawn = false;
bool tetStaticDrawn = false;

// =========================
// PONG
// =========================
int pongBallX = 16;
int pongBallY = 16;
int pongVelX = 1;
int pongVelY = 1;      // empieza hacia arriba
int pongPaddleX = 12;  // jugador abajo
bool pongPaused = false;
int pongLives = 3;
int pongSpeedDelay = 60;
bool pongGameOver = false;
unsigned long pongGameOverStart = 0;
bool pongBallAttached = true;  // pelota pegada a la barra al iniciar

// 🔥 Techo dinámico configurable
int pongReturnCount = 0;
int pongReturnThreshold = 2;  // cambiar este valor
int pongTopOffset = 0;

// =========================
// TETRIX (SISTEMA REAL DE PIEZAS)
// =========================
const int TET_WIDTH = 10;
const int TET_HEIGHT = 16;

int tetGrid[TET_HEIGHT][TET_WIDTH];

int tetPieceX = 3;
int tetPieceY = 0;
int tetPieceType = 0;
int tetNextPieceType = 0;
int tetRotation = 0;

int tetPrevX = 3;
int tetPrevY = 0;
int tetPrevRot = 0;

bool tetGameOver = false;
bool tetPaused = false;
unsigned long tetLastFall = 0;
unsigned long tetFallInterval = 600;
bool tetJustClearedLine = false;
bool tetSkipRenderFrame = false;
bool tetLockedThisFrame = false;


// 7 piezas x 4 rotaciones x 4x4 matriz
const byte tetShapes[7][4][4][4] = {

  // O
  {
    { { 0, 1, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } } },

  // I
  {
    { { 0, 0, 0, 0 },
      { 1, 1, 1, 1 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 0, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 1, 0 } },
    { { 0, 0, 0, 0 },
      { 1, 1, 1, 1 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 0, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 1, 0 } } },

  // T
  {
    { { 0, 1, 0, 0 },
      { 1, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 0, 0 },
      { 0, 1, 1, 0 },
      { 0, 1, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 0, 0, 0 },
      { 1, 1, 1, 0 },
      { 0, 1, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 0, 0 },
      { 1, 1, 0, 0 },
      { 0, 1, 0, 0 },
      { 0, 0, 0, 0 } } },

  // L
  {
    { { 0, 0, 1, 0 },
      { 1, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 0, 0 },
      { 0, 1, 0, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 0, 0, 0 },
      { 1, 1, 1, 0 },
      { 1, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 1, 1, 0, 0 },
      { 0, 1, 0, 0 },
      { 0, 1, 0, 0 },
      { 0, 0, 0, 0 } } },

  // J
  {
    { { 1, 0, 0, 0 },
      { 1, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 1, 0 },
      { 0, 1, 0, 0 },
      { 0, 1, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 0, 0, 0 },
      { 1, 1, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 0, 0 },
      { 0, 1, 0, 0 },
      { 1, 1, 0, 0 },
      { 0, 0, 0, 0 } } },

  // S
  {
    { { 0, 1, 1, 0 },
      { 1, 1, 0, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 0, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 1, 0 },
      { 1, 1, 0, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 1, 0, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 0, 0 } } },

  // Z
  {
    { { 1, 1, 0, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 0, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 1, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 1, 1, 0, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },
    { { 0, 0, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 1, 0, 0 },
      { 0, 0, 0, 0 } } }
};

bool canPlace(int newX, int newY, int newRot) {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {

      if (tetShapes[tetPieceType][newRot][r][c]) {

        int gx = newX + c;
        int gy = newY + r;

        if (gx < 0 || gx >= TET_WIDTH) return false;
        if (gy < 0 || gy >= TET_HEIGHT) return false;

        if (tetGrid[gy][gx]) return false;
      }
    }
  }
  return true;
}

extern MD_MAX72XX mx;
extern int mapa[4][4];

// =========================
// RENDER DIFERENCIAL TETRIX
// =========================

void eraseActivePiece() {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (tetShapes[tetPieceType][tetPrevRot][r][c]) {

        int gx = tetPrevX + c;
        int gy = tetPrevY + r;

        if (gx >= 0 && gx < TET_WIDTH && gy >= 0 && gy < TET_HEIGHT) {

          int px = gx * 2;
          int py = gy * 2;

          // usar misma lógica de mapeo que pixel32x32 pero apagando
          for (int dy = 0; dy < 2; dy++) {
            for (int dx = 0; dx < 2; dx++) {

              int x = px + dx;
              int y = 31 - (py + dy);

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
          }
        }
      }
    }
  }
}

void drawActivePiece() {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (tetShapes[tetPieceType][tetRotation][r][c]) {

        int gx = tetPieceX + c;
        int gy = tetPieceY + r;

        if (gx >= 0 && gx < TET_WIDTH && gy >= 0 && gy < TET_HEIGHT) {

          int px = gx * 2;
          int py = gy * 2;

          pixel32x32(px, 31 - py);
          pixel32x32(px + 1, 31 - py);
          pixel32x32(px, 31 - (py + 1));
          pixel32x32(px + 1, 31 - (py + 1));
        }
      }
    }
  }
}

// =========================
// COMIDA SNAKE (AGREGADO SIN BORRAR NADA)
// =========================
int foodX = 10;
int foodY = 10;

void spawnFood() {

  bool valid = false;

  while (!valid) {
    valid = true;
    foodX = random(0, 32);
    foodY = random(0, 32);

    // Evitar que la comida aparezca sobre la serpiente
    for (int i = 0; i < snakeLength; i++) {
      if (snakeX[i] == foodX && snakeY[i] == foodY) {
        valid = false;
        break;
      }
    }
  }
}

String varName = "Vars_MatrixGame";

void SetSpeed(int speedValue) {
  valSpeed = speedValue;

  // Mapeo ejemplo:
  // mayor speed => menor delay => se mueve mas rapido
  // ajustalo a gusto
  velocidad = map(valSpeed, 0, 255, 120, 10);
  SaveVar("valSpeed", valSpeed);
  Serial.printf("SetSpeed -> valSpeed: %d velocidad: %d ms\n", valSpeed, velocidad);
}

void getAllVars() {
  preferences.begin(varName.c_str(), true);
  // xPos = preferences.getInt("xPos", 0);
  // yPos = preferences.getInt("yPos", 0);
  valSpeed = preferences.getInt("valSpeed", 0);
  valMusic = preferences.getInt("valMusic", 1);
  Serial.printf("Lectura xPos: %d yPos: %d valSpeed:%d valMusic:%d\n", xPos, yPos, valSpeed, valMusic);
  preferences.end();
  delay(50);
}
void SaveVar(String clave, int valor) {
  preferences.begin(varName.c_str(), false);
  preferences.putInt(clave.c_str(), valor);
  Serial.print("Nueva clave: ");
  Serial.print(clave);
  Serial.print(" valor: ");
  Serial.println(valor);
  preferences.end();
}

void SaveCustomVar(int xPos, int yPos) {
  preferences.begin(varName.c_str(), false);
  preferences.putInt("xPos", xPos);
  preferences.putInt("yPos", yPos);

  Serial.printf("Nuevo valor xPos: %d yPos: %d\n", xPos, yPos);
  preferences.end();

  delay(10);
}
BluetoothSerial SerialBT;
//#define USE_PIN // Uncomment this to use PIN during pairing. The pin is specified on the line below
String device_name = "ESP32-BT-Matrix-Led";
const char *pin = "1234";  // Change this to more secure PIN.

MD_MAX72XX mx(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
DoomEngine doom;

// =========================
// MUSICA TETRIS
// =========================
TetrisMusic tetrisMusic(BUZZER_PIN);

int mapa[4][4] = {
  { 1, 2, 3, 4 },
  { 8, 7, 6, 5 },
  { 9, 10, 11, 12 },
  { 16, 15, 14, 13 }
};

bool flipX[17] = {
  false,
  false, false, false, false,
  true, false, false, true,
  false, false, false, false,
  true, true, true, true
};

bool flipY[17] = {
  false,
  false,
  false, false, false,
  true, false, false, true,
  false, false, false, false,
  true, true, true, true
};

int paso = 0;

const int PERIMETRO = 124;
const int DIAG_1 = 32;       // 0,0 -> 31,31
const int LINEA_TOP = 32;    // 31,31 -> 0,31
const int DIAG_2 = 32;       // 0,31 -> 31,0
const int LINEA_FINAL = 32;  // 31,0 -> 0,0

const int PERIMETRO_MODULO = 28;  // perímetro interno 8x8 sin repetir esquinas
const int TOTAL_MODULOS = 16 * PERIMETRO_MODULO;

const int BARRIDO = 32 * 32;  // recorrido vertical en zigzag

const int TOTAL = PERIMETRO + DIAG_1 + LINEA_TOP + DIAG_2 + LINEA_FINAL + TOTAL_MODULOS + BARRIDO;

void pixel32x32(int x, int y) {
  x = constrain(x, 0, 31);
  y = constrain(y, 0, 31);

  // (sin rotación global)

  int fila = y / 8;
  int col = x / 8;

  int xLocal = x % 8;
  int yLocal = y % 8;

  int modulo = mapa[fila][col];

  // =========================
  // ORIENTACION REAL SEGÚN MONTAJE FÍSICO
  // =========================
  // Fila 0 (1-4)   -> normal
  // Fila 1 (5-8)   -> rotados 180°
  // Fila 2 (9-12)  -> normal
  // Fila 3 (13-16) -> rotados 180°
  if (fila == 1 || fila == 3) {
    xLocal = 7 - xLocal;
    yLocal = 7 - yLocal;
  }

  int xReal = (modulo - 1) * 8 + xLocal;
  mx.setPoint(yLocal, xReal, true);
}

void perimetro(int p, int &x, int &y) {
  if (p < 32) {
    x = p;
    y = 0;
  } else if (p < 63) {
    x = 31;
    y = p - 31;
  } else if (p < 94) {
    x = 31 - (p - 63);
    y = 31;
  } else {
    x = 0;
    y = 31 - (p - 94);
  }
}

void diagonalPerimetro(int p, int &x, int &y) {
  if (p < DIAG_1) {
    // 0,0 -> 31,31
    x = p;
    y = p;
  } else if (p < DIAG_1 + LINEA_TOP) {
    // 31,31 -> 0,31
    int q = p - DIAG_1;
    x = 31 - q;
    y = 31;
  } else if (p < DIAG_1 + LINEA_TOP + DIAG_2) {
    // 0,31 -> 31,0
    int q = p - DIAG_1 - LINEA_TOP;
    x = q;
    y = 31 - q;
  } else {
    // 31,0 -> 0,0
    int q = p - DIAG_1 - LINEA_TOP - DIAG_2;
    x = 31 - q;
    y = 0;
  }
}

void perimetroModulo(int p, int &x, int &y) {
  int moduloIndex = p / PERIMETRO_MODULO;  // 0..15
  int pasoLocal = p % PERIMETRO_MODULO;

  int modulo = moduloIndex + 1;  // 1..16

  // encontrar fila y columna del módulo en el mapa
  int fila = -1, col = -1;
  for (int f = 0; f < 4; f++) {
    for (int c = 0; c < 4; c++) {
      if (mapa[f][c] == modulo) {
        fila = f;
        col = c;
      }
    }
  }

  int baseX = col * 8;
  int baseY = fila * 8;

  int lx = 0, ly = 0;

  if (pasoLocal < 8) {  // derecha
    lx = pasoLocal;
    ly = 0;
  } else if (pasoLocal < 14) {  // abajo
    lx = 7;
    ly = pasoLocal - 7;
  } else if (pasoLocal < 21) {  // izquierda
    lx = 7 - (pasoLocal - 14);
    ly = 7;
  } else {  // arriba
    lx = 0;
    ly = 7 - (pasoLocal - 21);
  }

  // Ajuste especial para 7 y 11:
  // como esos módulos ya intercambian ejes en pixel32x32,
  // debemos intercambiar lx/ly aquí también para que visualmente
  // comiencen hacia la derecha como los demás.
  if (modulo == 7 || modulo == 11) {
    int tmp = lx;
    lx = ly;
    ly = tmp;
  }

  x = baseX + lx;
  y = baseY + ly;
}

void barridoVertical(int p, int &x, int &y) {
  int col = p / 32;   // 0..31
  int fila = p % 32;  // 0..31

  if (col % 2 == 0) {
    // columnas pares: subir (0→31)
    x = col;
    y = fila;
  } else {
    // columnas impares: bajar (31→0)
    x = col;
    y = 31 - fila;
  }

  // Compensación para módulos 7 y 11 (intercambio interno de ejes)
  int filaMod = y / 8;
  int colMod = x / 8;
  int modulo = mapa[filaMod][colMod];

  if (modulo == 7 || modulo == 11) {
    int baseX = colMod * 8;
    int baseY = filaMod * 8;

    int lx = x - baseX;
    int ly = y - baseY;

    // intercambiar ejes para neutralizar el swap de pixel32x32
    int tmp = lx;
    lx = ly;
    ly = tmp;

    x = baseX + lx;
    y = baseY + ly;
  }
}

void puntoRuta(int p, int &x, int &y) {
  int bloque1 = PERIMETRO;
  int bloque2 = bloque1 + DIAG_1 + LINEA_TOP + DIAG_2 + LINEA_FINAL;
  int bloque3 = bloque2 + TOTAL_MODULOS;

  if (p < bloque1) {
    perimetro(p, x, y);
  } else if (p < bloque2) {
    diagonalPerimetro(p - bloque1, x, y);
  } else if (p < bloque3) {
    perimetroModulo(p - bloque2, x, y);
  } else {
    barridoVertical(p - bloque3, x, y);
  }
}

void setup() {
  Serial.printf("Reset reason: %d\n", esp_reset_reason());
  Serial.printf("Heap: %u\n", ESP.getFreeHeap());

  Serial.begin(115200);
  delay(1000);
  Serial.println("Init...");
  getAllVars();

  SetSpeed(valSpeed);
  SerialBT.begin(device_name);
  delay(1000);
  //Bluetooth device name
  Serial.printf("The device with name \"%s\" is started.\nNow you can pair it with Bluetooth!\n", device_name.c_str());
  //Serial.printf("The device with name \"%s\" and MAC address %s is started.\nNow you can pair it with Bluetooth!\n", device_name.c_str(), SerialBT.getMacString());  // Use this after the MAC method is implemented

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  mx.begin();
  mx.control(MD_MAX72XX::SHUTDOWN, false);
  mx.control(MD_MAX72XX::INTENSITY, 2);
  // mx.clear();  // eliminado para render diferencial

  // =========================
  // BOOT INDICATOR
  // =========================
  pixel32x32(0, 0);
  mx.update();
  tone(BUZZER_PIN, 1000, 80);
  delay(100);
  tone(BUZZER_PIN, 1500, 120);
  delay(150);
  mx.clear();
  mx.update();

  Serial.printf("Heap despues: %u\n", ESP.getFreeHeap());
#ifdef USE_PIN
  SerialBT.setPin(pin);
  Serial.println("Using PIN");
#endif
  PrintLocalMac();
}

void PrintLocalMac() {
  String mac_str = SerialBT.getBtAddressString();  // Copy the string
  Serial.print("The BT mac address using is: ");
  Serial.println(mac_str.c_str());
}
void initSnakeGame() {
  snakeLength = 3;
  snakeX[0] = 16;
  snakeY[0] = 16;
  snakeX[1] = 15;
  snakeY[1] = 16;
  snakeX[2] = 14;
  snakeY[2] = 16;
  snakeDirX = 1;
  snakeDirY = 0;

  spawnFood();
}

void updateSnakeDirectionFromJoystick() {

  int newDirX = snakeDirX;
  int newDirY = snakeDirY;

  // Corregimos eje vertical (arriba realmente es +Y en tu matriz)
  if (moveForward && !moveBackward) {
    newDirX = 0;
    newDirY = 1;  // antes estaba invertido
  } else if (moveBackward && !moveForward) {
    newDirX = 0;
    newDirY = -1;  // antes estaba invertido
  } else if (moveLeft && !moveRight) {
    newDirX = -1;
    newDirY = 0;
  } else if (moveRight && !moveLeft) {
    newDirX = 1;
    newDirY = 0;
  }

  // =========================
  // BLOQUEO GIRO 180°
  // =========================
  // No permitir invertir dirección directamente
  if (!(newDirX == -snakeDirX && newDirY == -snakeDirY)) {
    snakeDirX = newDirX;
    snakeDirY = newDirY;
  }
}

void moveSnakeGame() {

  if (gameOver) return;

  if (millis() - lastSnakeMove < snakeInterval) return;
  lastSnakeMove = millis();

  int nextX = snakeX[0] + snakeDirX;
  int nextY = snakeY[0] + snakeDirY;

  // =========================
  // MUERTE POR PARED
  // =========================
  if (nextX < 0 || nextX > 31 || nextY < 0 || nextY > 31) {
    gameOver = true;
    gameOverStart = millis();

    // Sonido Game Over (melodía descendente retro)
    tone(BUZZER_PIN, 800, 150);
    delay(160);
    tone(BUZZER_PIN, 600, 150);
    delay(160);
    tone(BUZZER_PIN, 400, 250);

    return;
  }

  // =========================
  // DETECCION REAL DE COLISION
  // =========================
  for (int i = 0; i < snakeLength; i++) {
    if (snakeX[i] == nextX && snakeY[i] == nextY) {
      gameOver = true;
      gameOverStart = millis();

      // Sonido Game Over (melodía descendente retro)
      tone(BUZZER_PIN, 800, 150);
      delay(160);
      tone(BUZZER_PIN, 600, 150);
      delay(160);
      tone(BUZZER_PIN, 400, 250);

      return;
    }
  }

  // mover cuerpo
  for (int i = snakeLength - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }

  snakeX[0] = nextX;
  snakeY[0] = nextY;

  // =========================
  // CRECIMIENTO + VELOCIDAD
  // =========================
  if (snakeX[0] == foodX && snakeY[0] == foodY) {
    if (snakeLength < MAX_SNAKE - 1) {
      snakeLength++;
    }

    // Sonido al comer
    tone(BUZZER_PIN, 1200, 80);

    spawnFood();

    // Aumentar velocidad gradualmente
    if (snakeInterval > 60) {
      snakeInterval -= 10;
    }
  }
}

void drawSnakeGame() {
  mx.clear();
  for (int i = 0; i < snakeLength; i++) {
    pixel32x32(snakeX[i], snakeY[i]);
  }

  // Dibujar comida
  pixel32x32(foodX, foodY);

  mx.update();
}

/* ========================
   FUENTE 5x7 MINIMA
   ======================== */

struct FontChar {
  char c;
  uint8_t data[5];
};

const FontChar font5x7[] = {
  // A-Z
  { 'A', { 0x7E, 0x11, 0x11, 0x11, 0x7E } },
  { 'B', { 0x7F, 0x49, 0x49, 0x49, 0x36 } },
  { 'C', { 0x3E, 0x41, 0x41, 0x41, 0x22 } },
  { 'D', { 0x7F, 0x41, 0x41, 0x22, 0x1C } },
  { 'E', { 0x7F, 0x49, 0x49, 0x49, 0x41 } },
  { 'F', { 0x7F, 0x09, 0x09, 0x09, 0x01 } },
  { 'G', { 0x3E, 0x41, 0x49, 0x49, 0x3A } },
  { 'H', { 0x7F, 0x08, 0x08, 0x08, 0x7F } },
  { 'I', { 0x41, 0x41, 0x7F, 0x41, 0x41 } },
  { 'J', { 0x20, 0x40, 0x41, 0x3F, 0x01 } },
  { 'K', { 0x7F, 0x08, 0x14, 0x22, 0x41 } },
  { 'L', { 0x7F, 0x40, 0x40, 0x40, 0x40 } },
  { 'M', { 0x7F, 0x02, 0x04, 0x02, 0x7F } },
  { 'N', { 0x7F, 0x04, 0x08, 0x10, 0x7F } },
  { 'O', { 0x3E, 0x41, 0x41, 0x41, 0x3E } },
  { 'P', { 0x7F, 0x09, 0x09, 0x09, 0x06 } },
  { 'Q', { 0x3E, 0x41, 0x51, 0x21, 0x5E } },
  { 'R', { 0x7F, 0x09, 0x19, 0x29, 0x46 } },
  // '&' = R invertida (para escribir TET&IS)
  { '&', { 0x46, 0x29, 0x19, 0x09, 0x7F } },
  { 'S', { 0x26, 0x49, 0x49, 0x49, 0x32 } },
  { 'T', { 0x01, 0x01, 0x7F, 0x01, 0x01 } },
  { 'U', { 0x3F, 0x40, 0x40, 0x40, 0x3F } },
  { 'V', { 0x1F, 0x20, 0x40, 0x20, 0x1F } },
  { 'W', { 0x7F, 0x20, 0x18, 0x20, 0x7F } },
  { 'X', { 0x63, 0x14, 0x08, 0x14, 0x63 } },
  { 'Y', { 0x03, 0x04, 0x78, 0x04, 0x03 } },
  { 'Z', { 0x61, 0x51, 0x49, 0x45, 0x43 } },

  // 0-9
  { '0', { 0x3E, 0x45, 0x49, 0x51, 0x3E } },
  { '1', { 0x00, 0x41, 0x7F, 0x40, 0x00 } },
  { '2', { 0x42, 0x61, 0x51, 0x49, 0x46 } },
  { '3', { 0x21, 0x41, 0x45, 0x4B, 0x31 } },
  { '4', { 0x18, 0x14, 0x12, 0x7F, 0x10 } },
  { '5', { 0x27, 0x45, 0x45, 0x45, 0x39 } },
  { '6', { 0x3C, 0x4A, 0x49, 0x49, 0x30 } },
  { '7', { 0x01, 0x71, 0x09, 0x05, 0x03 } },
  { '8', { 0x36, 0x49, 0x49, 0x49, 0x36 } },
  { '9', { 0x06, 0x49, 0x49, 0x29, 0x1E } },

  { ' ', { 0x00, 0x00, 0x00, 0x00, 0x00 } }
};

const int FONT_COUNT = sizeof(font5x7) / sizeof(FontChar);

const uint8_t *getFontData(char c) {
  for (int i = 0; i < FONT_COUNT; i++) {
    if (font5x7[i].c == c) return font5x7[i].data;
  }
  return font5x7[FONT_COUNT - 1].data;  // espacio
}

void drawChar5x7(char c, int x, int yTop) {
  const uint8_t *bitmap = getFontData(c);

  for (int col = 0; col < 5; col++) {
    for (int row = 0; row < 7; row++) {
      if (bitmap[col] & (1 << row)) {
        pixel32x32(x + col, yTop - row);
      }
    }
  }
}

int getTextWidth5x7(const char *text) {
  int width = 0;
  while (*text) {
    if (*text == ' ')
      width += 3;  // espacio real más angosto
    else
      width += 6;  // 5 px + 1 separación
    text++;
  }
  return width - 2;
}

void drawText5x7(const char *text, int x, int yTop) {
  while (*text) {
    drawChar5x7(*text, x, yTop);

    if (*text == ' ')
      x += 3;  // espacio más corto
    else
      x += 6;  // 5 px + 1 separación

    text++;
  }
}

void drawTextCentered5x7(const char *text, int yTop) {
  int width = getTextWidth5x7(text);
  int startX = (32 - width) / 2;
  drawText5x7(text, startX, yTop);
}

/* ========================
   GAME OVER
   ======================== */

void drawGameOverAnimation() {

  mx.clear();

  // Parte superior real (recordar origen abajo)
  drawTextCentered5x7("GAME", 30);
  drawTextCentered5x7("OVER", 22);

  mx.update();
}

void snakeGameLoop() {

  if (gameOver) {

    if (!snakeGameOverDrawn) {
      mx.clear();
      drawTextCentered5x7("GAME", 30);
      drawTextCentered5x7("OVER", 22);
      mx.update();
      snakeGameOverDrawn = true;
    }

    return;  // espera START manual
  }

  if (snakePaused) {

    if (!snakePauseDrawn) {
      mx.clear();

      if (pauseExitSelected)
        drawTextCentered5x7("EXIT", 30);
      else
        drawTextCentered5x7("PAUSE", 30);

      mx.update();
      snakePauseDrawn = true;
    }

    return;
  }

  updateSnakeDirectionFromJoystick();
  moveSnakeGame();
  drawSnakeGame();
}

void loop() {

  if (Serial.available()) {
    SerialBT.write(Serial.read());
  }
  // BT → ESP32
  readCommands();
  updateMovement();


  // =========================
  // SISTEMA PRINCIPAL POR ESTADOS
  // =========================

  if (currentState == STATE_OFF) {

    static unsigned long lastBlink = 0;
    static bool pixelOn = false;
    static bool lastState = false;

    if (millis() - lastBlink > 500) {
      lastBlink = millis();
      pixelOn = !pixelOn;
    }

    // ✅ Solo redibujar cuando realmente cambia el estado
    if (pixelOn != lastState) {

      mx.clear();

      if (pixelOn) {
        pixel32x32(0, 0);  // esquina inferior izquierda
      }

      mx.update();
      lastState = pixelOn;
    }
  } else if (currentState == STATE_MENU) {

    // Redibujar solo si cambió algo
    if (menuNeedsRedraw || menuIndex != lastMenuIndex || valMusic != lastValMusic) {

      mx.clear();
      drawTextCentered5x7("SELECT", 30);

      // MUSIC ahora está en índice 4
      if (menuIndex == 4) {
        if (valMusic)
          drawTextCentered5x7("MUS ON", 20);
        else
          drawTextCentered5x7("MUS OFF", 20);
      } else {
        drawTextCentered5x7(menuItems[menuIndex], 20);
      }

      mx.update();

      lastMenuIndex = menuIndex;
      lastValMusic = valMusic;
      menuNeedsRedraw = false;
    }
  } else if (currentState == STATE_SNAKE) {
    snakeMode = true;
    snakeGameLoop();
  } else if (currentState == STATE_TETRIX) {

    // actualizar música Tetris solo si está habilitada
    if (valMusic)
      tetrisMusic.update();

    if (tetGameOver) {
      tetrisMusic.stop();

      if (!tetGameOverDrawn) {
        mx.clear();
        drawTextCentered5x7("GAME", 30);
        drawTextCentered5x7("OVER", 22);
        mx.update();
        tetGameOverDrawn = true;
      }

      return;
    }

    if (tetPaused) {
      tetrisMusic.pause();

      if (!tetPauseDrawn) {
        mx.clear();
        if (pauseExitSelected)
          drawTextCentered5x7("EXIT", 30);
        else
          drawTextCentered5x7("PAUSE", 30);
        mx.update();
        tetPauseDrawn = true;
      }

      return;
    } else {
      tetPauseDrawn = false;
      tetrisMusic.resume();
    }

    // movimiento lateral profesional
    static unsigned long lastMoveSide = 0;
    if (millis() - lastMoveSide > 120) {

      // movimiento lateral normal
      if (moveLeft) {
        if (canPlace(tetPieceX - 1, tetPieceY, tetRotation))
          tetPieceX--;
        lastMoveSide = millis();
      }

      if (moveRight) {
        if (canPlace(tetPieceX + 1, tetPieceY, tetRotation))
          tetPieceX++;
        lastMoveSide = millis();
      }
    }

    // rotación con TRIANGLE
    static unsigned long lastRotate = 0;
    if (moveForward == false && moveBackward == false) {
      // no usar aquí
    }
    if (millis() - lastRotate > 180) {
      if (SerialBT.available() == 0) {
        // nada
      }
    }

    // caída rápida con flecha abajo (soft drop)
    if (moveBackward) {
      if (canPlace(tetPieceX, tetPieceY + 1, tetRotation)) {
        tetPieceY++;
      }
    }

    // caída automática profesional
    if (millis() - tetLastFall > tetFallInterval) {
      tetLastFall = millis();

      if (canPlace(tetPieceX, tetPieceY + 1, tetRotation)) {
        tetPieceY++;
      } else {

        tetLockedThisFrame = true;

        // sonido pieza toca fondo (grave retro)
        tone(BUZZER_PIN, 300, 120);

        // fijar pieza completa 4x4 en el grid lógico
        for (int r = 0; r < 4; r++)
          for (int c = 0; c < 4; c++)
            if (tetShapes[tetPieceType][tetRotation][r][c]) {
              int gx = tetPieceX + c;
              int gy = tetPieceY + r;
              if (gy >= 0 && gy < TET_HEIGHT && gx >= 0 && gx < TET_WIDTH)
                tetGrid[gy][gx] = 1;
            }

        // =========================
        // ELIMINACIÓN DE LÍNEAS
        // =========================
        for (int row = 0; row < 16; row++) {

          bool full = true;
          for (int col = 0; col < 10; col++) {
            if (!tetGrid[row][col]) {
              full = false;
              break;
            }
          }

          if (full) {

            // titilar apagando SOLO la línea (sin borrar todo)
            for (int blink = 0; blink < 3; blink++) {

              mx.clear();

              // dibujar todo MENOS la línea que va a desaparecer
              for (int y2 = 0; y2 < 16; y2++) {
                if (y2 == row) continue;

                for (int x2 = 0; x2 < 10; x2++) {
                  if (tetGrid[y2][x2]) {
                    int px2 = x2 * 2;
                    int py2 = y2 * 2;
                    pixel32x32(px2, 31 - py2);
                    pixel32x32(px2 + 1, 31 - py2);
                    pixel32x32(px2, 31 - (py2 + 1));
                    pixel32x32(px2 + 1, 31 - (py2 + 1));
                  }
                }
              }

              // 🔥 redibujar línea divisoria
              for (int yLine = 0; yLine < 32; yLine++) {
                pixel32x32(20, 31 - yLine);
              }

              // 🔥 redibujar preview actual
              int previewOffsetX = 22;
              int previewOffsetY = 4;
              for (int r2 = 0; r2 < 4; r2++) {
                for (int c2 = 0; c2 < 4; c2++) {
                  if (tetShapes[tetNextPieceType][0][r2][c2]) {
                    int px2 = previewOffsetX + c2 * 2;
                    int py2 = previewOffsetY + r2 * 2;
                    pixel32x32(px2, 31 - py2);
                    pixel32x32(px2 + 1, 31 - py2);
                    pixel32x32(px2, 31 - (py2 + 1));
                    pixel32x32(px2 + 1, 31 - (py2 + 1));
                  }
                }
              }

              mx.update();
              delay(80);

              // volver a dibujar todo (incluyendo la línea)
              mx.clear();

              for (int y2 = 0; y2 < 16; y2++) {
                for (int x2 = 0; x2 < 10; x2++) {
                  if (tetGrid[y2][x2]) {
                    int px2 = x2 * 2;
                    int py2 = y2 * 2;
                    pixel32x32(px2, 31 - py2);
                    pixel32x32(px2 + 1, 31 - py2);
                    pixel32x32(px2, 31 - (py2 + 1));
                    pixel32x32(px2 + 1, 31 - (py2 + 1));
                  }
                }
              }

              // 🔥 redibujar línea divisoria
              for (int yLine = 0; yLine < 32; yLine++) {
                pixel32x32(20, 31 - yLine);
              }

              // 🔥 redibujar preview
              for (int r2 = 0; r2 < 4; r2++) {
                for (int c2 = 0; c2 < 4; c2++) {
                  if (tetShapes[tetNextPieceType][0][r2][c2]) {
                    int px2 = previewOffsetX + c2 * 2;
                    int py2 = previewOffsetY + r2 * 2;
                    pixel32x32(px2, 31 - py2);
                    pixel32x32(px2 + 1, 31 - py2);
                    pixel32x32(px2, 31 - (py2 + 1));
                    pixel32x32(px2 + 1, 31 - (py2 + 1));
                  }
                }
              }

              mx.update();
              delay(80);
            }

            // sonido al eliminar línea
            tone(BUZZER_PIN, 1500, 120);

            // borrar línea definitivamente (mover hacia abajo)
            for (int y2 = row; y2 > 0; y2--)
              for (int col = 0; col < 10; col++)
                tetGrid[y2][col] = tetGrid[y2 - 1][col];

            for (int col = 0; col < 10; col++)
              tetGrid[0][col] = 0;

            // 🔥 Redibujar grid completo una sola vez para limpiar restos físicos
            mx.clear();
            for (int yy = 0; yy < 16; yy++) {
              for (int xx = 0; xx < 10; xx++) {
                if (tetGrid[yy][xx]) {
                  int px3 = xx * 2;
                  int py3 = yy * 2;
                  pixel32x32(px3, 31 - py3);
                  pixel32x32(px3 + 1, 31 - py3);
                  pixel32x32(px3, 31 - (py3 + 1));
                  pixel32x32(px3 + 1, 31 - (py3 + 1));
                }
              }
            }
            mx.update();
            tetSkipRenderFrame = true;  // 🔥 saltar render diferencial este frame
          }
        }

        // nueva pieza
        tetPieceType = tetNextPieceType;
        tetNextPieceType = random(0, 7);  // 7 piezas reales

        tetPieceX = 3;
        tetPieceY = 0;
        tetRotation = 0;

        // sincronizar prev para que NO borre lo que quedó fijo
        tetPrevX = tetPieceX;
        tetPrevY = tetPieceY;
        tetPrevRot = tetRotation;

        tetStaticDrawn = false;  // forzar redibujo preview y línea

        // game over si no puede colocarse
        if (!canPlace(tetPieceX, tetPieceY, tetRotation)) {
          tetGameOver = true;

          // sonido GAME OVER Tetrix (descendente retro)
          tone(BUZZER_PIN, 700, 120);
          delay(130);
          tone(BUZZER_PIN, 500, 150);
          delay(160);
          tone(BUZZER_PIN, 300, 250);
        }
      }
    }

    // =========================
    // RENDER DIFERENCIAL REAL
    // apagar TODOS los pixeles de la posición anterior
    // prender TODOS los pixeles de la nueva posición
    // =========================

    // 🔥 si acabamos de eliminar línea,
    // no ejecutar render diferencial en este frame
    bool pieceChanged =
      (tetPieceX != tetPrevX) || (tetPieceY != tetPrevY) || (tetRotation != tetPrevRot);

    if (!tetSkipRenderFrame) {

      if (!tetLockedThisFrame && pieceChanged) {
        // solo borrar si realmente se movió y NO se acaba de fijar
        eraseActivePiece();
      }

      drawActivePiece();

    } else {
      drawActivePiece();
      tetSkipRenderFrame = false;
    }

    tetLockedThisFrame = false;

    tetPrevX = tetPieceX;
    tetPrevY = tetPieceY;
    tetPrevRot = tetRotation;

    // =========================
    // PREVIEW + LINEA LIMITE (dibujar una sola vez)
    // =========================
    if (!tetStaticDrawn) {

      int previewOffsetX = 22;
      int previewOffsetY = 4;

      // 🔥 borrar completamente el área del preview (8x8 bloques lógicos = 8x8 px reales)
      for (int py = previewOffsetY; py < previewOffsetY + 8; py++) {
        for (int px = previewOffsetX; px < previewOffsetX + 8; px++) {

          int x = px;
          int y = 31 - py;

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
      }

      // dibujar nueva ficha preview
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {

          if (tetShapes[tetNextPieceType][0][r][c]) {

            int px = previewOffsetX + c * 2;
            int py = previewOffsetY + r * 2;

            pixel32x32(px, 31 - py);
            pixel32x32(px + 1, 31 - py);
            pixel32x32(px, 31 - (py + 1));
            pixel32x32(px + 1, 31 - (py + 1));
          }
        }
      }

      // redibujar línea límite
      for (int yLine = 0; yLine < 32; yLine++) {
        pixel32x32(20, 31 - yLine);
      }

      tetStaticDrawn = true;
    }

    mx.update();
  } else if (currentState == STATE_PONG) {

    if (pongGameOver) {

      if (!pongGameOverDrawn) {
        mx.clear();
        drawTextCentered5x7("GAME", 30);
        drawTextCentered5x7("OVER", 22);
        mx.update();
        pongGameOverDrawn = true;
      }

      return;  // espera START manual
    }

    if (pongPaused) {

      if (!pongPauseDrawn) {
        mx.clear();
        if (pauseExitSelected)
          drawTextCentered5x7("EXIT", 30);
        else
          drawTextCentered5x7("PAUSE", 30);
        mx.update();
        pongPauseDrawn = true;
      }

      return;
    }

    mx.clear();

    // mover paddle con L/R (horizontal abajo)
    if (moveLeft && pongPaddleX > 0) pongPaddleX--;
    if (moveRight && pongPaddleX < 25) pongPaddleX++;

    // si la pelota está pegada a la barra
    if (pongBallAttached) {
      pongBallX = pongPaddleX + 3;  // centro de la barra
      pongBallY = 1;
    } else {
      // mover pelota (velocidad vectorial)
      pongBallX += pongVelX;
      pongBallY += pongVelY;
    }

    // rebote paredes laterales
    if (pongBallX <= 0 || pongBallX >= 31) {
      pongVelX *= -1;
    }

    // rebote techo dinámico
    int dynamicTop = 31 - pongTopOffset;

    if (pongBallY >= dynamicTop) {
      pongVelY = -1;
      tone(BUZZER_PIN, 900, 30);
    }

    // rebote paddle abajo (y=0) SOLO si la pelota está en juego
    if (!pongBallAttached && pongBallY <= 1) {
      if (pongBallX >= pongPaddleX && pongBallX <= pongPaddleX + 6) {

        int center = pongPaddleX + 3;
        int distance = pongBallX - center;

        if (distance < -2) pongVelX = -2;
        else if (distance < 0) pongVelX = -1;
        else if (distance == 0) pongVelX = (random(0, 2) ? 1 : -1);
        else if (distance <= 2) pongVelX = 1;
        else pongVelX = 2;

        pongVelY = 1;
        tone(BUZZER_PIN, 1200, 30);

        // ✅ contador de devoluciones
        pongReturnCount++;
        if (pongReturnCount >= pongReturnThreshold) {
          pongReturnCount = 0;
          pongTopOffset++;  // bajar techo 1 pixel

          // ✅ si el techo llega demasiado abajo → GAME OVER
          int dynamicTopCheck = 31 - pongTopOffset;
          if (dynamicTopCheck <= 2) {
            pongGameOver = true;
          }
        }

        if (pongSpeedDelay > 20) pongSpeedDelay -= 2;
      } else {
        pongLives--;
        tone(BUZZER_PIN, 200, 200);

        pongBallAttached = true;
        pongBallX = pongPaddleX + 3;
        pongBallY = 1;
        pongVelX = 0;
        pongVelY = 1;
        pongSpeedDelay = 60;

        if (pongLives <= 0) {
          pongGameOver = true;

          tone(BUZZER_PIN, 600, 120);
          delay(130);
          tone(BUZZER_PIN, 400, 150);
          delay(160);
          tone(BUZZER_PIN, 250, 250);
        }
      }
    }

    // dibujar techo dinámico SOLO si ya bajó al menos 1
    if (pongTopOffset > 0) {
      for (int x = 0; x < 32; x++) {
        pixel32x32(x, 31 - pongTopOffset);
      }
    }

    // dibujar paddle abajo real (y=0)
    for (int i = 0; i < 7; i++)
      pixel32x32(pongPaddleX + i, 0);

    // dibujar pelota
    pixel32x32(pongBallX, pongBallY);

    // dibujar vidas arriba derecha
    char livesText[4];
    sprintf(livesText, "%d", pongLives);

    int textWidth = getTextWidth5x7(livesText);
    int startX = 32 - textWidth;

    drawText5x7(livesText, startX, 31);

    mx.update();
    delay(pongSpeedDelay);
  } else if (currentState == STATE_DOOM) {

    bool didRender = doom.update(
      moveForward,
      moveBackward,
      moveLeft,
      moveRight,
      doomTrianglePressed,
      doomStartPressed,
      false);

    // ✅ reset flancos
    doomStartPressed = false;
    doomTrianglePressed = false;

    if (didRender) {
      mx.update();
    }

    if (doom.shouldExit()) {
      noTone(BUZZER_PIN);
      currentState = STATE_MENU;
      menuNeedsRedraw = true;
    }
  } else if (currentState == STATE_TEST) {

    if (snakePaused) {

      if (!testPauseDrawn) {
        mx.clear();
        if (pauseExitSelected)
          drawTextCentered5x7("EXIT", 30);
        else
          drawTextCentered5x7("PAUSE", 30);
        mx.update();
        testPauseDrawn = true;
      }

      return;
    }

    testPauseDrawn = false;
    testPant();
  }
}

void testAllLeds(int intens) {

  mx.control(MD_MAX72XX::INTENSITY, intens);

  for (int y = 0; y < 32; y++) {
    for (int x = 0; x < 32; x++) {
      pixel32x32(x, y);
    }
  }

  mx.update();

  // Espera NO bloqueante de 2 segundos
  unsigned long start = millis();
  while (millis() - start < 2000) {

    readCommands();  // permitir responder a pause
    updateMovement();

    if (snakePaused) return;  // salir inmediatamente si pausa

    delay(5);  // pequeño respiro CPU
  }
}

bool testFullTestDone = false;  // ✅ estado reiniciable

void testPant() {
  static int lastX = -1;
  static int lastY = -1;

  if (!testFullTestDone) {
    mx.clear();
    testAllLeds(1);
    mx.clear();
    mx.update();
    testFullTestDone = true;
    lastX = -1;
    lastY = -1;
  }

  mx.control(MD_MAX72XX::INTENSITY, 1);

  int x, y;
  puntoRuta(paso, x, y);

  // ✅ apagar pixel anterior SOLO en modo TEST
  if (lastX != -1 && lastY != -1) {
    int fila = lastY / 8;
    int col = lastX / 8;

    int xLocal = lastX % 8;
    int yLocal = lastY % 8;

    int modulo = mapa[fila][col];

    if (fila == 1 || fila == 3) {
      xLocal = 7 - xLocal;
      yLocal = 7 - yLocal;
    }

    int xReal = (modulo - 1) * 8 + xLocal;
    mx.setPoint(yLocal, xReal, false);
  }

  // ✅ prender nuevo pixel
  pixel32x32(x, y);

  mx.update();

  lastX = x;
  lastY = y;

  paso++;
  if (paso >= TOTAL) paso = 0;

  delay(50);
}
/* 
NO BORRAR:
F = adelante
B = atrás
L = izquierda
R = derecha
G = adelante-izquierda
H = adelante-derecha
I = atrás-izquierda
J = atrás-derecha
S = stop
*/

void readCommands() {
  while (SerialBT.available() > 0) {
    char command = SerialBT.read();
    //Serial.printf("command: '%c'\n", command);

    switch (command) {
      // Movimiento: press
      case 'F':

        if ((snakePaused && currentState == STATE_SNAKE) || (pongPaused && currentState == STATE_PONG) || (tetPaused && currentState == STATE_TETRIX) || (snakePaused && currentState == STATE_TEST)) {

          pauseExitSelected = !pauseExitSelected;

          // forzar redibujo visual según juego
          if (currentState == STATE_SNAKE) snakePauseDrawn = false;
          if (currentState == STATE_PONG) pongPauseDrawn = false;
          if (currentState == STATE_TEST) testPauseDrawn = false;
          if (currentState == STATE_TETRIX) tetPauseDrawn = false;

          // sonido toggle PAUSE / EXIT
          tone(BUZZER_PIN, 1400, 40);
        } else if (currentState == STATE_MENU) {
          menuIndex--;
          if (menuIndex < 0) menuIndex = MENU_COUNT - 1;

          // sonido navegación menú (arriba)
          tone(BUZZER_PIN, 1200, 40);
        } else {
          moveForward = true;
          //  Serial.println("empiezo a moverme hacia adelante");
        }
        break;

      case 'B':

        if ((snakePaused && currentState == STATE_SNAKE) || (pongPaused && currentState == STATE_PONG) || (tetPaused && currentState == STATE_TETRIX) || (snakePaused && currentState == STATE_TEST)) {

          pauseExitSelected = !pauseExitSelected;

          // forzar redibujo visual según juego
          if (currentState == STATE_SNAKE) snakePauseDrawn = false;
          if (currentState == STATE_PONG) pongPauseDrawn = false;
          if (currentState == STATE_TEST) testPauseDrawn = false;
          if (currentState == STATE_TETRIX) tetPauseDrawn = false;

          // sonido toggle PAUSE / EXIT
          tone(BUZZER_PIN, 1400, 40);
        } else if (currentState == STATE_MENU) {
          menuIndex++;
          if (menuIndex >= MENU_COUNT) menuIndex = 0;

          // sonido navegación menú (abajo)
          tone(BUZZER_PIN, 900, 40);
        } else {
          moveBackward = true;
          //  Serial.println("empiezo a moverme hacia atras");
        }
        break;

      case 'L':
        moveLeft = true;
        //Serial.println("empiezo a moverme hacia la izquierda");
        break;

      case 'R':
        moveRight = true;
        // Serial.println("empiezo a moverme hacia la derecha");
        break;

      // Movimiento: release
      case 'f':
        moveForward = false;
        //Serial.println("dejo de moverme hacia adelante");
        break;

      case 'b':
        moveBackward = false;
        //Serial.println("dejo de moverme hacia atras");
        break;

      case 'l':
        moveLeft = false;
        //Serial.println("dejo de moverme hacia la izquierda");
        break;

      case 'r':
        moveRight = false;
        //Serial.println("dejo de moverme hacia la derecha");
        break;

      // Acciones: press
      case 'S':
        //Serial.println("cuadrado");
        break;

      case 'T':

        // 🔫 TRIANGLE en DOOM
        if (currentState == STATE_DOOM) {

          // ✅ Disparo inmediato (no depender del timing de update)
          doom.requestShoot();

          // ✅ También mantener flag para LEVEL transition
          doomTrianglePressed = true;
        }

        // Lanzar pelota en Pong
        else if (currentState == STATE_PONG && pongBallAttached) {

          pongBallAttached = false;

          int center = pongPaddleX + 3;
          int distance = pongBallX - center;

          if (distance < -2) pongVelX = -2;
          else if (distance < 0) pongVelX = -1;
          else if (distance == 0) pongVelX = (random(0, 2) ? 1 : -1);  // nunca recto
          else if (distance <= 2) pongVelX = 1;
          else pongVelX = 2;

          pongVelY = 1;  // sale hacia arriba
          tone(BUZZER_PIN, 1500, 80);
        }

        // Rotación en Tetrix
        if (currentState == STATE_TETRIX && !tetPaused && !tetGameOver) {
          int newRot = (tetRotation + 1) % 4;

          if (canPlace(tetPieceX, tetPieceY, newRot)) {
            tetRotation = newRot;
          } else if (canPlace(tetPieceX - 1, tetPieceY, newRot)) {
            tetPieceX--;
            tetRotation = newRot;
          } else if (canPlace(tetPieceX + 1, tetPieceY, newRot)) {
            tetPieceX++;
            tetRotation = newRot;
          }
        }
        break;

      case 'X':
        //Serial.println("cross");

        // 🔚 DOOM salir solo si está en pausa
        if (currentState == STATE_DOOM) {
          doom.requestExit();
        }

        // TOGGLE MUSIC EN MENU
        if (currentState == STATE_MENU && menuIndex == 3) {
          valMusic = (valMusic == 0) ? 1 : 0;
          SaveVar("valMusic", valMusic);

          if (!valMusic) {
            tetrisMusic.stop();
          }

          tone(BUZZER_PIN, 1500, 80);
        }

        // SALIR DIRECTO CON X SI ESTA EN PAUSA
        if (currentState == STATE_SNAKE && snakePaused) {
          tone(BUZZER_PIN, 600, 120);  // sonido EXIT
          snakePaused = false;
          snakeMode = false;
          currentState = STATE_MENU;

          snakePauseDrawn = false;
          menuNeedsRedraw = true;
        } else if (currentState == STATE_TETRIX && tetPaused) {
          tone(BUZZER_PIN, 600, 120);  // sonido EXIT
          tetPaused = false;
          tetrisMusic.stop();
          currentState = STATE_MENU;

          menuNeedsRedraw = true;
        } else if (currentState == STATE_PONG && pongPaused) {
          tone(BUZZER_PIN, 600, 120);  // sonido EXIT
          pongPaused = false;
          currentState = STATE_MENU;
          menuNeedsRedraw = true;
        } else if (currentState == STATE_TEST && snakePaused) {
          tone(BUZZER_PIN, 600, 120);  // sonido EXIT
          snakePaused = false;
          currentState = STATE_MENU;

          // ✅ Reset completo TEST
          paso = 0;
          testFullTestDone = false;
          testPauseDrawn = false;

          mx.clear();
          mx.update();

          menuNeedsRedraw = true;
        }
        break;

      case 'C':

        // 🗺 Toggle mini‑mapa en DOOM
        if (currentState == STATE_DOOM) {
          //doom.toggleMiniMap();
          //tone(BUZZER_PIN, 1300, 40);
        }

        break;

      case 'A':
        //Serial.println("start");

        // ✅ enviar START al engine si estamos en DOOM
        if (currentState == STATE_DOOM) {
          doomStartPressed = true;
        }

        if (currentState == STATE_OFF) {

          // sonido encendido desde OFF
          tone(BUZZER_PIN, 1600, 80);

          currentState = STATE_MENU;
          menuNeedsRedraw = true;
          lastMenuIndex = -1;
        } else if (currentState == STATE_MENU) {

          // sonido selección de menú
          tone(BUZZER_PIN, 1600, 80);

          if (menuIndex == 0) {
            currentState = STATE_SNAKE;
            snakePaused = false;
            gameOver = false;
            snakeInterval = 200;

            // reset flags de dibujo
            snakeGameOverDrawn = false;
            snakePauseDrawn = false;

            initSnakeGame();
          } else if (menuIndex == 1) {
            currentState = STATE_TETRIX;

            mx.clear();  // limpiar restos del menú
            tetStaticDrawn = false;

            for (int y = 0; y < TET_HEIGHT; y++)
              for (int x = 0; x < TET_WIDTH; x++)
                tetGrid[y][x] = 0;

            tetPieceType = random(0, 7);
            tetNextPieceType = random(0, 7);
            tetRotation = 0;
            tetPieceX = 3;
            tetPieceY = 0;

            tetPrevX = tetPieceX;
            tetPrevY = tetPieceY;
            tetPrevRot = tetRotation;

            tetGameOver = false;
            tetPaused = false;

            if (valMusic)
              tetrisMusic.start();
          } else if (menuIndex == 2) {
            currentState = STATE_PONG;
          } else if (menuIndex == 3) {
            currentState = STATE_DOOM;
            doom.init();
          } else if (menuIndex == 4) {
            valMusic = (valMusic == 0) ? 1 : 0;
            SaveVar("valMusic", valMusic);

            if (!valMusic) {
              tetrisMusic.stop();
            }
            tone(BUZZER_PIN, 1500, 80);
          } else if (menuIndex == 5) {
            currentState = STATE_TEST;
            snakePaused = false;

            // ✅ reinicio limpio del modo TEST
            paso = 0;
            testFullTestDone = false;
          } else if (menuIndex == 6) {
            currentState = STATE_OFF;
          }
        } else if (currentState == STATE_PONG && pongGameOver) {
          pongGameOver = false;
          pongLives = 3;
          pongSpeedDelay = 60;
          pongBallX = 16;
          pongBallY = 16;

          // ✅ Reset completo del techo dinámico
          pongReturnCount = 0;
          pongTopOffset = 0;
        } else if (currentState == STATE_SNAKE && gameOver) {
          gameOver = false;
          snakeInterval = 200;

          snakeGameOverDrawn = false;

          initSnakeGame();
        } else if (currentState == STATE_TETRIX && tetGameOver) {
          tetGameOver = false;

          mx.clear();  // limpiar pantalla al reiniciar
          tetStaticDrawn = false;

          for (int y = 0; y < TET_HEIGHT; y++)
            for (int x = 0; x < TET_WIDTH; x++)
              tetGrid[y][x] = 0;

          tetPieceX = 3;
          tetPieceY = 0;
          tetRotation = 0;

          tetPrevX = tetPieceX;
          tetPrevY = tetPieceY;
          tetPrevRot = tetRotation;

          // reiniciar música al reiniciar partida si está habilitada
          if (valMusic)
            tetrisMusic.start();
        }
        break;

      case 'P':
        //Serial.println("pause");

        // ⏸ DOOM pausa
        if (currentState == STATE_DOOM) {
          doom.requestPause();
          tone(BUZZER_PIN, 1000, 60);
        }

        // Snake pausa
        else if (currentState == STATE_SNAKE && !gameOver) {

          if (!snakePaused) {
            tone(BUZZER_PIN, 1000, 80);  // sonido PAUSE
            snakePaused = true;
            pauseExitSelected = false;
          } else {
            if (pauseExitSelected) {
              // sonido EXIT
              tone(BUZZER_PIN, 600, 120);
              snakePaused = false;
              snakeMode = false;
              currentState = STATE_MENU;
            } else {
              // sonido RESUME
              tone(BUZZER_PIN, 1200, 80);
              snakePaused = false;
            }
          }
        }

        // Tetrix pausa
        else if (currentState == STATE_TETRIX && !tetGameOver) {

          if (!tetPaused) {
            tone(BUZZER_PIN, 1000, 80);  // sonido PAUSE
            tetPaused = true;
            pauseExitSelected = false;
          } else {
            if (pauseExitSelected) {
              // sonido EXIT
              tone(BUZZER_PIN, 600, 120);
              tetPaused = false;
              currentState = STATE_MENU;

              menuNeedsRedraw = true;
            } else {
              // sonido RESUME
              tone(BUZZER_PIN, 1200, 80);
              tetPaused = false;

              // ✅ Redibujar completamente el grid al salir de pausa
              mx.clear();

              for (int y = 0; y < TET_HEIGHT; y++) {
                for (int x = 0; x < TET_WIDTH; x++) {
                  if (tetGrid[y][x]) {
                    int px = x * 2;
                    int py = y * 2;
                    pixel32x32(px, 31 - py);
                    pixel32x32(px + 1, 31 - py);
                    pixel32x32(px, 31 - (py + 1));
                    pixel32x32(px + 1, 31 - (py + 1));
                  }
                }
              }

              tetStaticDrawn = false;
              mx.update();
            }
          }
        }

        // Pong pausa
        else if (currentState == STATE_PONG) {

          if (!pongPaused) {
            tone(BUZZER_PIN, 1000, 80);  // sonido PAUSE
            pongPaused = true;
            pauseExitSelected = false;
            pongPauseDrawn = false;
          } else {
            if (pauseExitSelected) {
              // sonido EXIT
              tone(BUZZER_PIN, 600, 120);
              pongPaused = false;
              currentState = STATE_MENU;

              pongPauseDrawn = false;
              menuNeedsRedraw = true;
            } else {
              // sonido RESUME
              tone(BUZZER_PIN, 1200, 80);
              pongPaused = false;
              pongPauseDrawn = false;
            }
          }
        }

        // TEST pausa
        else if (currentState == STATE_TEST) {

          if (!snakePaused) {
            tone(BUZZER_PIN, 1000, 80);  // sonido PAUSE
            snakePaused = true;
            pauseExitSelected = false;
            testPauseDrawn = false;
          } else {
            if (pauseExitSelected) {
              // sonido EXIT
              tone(BUZZER_PIN, 600, 120);
              snakePaused = false;
              currentState = STATE_MENU;

              // ✅ Reset completo TEST
              paso = 0;
              testFullTestDone = false;
              testPauseDrawn = false;

              mx.clear();
              mx.update();

              menuNeedsRedraw = true;
            } else {
              // sonido RESUME
              tone(BUZZER_PIN, 1200, 80);
              snakePaused = false;

              // ✅ limpiar pantalla al salir de pausa
              mx.clear();
              mx.update();
              testPauseDrawn = false;
            }
          }
        }

        break;

      // Acciones: release
      case 's':
        //Serial.println("suelto cuadrado");
        break;

      case 't':
        //Serial.println("suelto triangulo");
        break;

      case 'x':
        //Serial.println("suelto cross");
        break;

      case 'c':
        //Serial.println("suelto circulo");
        break;

      case 'a':
        //Serial.println("suelto start");
        break;

      case 'p':
        //Serial.println("suelto pause");
        break;

      default:
        Serial.printf("comando no reconocido: '%c'\n", command);
        break;
    }
  }
}

void updateMovement() {
  static unsigned long lastMoveMs = 0;
  const unsigned long moveInterval = 200;

  if (millis() - lastMoveMs < moveInterval) {
    return;
  }
  lastMoveMs = millis();

  if (moveForward && moveLeft && !moveBackward && !moveRight) {
    //Serial.println("me muevo diagonal arriba-izquierda");
  } else if (moveForward && moveRight && !moveBackward && !moveLeft) {
    //Serial.println("me muevo diagonal arriba-derecha");
  } else if (moveBackward && moveLeft && !moveForward && !moveRight) {
    //Serial.println("me muevo diagonal abajo-izquierda");
  } else if (moveBackward && moveRight && !moveForward && !moveLeft) {
    //Serial.println("me muevo diagonal abajo-derecha");
  } else if (moveForward && !moveBackward) {
    //Serial.println("me muevo hacia arriba");
  } else if (moveBackward && !moveForward) {
    //Serial.println("me muevo hacia abajo");
  } else if (moveLeft && !moveRight) {
    //Serial.println("me muevo hacia la izquierda");
  } else if (moveRight && !moveLeft) {
    //Serial.println("me muevo hacia la derecha");
  }
}
