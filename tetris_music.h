#ifndef TETRIS_MUSIC_H
#define TETRIS_MUSIC_H

#include <Arduino.h>

class TetrisMusic {
  public:
    TetrisMusic(int buzzerPin);

    void start();
    void stop();
    void pause();
    void resume();
    void update();

  private:
    int _pin;
    bool _playing;
    bool _paused;

    unsigned long _lastNoteTime;
    int _currentNote;

    static const int _tempo = 180;

    // Notas simplificadas melodía Tetris (Korobeiniki)
    static const int _notes[];
    static const int _durations[];
    static const int _length;
};

#endif
