#include "GameLogic.h"
#include "Globals.h"
#include <cstdlib>
#include <cmath>

void resetGame() {
    px = WIDTH / 2 - 50; ///vi tri nguoi choi tọa độ để đặt ở giữa
    py = HEIGHT - 150;// tọa độ cách đáy

    lives = 5;   ///Số mạng
    score = 0;   ///Điểm ban đầu
    gameFrame = 0;
    bulletMode = 1; ///sửa số tia bắn ở đây

    boss1Spawned = false; boss2Spawned = false;//Đặt cờ đánh dấu boss 1 và boss 2 chưa xuất hiện (để tránh sinh ra lặp lại).


    powerCycleTimer = 0;
    shakeIntensity = 0.0f; flashTimer = 0; victoryTimer = 0; deadTimer = 0; isPaused = false;
    bullets.clear(); enemyBullets.clear(); enemies.clear(); particles.clear();//Xóa sạch dữ liệu đạn người chơi, đạn địch, danh sách quái vật, và hạt hiệu ứng (nổ/máu).
}

void createMegaExplosion(float x, float y, int count, SDL_Color color, float maxSpeed, float minSize, float maxSize) {
    for (int i = 0; i < count; i++) {
        Particle p; p.x = x; p.y = y; /// tâm vụ nổ

        float angle = (rand() % 360) * (M_PI / 180.0f);
        float speed = ((rand() % 100) / 100.0f) * maxSpeed + 2.0f;
        p.vx = cos(angle) * speed; p.vy = sin(angle) * speed;
        p.life = rand() % 60 + 40; p.color = color;
        p.size = minSize + (rand() % (int)(maxSize - minSize + 1));
        particles.push_back(p);
    }
}
//TẠO PHÁO HOA CHIẾN THẮNG
void createVictoryFirework() {
    SDL_Color colors[] = {{255,50,50,255}, {50,255,50,255}, {50,50,255,255}, {255,255,50,255}, {255,50,255,255}, {50,255,255,255}};
    ///theo thứ tự Đỏ cam, Xanh lá sáng, Xanh dương, Vàng, Tím hồng, Cyan
    createMegaExplosion(rand() % WIDTH, rand() % (HEIGHT/2), 80, colors[rand() % 6], 12.0f, 4.0f, 12.0f);
                                                        ///Số hạt, Ngẫu nhiên1trong6,speed,minSize,maxSize
}

void spawnEnemy() {
          Enemy e; e.w = 80; e.h = 80; e.x = rand() % (WIDTH - 80); e.y = -90;
///kích thước quái chieurong,chieudai, xuất hiện ngẫu nhiên trên màn hình,
    e.hp = 3; e.shootTimer = rand() % 50; e.isBoss = false; enemies.push_back(e);///shootTimer: Bộ đếm trễ trước khi bắn. Khởi tạo ngẫu nhiên từ 0 đến 49 để các con quái không bắn cùng một lúc.
///Hp quái, tốc độ bắn tăng lên khi thay đổi 50(càng cao càng lâu)
}

void spawnBoss(int type) {
    Enemy b; b.w = 350; b.h = 280; b.x = (WIDTH - b.w) / 2; b.y = -300;//x ở giữa màn hình, y từ trên cao hạ dần xuống
///kich thước boss                 //xuat hien boss
    b.isBoss = true; b.bossType = type; b.hp = (type == 1 ? 150 : 500);//Nếu type == 1 -> máu = 150. Nếu không (tức type == 2) -> máu = 500.
///hp                                           điều kiện   đúng   sai
    b.maxHp = b.hp; b.shootTimer = 0; b.angleMove = 0; enemies.push_back(b);

}
