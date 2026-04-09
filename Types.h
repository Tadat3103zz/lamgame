#ifndef TYPES_H
#define TYPES_H

#include <SDL3/SDL.h>

// ===== THÔNG SỐ MÀN HÌNH =====
const int WIDTH = 1840;
const int HEIGHT = 1090;

enum GameState { STATE_MENU, STATE_PLAYING, STATE_GAMEOVER, STATE_VICTORY };

struct Particle { float x, y, vx, vy; float size; int life; SDL_Color color; };
struct SoundClip { SDL_AudioSpec spec; Uint8* data = nullptr; Uint32 length = 0; };
struct Bullet { float x, y, vx, vy; bool active = true; bool isSuper = false; };


struct Enemy {
    float x, y;           // Vị trí
    float w, h;           // Kích thước (nên set = DEFAULT_ENEMY_WIDTH/HEIGHT)
    float hp, maxHp;      // Máu hiện tại / tối đa
    int shootTimer;       // Đếm ngược đến lần bắn tiếp theo
    bool active = true;   // Enemy còn sống?
    bool isBoss = false;  // Có phải boss? (ảnh hưởng hp, speed, shoot delay)
    int bossType = 0;     // Loại boss
    float angleMove = 0;  // Góc di chuyển (radian, dùng cho boss di chuyển theo sin/cos)
};

#endif
