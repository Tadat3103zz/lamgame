#include "Globals.h"

std::vector<Bullet> bullets;
std::vector<Bullet> enemyBullets;
std::vector<Enemy> enemies;
std::vector<Particle> particles;

// ===== THÔNG SỐ NGƯỜI CHƠI =====
float px = WIDTH / 2 - 50, // vitringuoichoi chieu rong
      py = HEIGHT - 150,   // vitringuoichoi chieu dai
      pW = 100.0f,         // kich thuoc nguoi choi rộng 100px
      pH = 100.0f;         // kich thuoc nguoi choi dài 100px


int lives = 5,     //số mạng
    score = 0,     //Điểm ban đầu
    gameFrame = 0, //
    flashTimer = 0; // hiệu ứng nhấp nháy khi bị trúng đạn

float shakeIntensity = 0.0f; //rung man hình
bool boss1Spawned = false,  // Spawn boss 1 khi đủ điểm
     boss2Spawned = false,  // Spawn boss 2 khi đủ điểm
     godMode = false,       //bất tử
     isPaused = false;      // dừng game
int victoryTimer = 0,
    deadTimer = 0,
    bulletMode = 1,       //chế độ bắn
    powerCycleTimer = 0;  //thời gian bắn nội tại
