#include <easygame_extension_for_cpp>

int main() {
    easygame::make_window(name("3d_world"), size(800, 600, pix), disp_name("easyGame 3D + Sound Engine"));
    float cam_x = 0.0f, cam_z = 8.0f, angle = 0.0f;

    while (easygame::window_is_open(win_name("3d_world"))) {
        if (easygame::is_key_pressed(key("W")) || easygame::is_key_pressed(key("Up")))    cam_z -= 0.15f;
        if (easygame::is_key_pressed(key("S")) || easygame::is_key_pressed(key("Down")))  cam_z += 0.15f;
        if (easygame::is_key_pressed(key("A")) || easygame::is_key_pressed(key("Left")))  cam_x -= 0.15f;
        if (easygame::is_key_pressed(key("D")) || easygame::is_key_pressed(key("Right"))) cam_x += 0.15f;
        if (easygame::is_key_pressed(key("Space"))) easygame::play_preset(sound(laser));

        angle += 1.5f;
        easygame::clear_window();
        easygame::window_color_fill(color("midnight blue"));
        easygame::set_camera(pos3d(cam_x, 2.5f, cam_z), look_at(0, 0, 0));

        // 3D-сцена: пол-сетка, вращающийся куб, пирамида и сфера
        easygame::draw_grid(color("dim gray"));
        easygame::draw_cube(pos3d(0, 1.0f, 0), size3d(1.8f, 1.8f, 1.8f), rot3d(angle, angle * 0.7f, 0), color("crimson"));
        easygame::draw_pyramid(pos3d(-3.2f, 1.0f, -1.0f), size3d(1.6f, 2.0f, 1.6f), rot3d(0, -angle, 0), color("gold"));
        easygame::draw_sphere(pos3d(3.2f, 1.0f, -1.0f), radius3d(1.1f), color("lime green"));

        // 2D HUD поверх 3D
        easygame::window_text_print(text("easyGame 3D | WASD: Move Camera | SPACE: Laser Sound"), pos(20, 30), dpi(16), color("white"));
        easygame::frame_delay(16ms);
    }
    easygame::kill_window();
    return 0;
}
