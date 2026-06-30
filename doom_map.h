#ifndef DOOM_MAP_H
#define DOOM_MAP_H

#include <stdint.h>

// Mapa simple 8x8
// 1 = pared
// 0 = vacío

#define DOOM_MAP_WIDTH 8
#define DOOM_MAP_HEIGHT 8


static const uint8_t DOOM_MAP_TEST[DOOM_MAP_HEIGHT][DOOM_MAP_WIDTH] = {
  {1,1,1,1,1,1,1,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,1,1,1,1,1,1,1}
};

static const uint8_t DOOM_MAP[DOOM_MAP_HEIGHT][DOOM_MAP_WIDTH] = {
  {1,1,1,1,1,1,1,1},
  {1,0,0,0,0,0,0,1},
  {1,0,1,0,1,1,0,1},
  {1,0,1,0,0,1,0,1},
  {1,0,1,1,0,0,0,1},
  {1,0,0,0,0,1,0,1},
  {1,0,0,1,0,0,0,1},
  {1,1,1,1,1,1,1,1}
};


#endif
