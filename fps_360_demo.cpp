#include <easygame_extension_for_cpp>
#include <vector>
#include <cstdlib>
#include <ctime>

struct Target {
    pos3d p;
    size3d s;
    std::string col;
    int shape_type; // 0 = куб, 1 = пирамида, 2 = сфера
};

int main() {
    std::srand(std::time(nullptr));
    easygame::make_window(name("fps"), size(800, 600, pix), disp_name("easyGame v2.0: 360 FPS Shooter"));
    easygame::enable_fps_camera(true, 0.16f, 0.14f);

    // Создаем 3D-мишени вокруг игрока на все 360 градусов
    std::vector<Target> targets = {
        {pos3d(0.0f, 1.5f, -6.0f),  size3d(1.6f, 1.6f, 1.6f), "crimson", 0},
        {pos3d(6.0f, 1.8f, 0.0f),   size3d(1.8f, 2.0f, 1.8f), "gold", 1},
        {pos3d(-6.0f, 1.5f, 2.0f),  size3d(1.8f, 1.8f, 1.8f), "lime green", 2},
        {pos3d(0.0f, 2.0f, 7.0f),   size3d(1.7f, 1.7f, 1.7f), "orange", 0},
        {pos3d(-4.5f, 1.8f, -5.0f), size3d(1.6f, 2.0f, 1.6f), "cyan", 1}
    };

    int score = 0, laser_frames = 0;
    bool fire_lock = false;
    pos3d beam_start(0, 0, 0), beam_end(0, 0, 0);
    float angle = 0.0f;

    while (easygame::window_is_open(win_name("fps"))) {
        angle += 1.5f;
        pos3d cam = easygame::get_camera_pos(win_name("fps"));
        pos3d dir = easygame::get_camera_dir(win_name("fps"));

        // Проверяем, наведен ли прицел на какую-либо 3D-мишень (Raycasting по хитбоксам)
        int aimed_idx = -1;
        for (int i = 0; i < (int)targets.size(); ++i) {
            if (easygame::ray_hit_box(cam, dir, targets[i].p, targets[i].s)) {
                aimed_idx = i;
                break;
            }
        }

        // Выстрел на ЛКМ (MouseLeft) или пробел (Space)
        if (easygame::is_key_pressed(key("MouseLeft")) || easygame::is_key_pressed(key("Space"))) {
            if (!fire_lock) {
                fire_lock = true;
                laser_frames = 6;
                // Начало настоящего 3D-луча чуть ниже и правее камеры (как из бластера)
                beam_start = pos3d(cam.x + dir.x * 0.6f, cam.y - 0.35f, cam.z + dir.z * 0.6f);

                if (aimed_idx != -1) {
                    beam_end = targets[aimed_idx].p;
                    easygame::play_preset(sound(explosion));
                    score += 100;
                    // Перемещаем сбитую мишень в случайную точку вокруг игрока (360°)
                    float rx = (std::rand() % 160 - 80) / 10.0f;
                    float rz = (std::rand() % 160 - 80) / 10.0f;
                    if (std::abs(rx) < 2.5f) rx = (rx >= 0 ? 3.5f : -3.5f);
                    targets[aimed_idx].p = pos3d(rx, 1.5f + (std::rand() % 15) / 10.0f, rz);
                } else {
                    beam_end = pos3d(cam.x + dir.x * 25.0f, cam.y + dir.y * 25.0f, cam.z + dir.z * 25.0f);
                    easygame::play_preset(sound(laser));
                }
            }
        } else {
            fire_lock = false;
        }

        // Отрисовка кадра
        easygame::clear_window(win_name("fps"));
        easygame::window_color_fill(win_name("fps"), color("midnight blue"), fill(full));
        easygame::draw_grid(color("dim gray"));

        // Рисуем все 3D-мишени
        for (int i = 0; i < (int)targets.size(); ++i) {
            std::string c = (i == aimed_idx) ? "white" : targets[i].col;
            if (targets[i].shape_type == 0)
                easygame::draw_cube(targets[i].p, targets[i].s, rot3d(angle, angle * 0.8f, 0), color(c));
            else if (targets[i].shape_type == 1)
                easygame::draw_pyramid(targets[i].p, targets[i].s, rot3d(0, angle, 0), color(c));
            else
                easygame::draw_sphere(targets[i].p, radius3d(targets[i].s.x * 0.5f), color(c));
        }

        // Настоящий 3D-луч лазера в пространстве
        if (laser_frames > 0) {
            easygame::draw_line_3d(pos3d_from(beam_start), pos3d_to(beam_end), color("red"), thickness(6.0f));
            easygame::draw_line_3d(pos3d_from(beam_start), pos3d_to(beam_end), color("yellow"), thickness(2.0f));
            laser_frames--;
        }

        // Умный прицел "+" в центре экрана (краснеет при наведении на хитбокс!)
        std::string cross_col = (aimed_idx != -1) ? "red" : "lime green";
        float cross_th = (aimed_idx != -1) ? 3.5f : 2.0f;
        easygame::window_draw_line(pos_from(388, 300), pos_to(412, 300), color(cross_col), thickness(cross_th));
        easygame::window_draw_line(pos_from(400, 288), pos_to(400, 312), color(cross_col), thickness(cross_th));

        // 2D HUD
        easygame::window_text_print(text("360 FPS SHOOTER | Score: " + std::to_string(score)), pos(20, 30), dpi(18), color("gold"));
        if (aimed_idx != -1) {
            easygame::window_text_print(text("[ TARGET LOCKED ]"), pos(330, 270), dpi(14), color("red"));
        }
        easygame::window_text_print(text("Mouse / Arrows: Look 360 | WASD: Move | LMB / SPACE: Shoot | ESC: Free Mouse"), pos(20, 575), dpi(14), color("white"));

        easygame::frame_delay(16ms);
    }

    easygame::kill_window(win_name("fps"));
    return 0;
}
