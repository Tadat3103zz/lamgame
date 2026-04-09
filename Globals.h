#ifndef GLOBALS_H
#define GLOBALS_H

#include "Types.h"
#include <vector>

// ===== VECTOR LƯU TRỮ ĐỐI TƯỢNG =====
extern std::vector<Bullet> bullets;        // Đạn của người chơi
extern std::vector<Bullet> enemyBullets;   // Đạn của kẻ địch
extern std::vector<Enemy> enemies;         // Danh sách kẻ địch
extern std::vector<Particle> particles;    // Hiệu ứng hạt

// ===== THÔNG SỐ NGƯỜI CHƠI =====
extern float px, py;    // Vị trí người chơi
extern float pW, pH;    // Kích thước người chơi
// ===== THÔNG SỐ GAMEPLAY =====
extern int lives;           // Số mạng còn lại - mặc định: 3
extern int score;           // Điểm số - mặc định: 0
extern int gameFrame;       // Đếm số frame từ đầu game (dùng cho spawn enemy, animation)
extern int flashTimer;      // Timer nhấp nháy khi bị trúng đạn - mặc định: 0 (0 = không nhấp nháy)

// ===== HIỆU ỨNG MÀN HÌNH =====
extern float shakeIntensity;    // Cường độ rung màn hình - mặc định: 0.0f (0 = không rung)


// ===== TRẠNG THÁI GAME =====
extern bool boss1Spawned;   // Boss 1 đã xuất hiện chưa? - mặc định: false
extern bool boss2Spawned;   // Boss 2 đã xuất hiện chưa? - mặc định: false
extern bool godMode;        // Chế độ bất tử (debug) - mặc định: false
extern bool isPaused;       // Game có đang tạm dừng? - mặc định: false

// ===== TIMER =====
extern int victoryTimer;    // Timer khi chiến thắng (đếm ngược về menu)
extern int deadTimer;       // Timer khi chết (delay trước khi hồi sinh)

// ===== HỆ THỐNG ĐẠN =====
extern int bulletMode;          // Chế độ bắn (0=normal, 1=double, 2=triple, 3=spread, v.v.)
extern int powerCycleTimer;     // Timer chu kỳ power-up (thay đổi bulletMode tự động)

#endif
