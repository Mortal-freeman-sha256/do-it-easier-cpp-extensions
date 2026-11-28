#include <easygame_extension_for_cpp>
#include <easybrain_extension_for_cpp>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>

struct Demon {
    std::string id;
    pos3d p;
    size3d s;
    int hp;
    int shoot_cd;
    int beam_frames;
    pos3d beam_to;
    int strafe_dir;
};

int main() {
    std::srand((unsigned)std::time(nullptr));
    easygame::make_window(easygame::name("doom"), size(800, 600, pix), disp_name("easyDOOM 3D (easyGame + easyBrain)"));
    easygame::enable_fps_camera(true, 0.17f, 0.14f);

    int player_hp = 100, kills = 0, wave = 1;
    int p_laser_frames = 0, damage_flash = 0;
    bool fire_lock = false;
    pos3d p_beam_from(0,0,0), p_beam_to(0,0,0);

    auto spawn_wave = [&](int w) {
        std::vector<Demon> list;
        for (int i = 0; i < 3 + w; ++i) {
            std::string id = "demon_" + std::to_string(w) + "_" + std::to_string(i);
            float ang = (6.28318f / (3 + w)) * i;
            float dist = 10.0f + (std::rand() % 6);
            easybrain::make_bot(easybrain::name(id), state("chase"));
            list.push_back({id, pos3d(std::cos(ang)*dist, 1.4f, std::sin(ang)*dist), size3d(1.6f, 2.4f, 1.6f), 60 + w*20, 40 + (std::rand()%60), 0, pos3d(0,0,0), 1});
        }
        return list;
    };

    std::vector<Demon> demons = spawn_wave(wave);

    while (easygame::window_is_open(win_name("doom")) && player_hp > 0) {
        pos3d cam = easygame::get_camera_pos(win_name("doom"));
        pos3d dir = easygame::get_camera_dir(win_name("doom"));

        // Проверяем наведение прицела "+" на врагов
        int aimed = -1;
        for (int i = 0; i < (int)demons.size(); ++i) {
            if (easygame::ray_hit_box(cam, dir, demons[i].p, demons[i].s)) { aimed = i; break; }
        }

        // Выстрел игрока (ЛКМ или Space)
        if (easygame::is_key_pressed(key("MouseLeft")) || easygame::is_key_pressed(key("Space"))) {
            if (!fire_lock) {
                fire_lock = true; p_laser_frames = 5;
                p_beam_from = pos3d(cam.x + dir.x*0.5f, cam.y - 0.35f, cam.z + dir.z*0.5f);
                if (aimed != -1) {
                    p_beam_to = demons[aimed].p;
                    demons[aimed].hp -= 35;
                    easygame::play_preset(sound(laser));
                    if (demons[aimed].hp <= 0) {
                        easygame::play_preset(sound(explosion));
                        kills++;
                        demons.erase(demons.begin() + aimed);
                        aimed = -1;
                    }
                } else {
                    p_beam_to = pos3d(cam.x + dir.x*25.0f, cam.y + dir.y*25.0f, cam.z + dir.z*25.0f);
                    easygame::play_preset(sound(laser));
                }
            }
        } else { fire_lock = false; }

        if (demons.empty()) {
            wave++;
            player_hp = std::min(100, player_hp + 25);
            easygame::play_preset(sound(win));
            demons = spawn_wave(wave);
        }
        easygame::clear_window(win_name("doom"));
        easygame::window_color_fill(win_name("doom"), color(damage_flash > 0 ? "dark red" : "black"), fill(full));
        if (damage_flash > 0) damage_flash--;

        // Пол-арена и красные колонны по углам
        easygame::draw_grid(color("maroon"));
        for (float cx : {-12.0f, 12.0f})
            for (float cz : {-12.0f, 12.0f})
                easygame::draw_cube(pos3d(cx, 3.0f, cz), size3d(1.5f, 6.0f, 1.5f), rot3d(0,0,0), color("fire brick"));

        // ИИ и отрисовка каждого демона
        for (int i = 0; i < (int)demons.size(); ++i) {
            auto& d = demons[i];
            float dist = std::hypot(cam.x - d.p.x, cam.z - d.p.z);

            // easyBrain: выбор состояния (преследовать или стрелять)
            easybrain::set_state(easybrain::name(d.id), state("chase"), when(dist > 6.5f));
            easybrain::set_state(easybrain::name(d.id), state("attack"), when(dist <= 6.5f));

            if (easybrain::get_state(easybrain::name(d.id)) == "chase") {
                pos2d next_p = easybrain::step_to(from(d.p.x, d.p.z), to(cam.x, cam.z), speed(0.065f));
                d.p.x = next_p.x; d.p.z = next_p.y;
            } else {
                // В атаке демон маневрирует влево-вправо с помощью easybrain::choose
                if (std::rand() % 40 == 0)
                    d.strafe_dir = (easybrain::choose({{"left", 50}, {"right", 50}}) == "left") ? -1 : 1;
                float ang = std::atan2(cam.z - d.p.z, cam.x - d.p.x) + 1.57f * d.strafe_dir;
                d.p.x += std::cos(ang) * 0.04f;
                d.p.z += std::sin(ang) * 0.04f;
            }

            // Враг стреляет в игрока по таймеру
            d.shoot_cd--;
            if (d.shoot_cd <= 0) {
                d.shoot_cd = 75 + (std::rand() % 50);
                d.beam_frames = 8;
                // Целится в текущую точку игрока (если игрок двигается — промахнется!)
                d.beam_to = pos3d(cam.x, cam.y - 0.2f, cam.z);
                easygame::beep(freq(180, hz), duration(120ms), easygame::wave(saw), volume(0.4f));
                if (dist < 14.0f && (std::rand() % 100) < 55) {
                    player_hp -= 12;
                    damage_flash = 5;
                }
            }

            // Тело демона (красный куб + золотые рога/голова-пирамида + пушка)
            std::string body_col = (i == aimed) ? "white" : "crimson";
            easygame::draw_cube(d.p, d.s, rot3d(0, 0, 0), color(body_col));
            easygame::draw_pyramid(pos3d(d.p.x, d.p.y + 1.5f, d.p.z), size3d(1.2f, 0.9f, 1.2f), rot3d(0, 0, 0), color("gold"));
            easygame::draw_sphere(pos3d(d.p.x + 0.7f, d.p.y, d.p.z), radius3d(0.35f), color("lime green"));

            // Выстрел врага (зеленый плазменный 3D-луч)
            if (d.beam_frames > 0) {
                easygame::draw_line_3d(pos3d_from(d.p.x, d.p.y + 0.2f, d.p.z), pos3d_to(d.beam_to), color("lime green"), thickness(5.0f));
                d.beam_frames--;
            }
        }

        // Луч бластера игрока
        if (p_laser_frames > 0) {
            easygame::draw_line_3d(pos3d_from(p_beam_from), pos3d_to(p_beam_to), color("red"), thickness(6.0f));
            easygame::draw_line_3d(pos3d_from(p_beam_from), pos3d_to(p_beam_to), color("yellow"), thickness(2.0f));
            p_laser_frames--;
        }

        // Умный прицел "+"
        std::string cross = (aimed != -1) ? "red" : "lime green";
        easygame::window_draw_line(pos_from(388, 260), pos_to(412, 260), color(cross), thickness(3.0f));
        easygame::window_draw_line(pos_from(400, 248), pos_to(400, 272), color(cross), thickness(3.0f));

        // Оружие DOOM внизу по центру (с отдачей при выстреле)
        int recoil = (p_laser_frames > 0) ? 18 : 0;
        easygame::window_draw_rect(pos(365, 440 + recoil), size(70, 90), color("dim gray"), fill(full));
        easygame::window_draw_rect(pos(385, 420 + recoil), size(30, 30), color("light gray"), fill(full));
        if (p_laser_frames > 0) easygame::window_draw_circle(pos(400, 415), radius(22), color("orange"), fill(full));

        // Классическая нижняя панель статуса DOOM
        easygame::window_draw_rect(pos(0, 520), size(800, 80), color("dark slate gray"), fill(full));
        easygame::window_draw_line(pos_from(0, 520), pos_to(800, 520), color("gold"), thickness(3.0f));
        easygame::window_text_print(text("HEALTH: " + std::to_string(std::max(0, player_hp)) + "%"), pos(40, 565), dpi(24), color(player_hp > 30 ? "lime green" : "red"));
        easygame::window_text_print(text("WAVE: " + std::to_string(wave)), pos(330, 565), dpi(24), color("gold"));
        easygame::window_text_print(text("KILLS: " + std::to_string(kills)), pos(580, 565), dpi(24), color("cyan"));

        easygame::frame_delay(16ms);
    }

    // Экран Game Over, если HP упало до 0
    if (player_hp <= 0 && easygame::window_is_open(win_name("doom"))) {
        easygame::enable_fps_camera(false);
        easygame::play_preset(sound(gameover));
        easygame::clear_window(win_name("doom"));
        easygame::window_color_fill(win_name("doom"), color("dark red"), fill(full));
        easygame::window_text_print(text("YOU WERE SLAIN BY DEMONS!"), pos(190, 250), dpi(26), color("white"));
        easygame::window_text_print(text("Total Kills: " + std::to_string(kills) + " | Wave: " + std::to_string(wave)), pos(250, 300), dpi(20), color("gold"));
        easygame::kill_window(win_name("doom"), wait(6s, after_spawning));
    } else {
        easygame::kill_window(win_name("doom"));
    }
    return 0;
}
