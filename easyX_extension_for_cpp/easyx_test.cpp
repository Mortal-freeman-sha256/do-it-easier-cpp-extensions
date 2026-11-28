#include <easyX_extension_for_cpp>
#include <cmath>
#include <cstdlib>

int main() {
    easyx::make_window(name("gpu_demo"), size(640, 480, pix), disp_name("easyX v1.0 GPU 60FPS"));

    float px = 320, py = 240;
    float cx = 150, cy = 150;
    int score = 0;

    // Неблокирующий игровой цикл 60 FPS
    while (easyx::window_is_open(win_name("gpu_demo"))) {
        // Управление WASD или стрелками без остановки потока
        if (easyx::is_key_pressed(key("W")) || easyx::is_key_pressed(key("Up")))    py -= 5;
        if (easyx::is_key_pressed(key("S")) || easyx::is_key_pressed(key("Down")))  py += 5;
        if (easyx::is_key_pressed(key("A")) || easyx::is_key_pressed(key("Left")))  px -= 5;
        if (easyx::is_key_pressed(key("D")) || easyx::is_key_pressed(key("Right"))) px += 5;

        // Проверка сбора золотой монеты
        if (std::hypot(px - cx, py - cy) < 35) {
            score++;
            cx = 60 + std::rand() % 520;
            cy = 80 + std::rand() % 340;
        }

        // Отрисовка кадра на GPU (никакого мерцания благодаря двойной буферизации)
        easyx::clear_window(win_name("gpu_demo"));
        easyx::window_color_fill(win_name("gpu_demo"), color("midnight blue"), fill(full));

        // Сглаженная линия от игрока к монете
        easyx::window_draw_line(win_name("gpu_demo"), pos_from((int)px, (int)py), pos_to((int)cx, (int)cy), color("cyan"), thickness(2.0f));

        // Золотая монета и объемный игрок
        easyx::window_draw_circle(win_name("gpu_demo"), pos((int)cx, (int)cy), radius(14), color("gold"), fill(full));
        easyx::window_draw_circle(win_name("gpu_demo"), pos((int)px, (int)py), radius(22), color("lime green"), fill(full));

        // Счет и подсказка
        easyx::window_text_print(win_name("gpu_demo"), text("GPU 60 FPS | Score: " + std::to_string(score)), pos(20, 30), dpi(18), color("white"));
        easyx::window_text_print(win_name("gpu_demo"), text("Move: W A S D or Arrows"), pos(20, 460), dpi(14), color("light gray"));

        easyx::frame_delay(16ms);
    }

    easyx::kill_window(win_name("gpu_demo"));
    return 0;
}
