#include <SDL3/SDL.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <cmath>
#include<string>
#include "Types.h"
#include "Globals.h"
#include "Audio.h"
#include "Utils.h"
#include "GameLogic.h"

using namespace std;

// --- MỚI: Khai báo hàm (Forward Declaration) để C++ biết có hàm này ở cuối file ---
void drawDigit(SDL_Renderer* renderer, int digit, float x, float y, float scale);
void drawScore(SDL_Renderer* renderer, int score, float x, float y, float scale);

int main(int argc, char* argv[]) { // khởi tạo sdl và tài nguyên
    srand(time(0));
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) return -1;/// khởi tạo hệ thông video và audio của sdl. nếu thất bại sẽ kết thúc với -1
    SDL_AudioDeviceID audioDevice = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);/// am thanh
    SDL_Window* window = SDL_CreateWindow("Elite Fleet - Bullet Evolution", WIDTH, HEIGHT, 0);///mo cua so
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);/// ve mọi thứ
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);/// trong suốt
// cập nhật đường dẫn file nếu chuyển ảnh vào thư mục
    SDL_Texture* menuTex = SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/images/giaodiengamee.bmp"));// menutex và bgtex không cần xoá nền
    SDL_Texture* bgTex = SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("assets/images/background.bmp"));
    SDL_Texture* playerTex = loadTextureTransparent(renderer, "assets/images/nguoichoi.bmp", 0, 0, 0);
    SDL_Texture* boss1Tex = loadTextureTransparent(renderer, "assets/images/boss1.bmp", 0, 0, 0);// 000 là biến màu cụ thể thành trong suốt
    SDL_Texture* boss2Tex = loadTextureTransparent(renderer, "assets/images/boss2.bmp", 0, 0, 0);
    SDL_Texture* enemyTex = loadTextureTransparent(renderer, "assets/images/quainho.bmp", 255, 255, 255);
    SDL_Texture* bulletTex = loadTextureTransparent(renderer, "assets/images/bullet.bmp", 255, 255, 255);
    SDL_Texture* heartTex = loadHeart(renderer);

    SoundClip sndShoot = loadSound("assets/sounds/tiengdan.wav");
    SoundClip sndBossNo = loadSound("assets/sounds/bossno.wav");
    SoundClip sndWin = loadSound("assets/sounds/win.wav");// tại dữ liệu âm thành vào bộ nhớ ram
    SoundClip sndLose = loadSound("assets/sounds/lose.wav");
    SoundClip sndNhacNen = loadSound("assets/sounds/nhacnen.wav"); // load nhạc nền
    SDL_AudioStream* bgmStream = nullptr;// con trỏ quản lí nhạc nền

    vector<SDL_AudioStream*> activeStreams;
    GameState currentState = STATE_MENU;/// định nghĩa vị trí và kết kích thước của 2 nút start quit
    SDL_FRect btnStart = { 700, 420, 450, 130 };
    SDL_FRect btnQuit =  { 740, 641, 371, 105 };
    bool running = true;// điều khiển vòng lặp game
    SDL_Event ev;

    while (running) {
        float mx, my;// lấy kích thước chuột mx,my và tạo hcn ảo 1x1 ktra chuột
         SDL_GetMouseState(&mx, &my);
         SDL_FRect mouseRect = { mx, my, 1, 1 };
// --- MỚI: QUẢN LÝ NHẠC NỀN ---
        // Nếu đang ở Menu hoặc Đang chơi: Kiểm tra xem nhạc nền có đang chạy không, nếu không thì bật lại (Loop)
        if (currentState == STATE_MENU || currentState == STATE_PLAYING) {
            if (bgmStream == nullptr) {
                bgmStream = SDL_CreateAudioStream(&sndNhacNen.spec, NULL);
                if (bgmStream) { SDL_BindAudioStream(audioDevice, bgmStream); SDL_SetAudioStreamGain(bgmStream, 0.5f); }/// âm lượng nhạc nền
            }
            if (bgmStream && SDL_GetAudioStreamQueued(bgmStream) == 0) {
                SDL_PutAudioStreamData(bgmStream, sndNhacNen.data, sndNhacNen.length); SDL_FlushAudioStream(bgmStream);
            }
        }
        else if (currentState == STATE_GAMEOVER || currentState == STATE_VICTORY) {// nếu thua tắt hoặc thắng tắt nhạc nền
            if (bgmStream != nullptr) { SDL_DestroyAudioStream(bgmStream); bgmStream = nullptr; }
        }

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) running = false;
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_F3 && currentState == STATE_PLAYING) isPaused = !isPaused;
            if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if (currentState == STATE_MENU) {
                    if (col(mouseRect, btnStart)) { resetGame(); currentState = STATE_PLAYING; }
                    else if (col(mouseRect, btnQuit)) running = false;
                }
                //else if (currentState == STATE_PLAYING && !isPaused&& ev.button.button == SDL_BUTTON_LEFT)  /// chỉnh chuột phải bắn là "RIGHT", chuột trái thôi bắn
                 // Thêm điều kiện: HOẶC là bấm chuột trái, HOẶC là bấm phím Space
                    else if (currentState == STATE_PLAYING && !isPaused &&
                    (ev.button.button == SDL_BUTTON_LEFT || (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_SPACE)))
                    {
                    playSound(sndShoot, audioDevice, activeStreams);
                    if(!activeStreams.empty()) SDL_SetAudioStreamGain(activeStreams.back(), 0.05);/// MỚI: Giảm âm lượng tiếng đạn ngay sau khi phát
                        ///Tạo viên đạn dựa trên bulletMode

                    if (bulletMode == 1)/// vitri x, vitri y, vx,vy, đang hđ, ko phải đạn mạnh
                        bullets.push_back({ px + pW/2 - 12, py, 0, -22, true, false });///Mode 1: Bắn 1 viên thẳng, sát thương thường (isSuper = false)
                    else {
                        bullets.push_back({ px + pW/2 - 12, py, 0, -25, true, true });///Mode 3: Bắn 3 viên tản ra, sát thương mạnh hơn (isSuper = true)
                        bullets.push_back({ px + pW/2 - 40, py + 20, -4, -22, true, true });
                        bullets.push_back({ px + pW/2 + 15, py + 20, 4, -22, true, true });
                        //bullets.push_back({ px + pW/2 - 25, py, 0, -25, true, true });

                    }
                    }

            }

        }

        if (currentState == STATE_PLAYING || currentState == STATE_VICTORY || currentState == STATE_GAMEOVER) {
            if (!(currentState == STATE_PLAYING && isPaused)) {
                gameFrame++;
                // tự động chyển đổi đạn
                if (currentState == STATE_PLAYING) {
                    powerCycleTimer++;
                    if (bulletMode == 1 && powerCycleTimer > 400) { bulletMode = 3; powerCycleTimer = 0; }///Sau 400 khung hình (~6-7 giây) chuyển từ Mode 1 (đơn) sang Mode 3 (chùm)
                    else if (bulletMode == 3 && powerCycleTimer > 200) { bulletMode = 1; powerCycleTimer = 0; }///Sau 200 khung hình (~3 giây) chuyển từ Mode 3 về Mode 1
                        /// di chuyển người chơi mượt mà theo chuột
                    px += (mx - (pW/2.0f) - px) * 0.5f;///chỉnh delay thì cho thành 0.03...
                    py += (my - (pH/2.0f) - py) * 0.5f;
                    /// --- MỚI: DI CHUYỂN BẰNG BÀN PHÍM ---
                    ///const bool* keys = SDL_GetKeyboardState(NULL); // Lấy trạng thái bàn phím
                    ///float speed = 12.0f; /// Tốc độ bay (bạn có thể tăng/giảm số này cho vừa tay)

                    ///if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    py -= speed; // Bay lên
                    ///if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  py += speed; // Bay xuống
                    ///if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  px -= speed; // Sang trái
                    ///if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) px += speed; // Sang phải

                    // Giữ cho phi thuyền không bay lọt ra khỏi màn hình
                    if (px < 0) px = 0;
                    if (py < 0) py = 0;
                    if (px > WIDTH - pW) px = WIDTH - pW;
                    if (py > HEIGHT - pH) py = HEIGHT - pH;
                    /// ------------------------------------


                    bool bossPresent = false;//Duyệt danh sách quái địch (enemies) để kiểm tra xem có Boss nào còn sống trên màn hình không.
                     for (auto& e : enemies) if (e.isBoss) bossPresent = true;
                    if (!bossPresent) {// Nếu không có Boss nào trên màn hình thì mới xử lý việc sinh quái mới hoặc chuyển màn.
                        if (boss2Spawned) //Nếu Boss 2 đã từng xuất hiện và giờ vừa bị tiêu diệt,trò chơi chuyển sang trạng thái Thắng và phát âm thanh chiến thắng.
                            { currentState = STATE_VICTORY; playSound(sndWin, audioDevice, activeStreams);
                                if (!activeStreams.empty()) SDL_SetAudioStreamGain(activeStreams.back(), 0.5f); /// chỉnh âm lượng win
                             }
                        else {/// tăng tần suất  sinh quái thường
                            int spawnRate = max(30, 70 - (score / 25));///score là điểm người chơi
                            if (gameFrame % spawnRate == 0) spawnEnemy();// về sau khi điểm tăng thì quá suất hiện càng nhanh
                            if (score >= 200 && !boss1Spawned) { spawnBoss(1); boss1Spawned = true; }/// dk sinh boss dựa trên điểm số
                            else if (score >=800 && !boss2Spawned) { spawnBoss(2); boss2Spawned = true; }
                        }
                    }
                    //duyệt tất cả quái địch. phân biệt boss và quái thường

                    for (auto& en : enemies) {
                        if (en.isBoss) {
                            en.angleMove += 0.025f;///tăng góc di chuyển
                            /// boss 1
                            if (en.bossType == 1) {
                                if (en.y < 80) en.y += 2.0f;
                                en.x = (WIDTH/2 - en.w/2) + sin(en.angleMove) * 300;/// di chuyển ngang
                                if (en.shootTimer++ % 45 == 0) {/// cứ 45 pixel thì boss1 bắn đạn
                                    enemyBullets.push_back({en.x + en.w/2 - 11, en.y + en.h - 20, 0, 9});// viên giữa
                                    enemyBullets.push_back({en.x + en.w/2 - 40, en.y + en.h - 40, -3, 9});//lệch trái
                                    enemyBullets.push_back({en.x + en.w/2 + 18, en.y + en.h - 40, 3, 9});// lệch phải
                                }
                            } else {/// boss2
                                if (en.y < 80) en.y += 2.0f;
                                en.x = (WIDTH/2 - en.w/2) + sin(en.angleMove) * 450;/// di chuyển ngang
                                en.y = 150 + sin(en.angleMove * 2.0f) * 120;/// di chuyển dọc
                                if (en.shootTimer++ % 35 == 0) {
                                    enemyBullets.push_back({en.x + en.w/2 - 11, en.y + en.h - 20, 0, 12});
                                    enemyBullets.push_back({en.x + en.w/2 - 50, en.y + en.h - 40, -4, 12});
                                    enemyBullets.push_back({en.x + en.w/2 + 28, en.y + en.h - 40, 4, 12});
                                }
                            }
                        } else {///logic cho quái thường
                            en.y += 3.0f;
                            if (en.shootTimer++ > 55) {///cứ sau 120 khung hình (~2 giây) bắn 1 viên đạn thẳng xuống
                                    enemyBullets.push_back({ en.x + en.w/2, en.y + en.h, 0, 7 }); en.shootTimer = 0; }
                        }
                // va chạm giữa người chơi và quái địch
                        if (col({px + 20, py + 20, pW - 40, pH - 40}, {en.x, en.y, en.w, en.h})) {
                            if (!godMode) lives -= 2;/// nếu không bật god mode thì trừ 2 mạng
                             en.active = false;///quái va trạm sẽ bị huỷ diệt ngay lập tức
                        }
                    /// va cham đạn người chơi với quái
                        for (auto& b : bullets) {
                            if (b.active && col({en.x, en.y, en.w, en.h}, {b.x, b.y, 25, 40})) { ///nếu đạn hoạt động va chạm với quái
                                b.active = false; /// huỷ đạn
                                en.hp -= (b.isSuper ? 2.5f : 1.2f);/// nếu là đạn 3 thì trừ 2.5 máu đạn 1 trừ 1.25
                                if (en.hp <= 0) {/// nếu quái về 0 máu
                                    en.active = false;/// ẩn quái
                                    score += en.isBoss ? 500 : 10;/// côngj điểm quái thường 10 boss 500
                                    if (en.isBoss) {/// nếu boss chết
                                        playSound(sndBossNo, audioDevice, activeStreams); /// phát âm thành nổ
                                        if (!activeStreams.empty()) SDL_SetAudioStreamGain(activeStreams.back(), 0.4f);///âm lượng nổ
                                        shakeIntensity = 75.0f; flashTimer = 4;///rung màn hình, chớp ánh sáng trắng flashtimer
                                        /// tạo vụ nổ  màu tuỳ ý tâm x, tâm y                số lượng hạt           tốc độ , kích thước , thời gian xuất hiện
                                        createMegaExplosion(en.x + en.w/2, en.y + en.h/2, 350, {255, 140, 0, 255}, 24.0f, 10.0f, 35.0f);/// đổi màu ở đây
                                        createMegaExplosion(en.x + en.w/2, en.y + en.h/2, 150, {255, 255, 255, 255}, 18.0f, 5.0f, 20.0f);
                                    }
                                }
                            }
                        }
                    }
                    /// va cham giữa người chơi và đạn của địch
                    for (auto& eb : enemyBullets) {
                        eb.x += eb.vx; eb.y += eb.vy;
                        if (eb.active && col({px + 30, py + 30, pW - 60, pH - 60}, {eb.x, eb.y, 20, 35})) {
                            eb.active = false;// nếu chúng huỷ đạn -1 mạng rung màn hình nhẹ
                             if (!godMode) lives--; shakeIntensity = 50.0f;/// mức rung
                        }
                    }

                    if (lives <= 0 && !godMode) {/// khi hết mạng mà không ở chế độ bất tử
                        currentState = STATE_GAMEOVER;// chuyển thành thua
                         shakeIntensity = 80.0f; flashTimer = 5; /// rung màn hình mạnh , chớp trắng
                        playSound(sndLose, audioDevice, activeStreams);
                        if (!activeStreams.empty()) SDL_SetAudioStreamGain(activeStreams.back(), 0.3f); ///âm lượng thua
                        createMegaExplosion(px + pW/2, py + pH/2, 400, {255, 50, 50, 255}, 25.0f, 10.0f, 30.0f);/// tạo vụ nổ che kín máy bay
                    }
                }

                if (currentState == STATE_VICTORY) {/// logic trnagj thái đặc biệt
                    victoryTimer++; shakeIntensity = 6.0f;/// rung mànn hinh
                    if (victoryTimer % 8 == 0) createVictoryFirework();/// cứ 8 frame tạo một chùm pháo hoa
                    if (victoryTimer > 350) currentState = STATE_MENU;/// 350 frame ~ 5.8s thì tự động về menu
                }
                    /// đợi 150frame ~2.5s tránh bịn ngắt hiệu hứng đột ngột
                if (currentState == STATE_GAMEOVER) {
                    deadTimer++; if (deadTimer > 150 && particles.empty()) currentState = STATE_MENU;
                }
                /// cập nhật đối tượng chung
                for (auto& p : particles) { p.x += p.vx; p.y += p.vy; p.life--; if (p.size > 1.0f) p.size -= 0.08f; }
                /// cập nhật vị trí khói lửa
                particles.erase(remove_if(particles.begin(), particles.end(), [](Particle& p){ return p.life <= 0; }), particles.end());
        /// giảm dần độ rung
                if (shakeIntensity > 0) shakeIntensity *= 0.93f;
                if (shakeIntensity < 0.5f) shakeIntensity = 0;
        /// cập nhập vị trí của đạn và quái
                for (auto& b : bullets) { b.x += b.vx; b.y += b.vy; }/// xoá đoạn bay ra ngoài màn hình
                bullets.erase(remove_if(bullets.begin(), bullets.end(), [](Bullet& b) {return !b.active || b.y < -100 || b.x < -100 || b.x > WIDTH+100; }), bullets.end());
                enemyBullets.erase(remove_if(enemyBullets.begin(), enemyBullets.end(), [](Bullet& b) {
                    return !b.active || b.y > HEIGHT + 100 || b.y < -100 || b.x > WIDTH + 100 || b.x < -100;
                }), enemyBullets.end());
                enemies.erase(remove_if(enemies.begin(), enemies.end(), [](Enemy& e) {return !e.active || e.y > HEIGHT; }), enemies.end());
            }
        }
    /// dọn dẹp âm thanh đã phát
        for (auto it = activeStreams.begin(); it != activeStreams.end(); ) {
            if (SDL_GetAudioStreamQueued(*it) == 0 && SDL_GetAudioStreamAvailable(*it) == 0) {
                SDL_DestroyAudioStream(*it); it = activeStreams.erase(it);
            } else ++it;
        }

        SDL_RenderClear(renderer);
    /// vẽ ảnh nền menu
        if (currentState == STATE_MENU) {
            SDL_RenderTexture(renderer, menuTex, NULL, NULL);
            if (col(mouseRect, btnStart)) { SDL_SetRenderDrawColor(renderer, 255, 255, 255, 50); SDL_RenderFillRect(renderer, &btnStart); }///hiệu ứng hover nút star
            if (col(mouseRect, btnQuit)) { SDL_SetRenderDrawColor(renderer, 255, 255, 255, 50); SDL_RenderFillRect(renderer, &btnQuit); }/// hiệu ứng hover nút quit
        }
        else {
            if (shakeIntensity > 0) {/// kỹ thuật rung màn hình
                float ox = (rand() % (int)(shakeIntensity * 2 + 1)) - shakeIntensity;
                float oy = (rand() % (int)(shakeIntensity * 2 + 1)) - shakeIntensity;
                SDL_Rect v = {(int)ox, (int)oy, WIDTH, HEIGHT}; SDL_SetRenderViewport(renderer, &v);
            } else SDL_SetRenderViewport(renderer, NULL);

            SDL_RenderTexture(renderer, bgTex, NULL, NULL);/// vẽ game chính
///// Vẽ đạn người chơi
            if (currentState != STATE_VICTORY) {
                for (auto& b : bullets) {
                    SDL_FRect r = {b.x, b.y, 25, 40};/// // Phân biệt màu đạn: đạn mạnh màu vàng, đạn thường màu xanh cyan
                    SDL_SetTextureColorMod(bulletTex, b.isSuper ? 255 : 100, b.isSuper ? 255 : 255, b.isSuper ? 100 : 255);
                    SDL_RenderTexture(renderer, bulletTex, NULL, &r);
                } ///Vẽ đạn địch
                for (auto& eb : enemyBullets) {
                    bool isBossBullet = (abs(eb.vx) > 1.0f || abs(eb.vy) > 7.5f);/// Đạn Boss màu đỏ, đạn thường màu hồng tím
                    SDL_SetTextureColorMod(bulletTex, isBossBullet ? 255 : 200, isBossBullet ? 50 : 255, isBossBullet ? 50 : 200);
                    SDL_FRect r = {eb.x, eb.y, 22, 38}; SDL_RenderTexture(renderer, bulletTex, NULL, &r);
                }
                for (auto& en : enemies) {
                    SDL_FRect r = { en.x, en.y, en.w, en.h };
                    SDL_RenderTexture(renderer, en.isBoss ? (en.bossType == 1 ? boss1Tex : boss2Tex) : enemyTex, NULL, &r);
                    if (en.isBoss) {    /// Vẽ thanh máu cho Boss
                        SDL_FRect hpBarBg = { en.x, en.y - 25, en.w, 12 }, hpBar = { en.x, en.y - 25, (en.hp / en.maxHp) * en.w, 12 };
                        SDL_SetRenderDrawColor(renderer, 60, 0, 0, 255); SDL_RenderFillRect(renderer, &hpBarBg);
                        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); SDL_RenderFillRect(renderer, &hpBar);
                    }
                }
            }

            if (currentState != STATE_GAMEOVER) { SDL_FRect pr = { px, py, pW, pH }; SDL_RenderTexture(renderer, playerTex, NULL, &pr); }

            for (auto& p : particles) {
                SDL_SetRenderDrawColor(renderer, p.color.r, p.color.g, p.color.b, (Uint8)min(255.0f, p.life * 6.0f));
                SDL_FRect r = {p.x, p.y, p.size, p.size}; SDL_RenderFillRect(renderer, &r);
            }

            if (flashTimer > 0) { SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); SDL_RenderClear(renderer); flashTimer--; }

            if (currentState != STATE_GAMEOVER && currentState != STATE_VICTORY) {
                for (int i = 0; i < lives; i++) {
                    SDL_FRect lifeRect = { 20.0f + i * 35.0f, 20.0f, 30.0f, 30.0f };
                    SDL_RenderTexture(renderer, heartTex, NULL, &lifeRect);
                }
            }

            if (isPaused) {
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150); SDL_FRect overlay = {0, 0, WIDTH, HEIGHT}; SDL_RenderFillRect(renderer, &overlay);
            }


            // Chỉ thực thi đoạn code này nếu game đang ở trạng thái KẾT THÚC (Thua) hoặc CHIẾN THẮNG
            if (currentState == STATE_GAMEOVER || currentState == STATE_VICTORY) {
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
                /// Set màu đen (R=0, G=0, B=0) với độ mờ (Alpha) là 150/255.
                SDL_FRect bgRect = { (float)WIDTH / 2.0f - 150.0f, (float)HEIGHT / 2.0f - 50.0f, 300.0f, 100.0f };
                // Tạo một hình chữ nhật kích thước 300x100.
                // Tọa độ X, Y được trừ đi một nửa chiều rộng/cao của chính nó để hộp nằm đúng chính giữa màn hình.
                SDL_RenderFillRect(renderer, &bgRect);
                string scoreStr = to_string(score);
                // Chuyển điểm (int) thành chuỗi (string) để đếm xem có bao nhiêu chữ số.
                float scale = 8.0f;
                float totalWidth = scoreStr.length() * 4.0f * scale - scale;
               // --- PHẦN 3: TÌM TỌA ĐỘ ĐỂ CĂN GIỮA ---
               // Tọa độ X bắt đầu vẽ = Điểm chính giữa màn hình (WIDTH / 2) TRỪ ĐI một nửa tổng chiều dài chuỗi.
                float startX = (float)WIDTH / 2.0f - totalWidth / 2.0f;

                // Tọa độ Y bắt đầu vẽ = Điểm chính giữa màn hình (HEIGHT / 2) TRỪ ĐI một nửa chiều cao của chữ số.
                // Vì font chữ có 5 hàng, nên chiều cao tổng là 5.0f * scale.
                float startY = (float)HEIGHT / 2.0f - (5.0f * scale) / 2.0f;

            // Cuối cùng, truyền toàn bộ tọa độ hoàn hảo đó vào hàm vẽ
                drawScore(renderer, score, startX, startY, scale);
            }
        }

        SDL_RenderPresent(renderer); SDL_Delay(16);
    }
/// giải phóng bộ nhớ cuối game
    for (auto stream : activeStreams) SDL_DestroyAudioStream(stream);
    activeStreams.clear();
    if (bgmStream) SDL_DestroyAudioStream(bgmStream);
///giải phóng nhạc nền
    freeSound(sndShoot); freeSound(sndBossNo); freeSound(sndWin); freeSound(sndLose); freeSound(sndNhacNen);
    SDL_CloseAudioDevice(audioDevice);
    SDL_DestroyTexture(menuTex); SDL_DestroyTexture(bgTex); SDL_DestroyTexture(playerTex);
    SDL_DestroyTexture(boss1Tex); SDL_DestroyTexture(boss2Tex); SDL_DestroyTexture(enemyTex);
    SDL_DestroyTexture(bulletTex); SDL_DestroyTexture(heartTex);
    SDL_Quit();
    return 0;
}
void drawDigit(SDL_Renderer* renderer, int digit, float x, float y, float scale) {
    // Ma trận font chữ số 0-9 (1 = tô màu, 0 = không tô)
    static const int font[10][15] = {
        {1,1,1, 1,0,1, 1,0,1, 1,0,1, 1,1,1}, // 0
        {0,1,0, 1,1,0, 0,1,0, 0,1,0, 1,1,1}, // 1
        {1,1,1, 0,0,1, 1,1,1, 1,0,0, 1,1,1}, // 2
        {1,1,1, 0,0,1, 1,1,1, 0,0,1, 1,1,1}, // 3
        {1,0,1, 1,0,1, 1,1,1, 0,0,1, 0,0,1}, // 4
        {1,1,1, 1,0,0, 1,1,1, 0,0,1, 1,1,1}, // 5
        {1,1,1, 1,0,0, 1,1,1, 1,0,1, 1,1,1}, // 6
        {1,1,1, 0,0,1, 0,0,1, 0,0,1, 0,0,1}, // 7
        {1,1,1, 1,0,1, 1,1,1, 1,0,1, 1,1,1}, // 8
        {1,1,1, 1,0,1, 1,1,1, 0,0,1, 1,1,1}  // 9
    };
    for (int i = 0; i < 15; i++) {
        if (font[digit][i]) {
            SDL_FRect r = { x + (i % 3) * scale, y + (i / 3) * scale, scale, scale };
            SDL_RenderFillRect(renderer, &r);
        }
    }
}

void drawScore(SDL_Renderer* renderer, int score, float x, float y, float scale) {
    string s = to_string(score);
    float currentX = x;
    SDL_SetRenderDrawColor(renderer, 255, 215, 0, 255); // Màu vàng Gold cho điểm số
    for (char c : s) {
        if (c >= '0' && c <= '9') {
            drawDigit(renderer, c - '0', currentX, y, scale);
        }
        currentX += 4 * scale; // Khoảng cách giữa các số (3 cột pixel + 1 khoảng trống)
    }
}
