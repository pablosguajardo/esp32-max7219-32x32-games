#include "tetris_music.h"

// Notas (frecuencias Hz)
#define NOTE_E5 659
#define NOTE_B4 494
#define NOTE_C5 523
#define NOTE_D5 587
#define NOTE_A4 440
#define NOTE_G4 392
#define NOTE_F4 349
#define NOTE_F5 698
#define NOTE_G5 784
#define NOTE_A5 880

const int TetrisMusic::_notes[] = {

  // Korobeiniki - versión extendida

  NOTE_E5, NOTE_B4, NOTE_C5, NOTE_D5,
  NOTE_C5, NOTE_B4, NOTE_A4, NOTE_A4,
  NOTE_C5, NOTE_E5, NOTE_D5, NOTE_C5,
  NOTE_B4, NOTE_C5, NOTE_D5, NOTE_E5,

  NOTE_C5, NOTE_A4, NOTE_A4, 0,
  NOTE_D5, NOTE_F5, NOTE_A5, NOTE_G5,
  NOTE_F5, NOTE_E5, NOTE_C5, NOTE_E5,
  NOTE_D5, NOTE_C5, NOTE_B4, NOTE_B4,

  NOTE_C5, NOTE_D5, NOTE_E5,
  NOTE_C5, NOTE_A4, NOTE_A4, 0,

  NOTE_E5, NOTE_B4, NOTE_C5, NOTE_D5,
  NOTE_C5, NOTE_B4, NOTE_A4, NOTE_A4,
  NOTE_C5, NOTE_E5, NOTE_D5, NOTE_C5,
  NOTE_B4, NOTE_C5, NOTE_D5, NOTE_E5,

  NOTE_C5, NOTE_A4, NOTE_A4, 0
};

const int TetrisMusic::_durations[] = {

  4,4,4,4,
  4,4,4,4,
  4,4,4,4,
  4,4,4,4,

  4,4,2,4,
  4,4,4,4,
  4,4,4,4,
  4,4,4,4,

  4,4,4,
  4,4,2,4,

  4,4,4,4,
  4,4,4,4,
  4,4,4,4,
  4,4,4,4,

  4,4,2,4
};

const int TetrisMusic::_length = sizeof(_notes) / sizeof(_notes[0]);

TetrisMusic::TetrisMusic(int buzzerPin) {
  _pin = buzzerPin;
  _playing = false;
  _paused = false;
  _currentNote = 0;
  _lastNoteTime = 0;
}

void TetrisMusic::start() {
  _playing = true;
  _paused = false;
  _currentNote = 0;
  _lastNoteTime = 0;
}

void TetrisMusic::stop() {
  _playing = false;
  noTone(_pin);
}

void TetrisMusic::pause() {
  _paused = true;
  noTone(_pin);
}

void TetrisMusic::resume() {
  _paused = false;
}

void TetrisMusic::update() {
  if (!_playing || _paused) return;

  unsigned long now = millis();

  int noteDuration = 1000 / _durations[_currentNote];

  if (now - _lastNoteTime >= noteDuration) {

    _lastNoteTime = now;

    int note = _notes[_currentNote];

    if (note > 0) {
      tone(_pin, note);
    } else {
      noTone(_pin);
    }

    _currentNote++;
    if (_currentNote >= _length) {
      _currentNote = 0; // loop infinito
    }
  }
}
