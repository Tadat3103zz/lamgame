
#include <SDL3/SDL.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <cmath>

using namespace std;

// [THÔNG SỐ] Kích thước cửa sổ game
const int WIDTH = 1840;
const int HEIGHT = 1090;

// Khai báo các trạng thái của trò chơi
enum GameState {
    STATE_MENU,
    STATE_PLAYING,
    STATE_GAMEOVER,
    STATE_VICTORY
};

struct Particle {
    float x, y, vx, vy;
    float size;
    int life;
    SDL_Color color;
};

// Cấu trúc chứa dữ liệu nguyên bản của file âm thanh
struct SoundClip {
    SDL_AudioSpec spec;
    Uint8* data = nullptr;
    Uint32 length = 0;
};

SoundClip loadSound(const char* file) {
    SoundClip clip;
    if (!SDL_LoadWAV(file, &clip.spec, &clip.data, &clip.length)) {
        SDL_Log("Lỗi tải %s: %s", file, SDL_GetError());
    }
    return clip;
}

void freeSound(SoundClip& clip) {
    if (clip.data) {
        SDL_free(clip.data);
        clip.data = nullptr;
    }
}

void playSound(const SoundClip& clip, SDL_AudioDeviceID device, vector<SDL_AudioStream*>& activeStreams) {
    if (!clip.data) return;
    SDL_AudioStream* stream = SDL_CreateAudioStream(&clip.spec, NULL);
    if (stream) {
        SDL_BindAudioStream(device, stream);
        SDL_PutAudioStreamData(stream, clip.data, clip.length);
        SDL_FlushAudioStream(stream);
        activeStreams.push_back(stream);
    }
}

struct Bullet { float x, y, vx, vy; bool active = true; bool isSuper = false; };
struct Enemy {
    float x, y, w, h, hp, maxHp;
    int shootTimer;
    bool active = true;
    bool isBoss = false;
    int bossType = 0;
    float angleMove = 0;
};

vector<Bullet> bullets, enemyBullets;
vector<Enemy> enemies;
vector<Particle> particles;

float px = WIDTH / 2 - 50, py = HEIGHT - 150;
float pW = 100.0f, pH = 100.0f;

int lives = 5;
int score = 0;
int gameFrame = 0;
float shakeIntensity = 0.0f;
int flashTimer = 0;
bool boss1Spawned = false, boss2Spawned = false;
bool godMode = true;
int victoryTimer = 0;
int deadTimer = 0;
int bulletMode = 1;
int powerCycleTimer = 0;

// [TÍNH NĂNG MỚI] Biến kiểm tra trạng thái Tạm Dừng
bool isPaused = false;

// Hàm thiết lập lại toàn bộ game khi ấn "START"
void resetGame() {
    px = WIDTH / 2 - 50; py = HEIGHT - 150;
    lives = 5;
    score = 0;
    gameFrame = 0;
    boss1Spawned = false; boss2Spawned = false;
    bulletMode = 1; powerCycleTimer = 0;
    shakeIntensity = 0.0f; flashTimer = 0;
    victoryTimer = 0; deadTimer = 0;
    isPaused = false; // Đảm bảo game không bị dừng khi mới chơi

    bullets.clear();
    enemyBullets.clear();
    enemies.clear();
    particles.clear();
}

void createMegaExplosion(float x, float y, int count, SDL_Color color, float maxSpeed, float minSize, float maxSize) {
    for (int i = 0; i < count; i++) {
        Particle p;
        p.x = x; p.y = y;
        float angle = (rand() % 360) * (M_PI / 180.0f);
        float speed = ((rand() % 100) / 100.0f) * maxSpeed + 2.0f;
        p.vx = cos(angle) * speed;
        p.vy = sin(angle) * speed;
        p.life = rand() % 60 + 40;
        p.color = color;
        p.size = minSize + (rand() % (int)(maxSize - minSize + 1));
        particles.push_back(p);
    }
}

void createVictoryFirework() {
    SDL_Color colors[] = {{255,50,50,255}, {50,255,50,255}, {50,50,255,255}, {255,255,50,255}, {255,50,255,255}, {50,255,255,255}};
    createMegaExplosion(rand() % WIDTH, rand() % (HEIGHT/2), 80, colors[rand() % 6], 12.0f, 4.0f, 12.0f);
}

bool col(SDL_FRect a, SDL_FRect b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

SDL_Texture* loadTextureTransparent(SDL_Renderer* renderer, const char* path, Uint8 r, Uint8 g, Uint8 b) {
    SDL_Surface* surface = SDL_LoadBMP(path);
    if (!surface) return NULL;
    Uint32 colorKey = SDL_MapRGB(SDL_GetPixelFormatDetails(surface->format), NULL, r, g, b);
    SDL_SetSurfaceColorKey(surface, true, colorKey);
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    return tex;
}

SDL_Texture* loadHeart(SDL_Renderer* ren) {
    SDL_Surface* s = SDL_ConvertSurface(SDL_LoadBMP("máu.bmp"), SDL_PIXELFORMAT_RGBA32);
    auto fmt = SDL_GetPixelFormatDetails(s->format);
    for (int i = 0; i < s->w * s->h; i++) {
        Uint8 r, g, b, a; SDL_GetRGBA(((Uint32*)s->pixels)[i], fmt, NULL, &r, &g, &b, &a);
        if (r > 100 && g > 100 && b > 100) ((Uint32*)s->pixels)[i] = SDL_MapRGBA(fmt, NULL, 0, 0, 0, 0);
    }
    SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_BLEND);
    SDL_Texture* t = SDL_CreateTextureFromSurface(ren, s); SDL_DestroySurface(s); return t;
}

void spawnEnemy() {
    Enemy e;
    e.w = 80; e.h = 80; e.x = rand() % (WIDTH - 80); e.y = -90;
    e.hp = 3; e.shootTimer = rand() % 50; e.isBoss = false;
    enemies.push_back(e);
}

void spawnBoss(int type) {
    Enemy b;
    b.w = 350; b.h = 280; b.x = (WIDTH - b.w) / 2; b.y = -300;
    b.isBoss = true; b.bossType = type;
    b.hp = (type == 1 ? 150 : 500);
    b.maxHp = b.hp; b.shootTimer = 0; b.angleMove = 0;
    enemies.push_back(b);
}

int main(int argc, char* argv[]) {
    srand(time(0));

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) return -1;

    SDL_AudioDeviceID audioDevice = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);

    SDL_Window* window = SDL_CreateWindow("Elite Fleet - Bullet Evolution", WIDTH, HEIGHT, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    SDL_Texture* menuTex = SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("giaodiengamee.bmp"));
    SDL_Texture* bgTex = SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("background.bmp"));
    SDL_Texture* playerTex = loadTextureTransparent(renderer, "nguoichoi.bmp", 0, 0, 0);
    SDL_Texture* boss1Tex = loadTextureTransparent(renderer, "boss1.bmp", 0, 0, 0);
    SDL_Texture* boss2Tex = loadTextureTransparent(renderer, "boss2.bmp", 0, 0, 0);
    SDL_Texture* enemyTex = loadTextureTransparent(renderer, "quainho.bmp", 255, 255, 255);
    SDL_Texture* bulletTex = loadTextureTransparent(renderer, "bullet.bmp", 255, 255, 255);
    SDL_Texture* heartTex = loadHeart(renderer);

    SoundClip sndShoot = loadSound("tiengdan.wav");
    SoundClip sndBossNo = loadSound("bossno.wav");
    SoundClip sndWin = loadSound("win.wav");
    SoundClip sndLose = loadSound("lose.wav");
    SoundClip sndNhacNen = loadSound("nhacnen.wav");
    SDL_AudioStream* bgmStream = nullptr;


    vector<SDL_AudioStream*> activeStreams;

    GameState currentState = STATE_MENU;

    SDL_FRect btnStart = { 700, 420, 450, 130 };
    SDL_FRect btnQuit =  { 740, 641, 371, 105 };

    bool running = true;
    SDL_Event ev;

    while (running) {
        float mx, my;
        SDL_GetMouseState(&mx, &my);
        SDL_FRect mouseRect = { mx, my, 1, 1 };
        // === THÊM ĐOẠN CODE XỬ LÝ NHẠC NỀN VÀO ĐÂY ===
        if (currentState == STATE_MENU || currentState == STATE_PLAYING) {
            // Khởi tạo stream nhạc nền một lần duy nhất nếu chưa có
            if (bgmStream == nullptr) {
                bgmStream = SDL_CreateAudioStream(&sndNhacNen.spec, NULL);
                if (bgmStream) {
                    SDL_BindAudioStream(audioDevice, bgmStream);
                    SDL_SetAudioStreamGain(bgmStream, 1.4f); // Chỉnh âm lượng nhạc nền (0.2 = 20%)
                }
            }

            // Kiểm tra lượng dữ liệu đang chờ (queued), nếu hết thì nạp lại để Loop bài hát
            if (bgmStream && SDL_GetAudioStreamQueued(bgmStream) == 0) {
                SDL_PutAudioStreamData(bgmStream, sndNhacNen.data, sndNhacNen.length);
                SDL_FlushAudioStream(bgmStream);
            }
        }
        else if (currentState == STATE_GAMEOVER || currentState == STATE_VICTORY) {
            // Dọn dẹp và ngắt nhạc nền khi kết thúc game
            if (bgmStream != nullptr) {
                SDL_DestroyAudioStream(bgmStream);
                bgmStream = nullptr;
            }
        }

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) running = false;

            if (ev.type == SDL_EVENT_KEY_DOWN) {
                if (ev.key.key == SDLK_F3 && currentState == STATE_PLAYING) {
                    isPaused = !isPaused;
                }
            }

            if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (currentState == STATE_MENU) {
                    if (col(mouseRect, btnStart)) {
                        resetGame();
                        currentState = STATE_PLAYING;
                    }
                    else if (col(mouseRect, btnQuit)) {
                        running = false;
                    }
                }
                else if (currentState == STATE_PLAYING && !isPaused) {
                    playSound(sndShoot, audioDevice, activeStreams);
                    if(!activeStreams.empty()){
                        SDL_SetAudioStreamGain(activeStreams.back(),0.1f);
                    }
                    if (bulletMode == 1) {
                        bullets.push_back({ px + pW/2 - 12, py, 0, -22, true, false });
                    } else {
                        bullets.push_back({ px + pW/2 - 12, py, 0, -25, true, true });
                        bullets.push_back({ px + pW/2 - 40, py + 20, -4, -22, true, true });
                        bullets.push_back({ px + pW/2 + 15, py + 20, 4, -22, true, true });
                    }
                }
            }
        }

        if (currentState == STATE_PLAYING || currentState == STATE_VICTORY || currentState == STATE_GAMEOVER) {

            if (!(currentState == STATE_PLAYING && isPaused)) {
                gameFrame++;

                if (currentState == STATE_PLAYING) {
                    powerCycleTimer++;
                    if (bulletMode == 1 && powerCycleTimer > 400) {
                        bulletMode = 3; powerCycleTimer = 0;
                    } else if (bulletMode == 3 && powerCycleTimer > 200) {
                        bulletMode = 1; powerCycleTimer = 0;
                    }

                    px += (mx - (pW/2.0f) - px) * 0.15f;
                    py += (my - (pH/2.0f) - py) * 0.15f;

                    bool bossPresent = false;
                    for (auto& e : enemies) if (e.isBoss) bossPresent = true;

                    if (!bossPresent) {
                        if (boss2Spawned) {
                            currentState = STATE_VICTORY;
                            playSound(sndWin, audioDevice, activeStreams);
                        }
                        else {
                            int spawnRate = max(30, 70 - (score / 25));
                            if (gameFrame % spawnRate == 0) spawnEnemy();
                            if (score >= 200 && !boss1Spawned) { spawnBoss(1); boss1Spawned = true; }
                            else if (score >= 800 && !boss2Spawned) { spawnBoss(2); boss2Spawned = true; }
                        }
                    }

                    for (auto& en : enemies) {
                        if (en.isBoss) {
                            en.angleMove += 0.025f;
                            if (en.bossType == 1) {
                                if (en.y < 80) en.y += 2.0f;
                                en.x = (WIDTH/2 - en.w/2) + sin(en.angleMove) * 300;

                                // Boss 1: Bắn 3 viên thẳng và chéo xuống dưới mỗi 45 khung hình
                                if (en.shootTimer++ % 45 == 0) {
                                    enemyBullets.push_back({en.x + en.w/2 - 11, en.y + en.h - 20, 0, 9}); // Đạn giữa
                                    enemyBullets.push_back({en.x + en.w/2 - 40, en.y + en.h - 40, -3, 9}); // Đạn chéo trái
                                    enemyBullets.push_back({en.x + en.w/2 + 18, en.y + en.h - 40, 3, 9}); // Đạn chéo phải
                                }
                            } else {
                                if (en.y < 80) en.y += 2.0f;
                                en.x = (WIDTH/2 - en.w/2) + sin(en.angleMove) * 450;
                                en.y = 150 + sin(en.angleMove * 2.0f) * 120;

                                // Boss 2: Bắn 3 viên thẳng và chéo xuống dưới mỗi 35 khung hình (nhanh hơn Boss 1)
                                if (en.shootTimer++ % 35 == 0) {
                                    enemyBullets.push_back({en.x + en.w/2 - 11, en.y + en.h - 20, 0, 12}); // Đạn giữa (vận tốc 12)
                                    enemyBullets.push_back({en.x + en.w/2 - 50, en.y + en.h - 40, -4, 12}); // Đạn chéo trái
                                    enemyBullets.push_back({en.x + en.w/2 + 28, en.y + en.h - 40, 4, 12}); // Đạn chéo phải
                                }
                            }
                        } else {
                            en.y += 3.0f;
                            if (en.shootTimer++ > 55) {
                                enemyBullets.push_back({ en.x + en.w/2, en.y + en.h, 0, 7 });
                                en.shootTimer = 0;
                            }
                        }

                        if (col({px + 20, py + 20, pW - 40, pH - 40}, {en.x, en.y, en.w, en.h})) {
                            if (!godMode) lives -= 2;
                            en.active = false;
                        }

                        for (auto& b : bullets) {
                            if (b.active && col({en.x, en.y, en.w, en.h}, {b.x, b.y, 25, 40})) {
                                b.active = false;
                                en.hp -= (b.isSuper ? 2.5f : 1.2f);
                                if (en.hp <= 0) {
                                    en.active = false;
                                    score += en.isBoss ? 500 : 10;
                                    if (en.isBoss) {
                                        playSound(sndBossNo, audioDevice, activeStreams);
                                        shakeIntensity = 75.0f; flashTimer = 4;
                                        createMegaExplosion(en.x + en.w/2, en.y + en.h/2, 350, {255, 140, 0, 255}, 24.0f, 10.0f, 35.0f);
                                        createMegaExplosion(en.x + en.w/2, en.y + en.h/2, 150, {255, 255, 255, 255}, 18.0f, 5.0f, 20.0f);
                                    }
                                }
                            }
                        }
                    }

                    for (auto& eb : enemyBullets) {
                        eb.x += eb.vx; eb.y += eb.vy;
                        if (eb.active && col({px + 30, py + 30, pW - 60, pH - 60}, {eb.x, eb.y, 20, 35})) {
                            eb.active = false;
                            if (!godMode) lives--;
                            shakeIntensity = 10.0f;
                        }
                    }

                    if (lives <= 0 && !godMode) {
                        currentState = STATE_GAMEOVER;
                        shakeIntensity = 80.0f; flashTimer = 5;
                        playSound(sndLose, audioDevice, activeStreams);
                        createMegaExplosion(px + pW/2, py + pH/2, 400, {255, 50, 50, 255}, 25.0f, 10.0f, 30.0f);
                    }
                }

                if (currentState == STATE_VICTORY) {
                    victoryTimer++;
                    shakeIntensity = 6.0f;
                    if (victoryTimer % 8 == 0) createVictoryFirework();
                    if (victoryTimer > 350) currentState = STATE_MENU;
                }

                if (currentState == STATE_GAMEOVER) {
                    deadTimer++;
                    if (deadTimer > 150 && particles.empty()) {
                        currentState = STATE_MENU;
                    }
                }

                for (auto& p : particles) {
                    p.x += p.vx; p.y += p.vy; p.life--;
                    if (p.size > 1.0f) p.size -= 0.08f;
                }
                particles.erase(remove_if(particles.begin(), particles.end(), [](Particle& p){ return p.life <= 0; }), particles.end());

                if (shakeIntensity > 0) shakeIntensity *= 0.93f;
                if (shakeIntensity < 0.5f) shakeIntensity = 0;

                for (auto& b : bullets) { b.x += b.vx; b.y += b.vy; }
                bullets.erase(remove_if(bullets.begin(), bullets.end(), [](Bullet& b) {return !b.active || b.y < -100 || b.x < -100 || b.x > WIDTH+100; }), bullets.end());
                enemyBullets.erase(remove_if(enemyBullets.begin(), enemyBullets.end(), [](Bullet& b) {
                    return !b.active || b.y > HEIGHT + 100 || b.y < -100 || b.x > WIDTH + 100 || b.x < -100;
                }), enemyBullets.end());
                enemies.erase(remove_if(enemies.begin(), enemies.end(), [](Enemy& e) {return !e.active || e.y > HEIGHT; }), enemies.end());
            }
        }

        for (auto it = activeStreams.begin(); it != activeStreams.end(); ) {
            if (SDL_GetAudioStreamQueued(*it) == 0 && SDL_GetAudioStreamAvailable(*it) == 0) {
                SDL_DestroyAudioStream(*it);
                it = activeStreams.erase(it);
            } else {
                ++it;
            }
        }

        SDL_RenderClear(renderer);

        if (currentState == STATE_MENU) {
            SDL_RenderTexture(renderer, menuTex, NULL, NULL);

            if (col(mouseRect, btnStart)) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 50);
                SDL_RenderFillRect(renderer, &btnStart);
            }
            if (col(mouseRect, btnQuit)) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 50);
                SDL_RenderFillRect(renderer, &btnQuit);
            }
        }
        else {
            if (shakeIntensity > 0) {
                float ox = (rand() % (int)(shakeIntensity * 2 + 1)) - shakeIntensity;
                float oy = (rand() % (int)(shakeIntensity * 2 + 1)) - shakeIntensity;
                SDL_Rect v = {(int)ox, (int)oy, WIDTH, HEIGHT};
                SDL_SetRenderViewport(renderer, &v);
            } else { SDL_SetRenderViewport(renderer, NULL); }

            SDL_RenderTexture(renderer, bgTex, NULL, NULL);

            if (currentState != STATE_VICTORY) {
                for (auto& b : bullets) {
                    SDL_FRect r = {b.x, b.y, 25, 40};
                    if (b.isSuper) SDL_SetTextureColorMod(bulletTex, 255, 255, 100);
                    else SDL_SetTextureColorMod(bulletTex, 100, 255, 255);
                    SDL_RenderTexture(renderer, bulletTex, NULL, &r);
                }
                for (auto& eb : enemyBullets) {
                    bool isBossBullet = (abs(eb.vx) > 1.0f || abs(eb.vy) > 7.5f);
                    SDL_SetTextureColorMod(bulletTex, isBossBullet ? 255 : 200, isBossBullet ? 50 : 255, isBossBullet ? 50 : 200);
                    SDL_FRect r = {eb.x, eb.y, 22, 38};
                    SDL_RenderTexture(renderer, bulletTex, NULL, &r);
                }
                for (auto& en : enemies) {
                    SDL_FRect r = { en.x, en.y, en.w, en.h };
                    SDL_RenderTexture(renderer, en.isBoss ? (en.bossType == 1 ? boss1Tex : boss2Tex) : enemyTex, NULL, &r);
                    if (en.isBoss) {
                        SDL_FRect hpBarBg = { en.x, en.y - 25, en.w, 12 };
                        SDL_FRect hpBar = { en.x, en.y - 25, (en.hp / en.maxHp) * en.w, 12 };
                        SDL_SetRenderDrawColor(renderer, 60, 0, 0, 255); SDL_RenderFillRect(renderer, &hpBarBg);
                        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); SDL_RenderFillRect(renderer, &hpBar);
                    }
                }
            }

            if (currentState != STATE_GAMEOVER) {
                SDL_FRect pr = { px, py, pW, pH };
                SDL_RenderTexture(renderer, playerTex, NULL, &pr);
            }

            for (auto& p : particles) {
                SDL_SetRenderDrawColor(renderer, p.color.r, p.color.g, p.color.b, (Uint8)min(255.0f, p.life * 6.0f));
                SDL_FRect r = {p.x, p.y, p.size, p.size}; SDL_RenderFillRect(renderer, &r);
            }

            if (flashTimer > 0) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                SDL_RenderClear(renderer); flashTimer--;
            }

            if (currentState != STATE_GAMEOVER && currentState != STATE_VICTORY) {
                for (int i = 0; i < lives; i++) {
                    SDL_FRect lifeRect = { 20.0f + i * 35.0f, 20.0f, 30.0f, 30.0f };
                    SDL_RenderTexture(renderer, heartTex, NULL, &lifeRect);
                }
            }

            if (isPaused) {
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
                SDL_FRect overlay = {0, 0, WIDTH, HEIGHT};
                SDL_RenderFillRect(renderer, &overlay);
            }

        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    for (auto stream : activeStreams) SDL_DestroyAudioStream(stream);
    activeStreams.clear();

    freeSound(sndShoot); freeSound(sndBossNo); freeSound(sndWin); freeSound(sndLose);

    SDL_CloseAudioDevice(audioDevice);
    SDL_DestroyTexture(menuTex);
    SDL_DestroyTexture(bgTex);
    SDL_DestroyTexture(playerTex);
    SDL_DestroyTexture(boss1Tex);
    SDL_DestroyTexture(boss2Tex);
    SDL_DestroyTexture(enemyTex);
    SDL_DestroyTexture(bulletTex);
    SDL_DestroyTexture(heartTex);
    SDL_Quit();
    return 0;
}
