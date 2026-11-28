#include <easygame_extension_for_cpp>

int main() {
    easygame::make_window(name("showcase"), size(800, 600, pix), disp_name("easyX + easySound + easyGame Showcase"));

    // ЭТАП 1: Кнопка и звук
    bool btn_ok = false;
    easygame::window_color_fill(win_name("showcase"), color("midnight blue"), fill(full));
    easygame::window_text_print(win_name("showcase"), text("STAGE 1: UI Buttons & Sound"), pos(240, 100, pix), dpi(24), color("gold"));
    easygame::win_button(
        win_name("showcase"), button_name("start_demo"), button_text("START"),
        button_shape(circle), pos(centre), button_color("dodger blue"), button_text_color("white"),
        if_clicked(set_button_color("lime green"), btn_ok), button_else(btn_ok)
    );
    if (!btn_ok) return 0;
    easygame::play_preset(sound(coin));
    easygame::remove_button(win_name("showcase"), button_name("start_demo"));
    easygame::clear_window(win_name("showcase"));

    // ЭТАП 2: Поле ввода
    int lucky_num = 777;
    easygame::window_color_fill(win_name("showcase"), color("dark slate gray"), fill(full));
    easygame::window_text_print(win_name("showcase"), text("STAGE 2: Type any number & press ENTER"), pos(210, 180, pix), dpi(20), color("cyan"));
    easygame::make_input_box(
        win_name("showcase"), name("num_box"), size(300, 70, pix), pos(top_centre),
        input_box_text("Lucky number: "), input_box_color("white"), input_box_text_color("black"),
        input_to(lucky_num), take_only("numbers")
    );
    easygame::clear_window(win_name("showcase"), do_after(input_got == true));
    easygame::play_preset(sound(jump));
    // ЭТАП 3: 2D GPU-графика и синтезатор
    easygame::window_color_fill(win_name("showcase"), color("black"), fill(full));
    easygame::window_text_print(win_name("showcase"), text("STAGE 3: 2D Primitives & Synth"), pos(220, 50, pix), dpi(22), color("white"));
    easygame::window_text_print(win_name("showcase"), text("Your number:"), pos(290, 100, pix), dpi(18), color("light gray"));
    easygame::window_text_print(win_name("showcase"), get_text_from(lucky_num), pos(420, 100, pix), dpi(22), color("lime green"));

    easygame::window_draw_rect(win_name("showcase"), pos(100, 180, pix), size(140, 100, pix), color("crimson"), fill(full));
    easygame::window_draw_rect(win_name("showcase"), pos(100, 310, pix), size(140, 100, pix), color("cyan"), fill(outline));
    easygame::window_draw_circle(win_name("showcase"), pos(400, 230, pix), radius(50), color("gold"), fill(full));
    easygame::window_draw_circle(win_name("showcase"), pos(400, 360, pix), radius(50), color("magenta"), fill(outline));
    easygame::window_draw_line(win_name("showcase"), pos_from(550, 180), pos_to(700, 410), color("lime green"), thickness(4.0f));
    easygame::window_draw_line(win_name("showcase"), pos_from(700, 180), pos_to(550, 410), color("orange"), thickness(4.0f));
    // ЭТАП 4: 3D-движок + 2D HUD + Визуальный лазер
    float cam_x = 0.0f, cam_z = 8.5f, angle = 0.0f;
    int shots = 0, laser_frames = 0; bool fire_lock = false;

    while (easygame::window_is_open(win_name("showcase"))) {
        if (easygame::is_key_pressed(key("W")) || easygame::is_key_pressed(key("Up")))    cam_z -= 0.15f;
        if (easygame::is_key_pressed(key("S")) || easygame::is_key_pressed(key("Down")))  cam_z += 0.15f;
        if (easygame::is_key_pressed(key("A")) || easygame::is_key_pressed(key("Left")))  cam_x -= 0.15f;
        if (easygame::is_key_pressed(key("D")) || easygame::is_key_pressed(key("Right"))) cam_x += 0.15f;

        if (easygame::is_key_pressed(key("Space"))) {
            if (!fire_lock) { easygame::play_preset(sound(laser)); shots++; laser_frames = 8; fire_lock = true; }
        } else { fire_lock = false; }

        angle += 1.5f;
        easygame::clear_window(win_name("showcase"));
        easygame::window_color_fill(win_name("showcase"), color("navy"), fill(full));
        easygame::set_camera(pos3d(cam_x, 2.8f, cam_z), look_at(0, 0.5f, 0));

        easygame::draw_grid(color("dim gray"));
        easygame::draw_cube(pos3d(0, 1.0f, 0), size3d(1.8f, 1.8f, 1.8f), rot3d(angle, angle * 0.7f, 0), color(laser_frames > 0 ? "yellow" : "crimson"));
        easygame::draw_pyramid(pos3d(-3.3f, 1.0f, -1.0f), size3d(1.6f, 2.0f, 1.6f), rot3d(0, -angle, 0), color("gold"));
        easygame::draw_sphere(pos3d(3.3f, 1.0f, -1.0f), radius3d(1.1f), color("lime green"));

        // Визуальный луч лазера и вспышка при выстреле
        if (laser_frames > 0) {
            easygame::window_draw_line(pos_from(120, 600), pos_to(400, 285), color("red"), thickness(8.0f));
            easygame::window_draw_line(pos_from(680, 600), pos_to(400, 285), color("red"), thickness(8.0f));
            easygame::window_draw_line(pos_from(120, 600), pos_to(400, 285), color("white"), thickness(3.0f));
            easygame::window_draw_line(pos_from(680, 600), pos_to(400, 285), color("white"), thickness(3.0f));
            easygame::window_draw_circle(pos(400, 285), radius(18), color("yellow"), fill(full));
            laser_frames--;
        }

        easygame::window_text_print(text("STAGE 4: 3D Engine + Sound + 2D HUD"), pos(20, 30), dpi(18), color("gold"));
        easygame::window_text_print(text("Lucky Num: " + std::to_string(lucky_num) + " | Shots: " + std::to_string(shots)), pos(20, 60), dpi(16), color("cyan"));
        easygame::window_text_print(text("WASD: Move Camera | SPACE: Fire Laser"), pos(20, 570), dpi(14), color("white"));
        easygame::frame_delay(16ms);
    }
    easygame::kill_window(win_name("showcase"));
    return 0;
}
