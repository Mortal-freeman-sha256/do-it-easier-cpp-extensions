#include <easyX_extension_for_cpp>
#include <cstdlib>
#include <ctime>

int main() {
    std::srand(std::time(nullptr));
    int secret = std::rand() % 100 + 1;
    int guess = 0;
    int attempts = 0;
    bool started = false;

    // 1. Создаем окно игры
    easyx::make_window(name("game"), size(600, 500, pix), disp_name("easyX Game: Guess 1..100"));
    easyx::window_color_fill(win_name("game"), color("midnight blue"), fill(full));

    // Заголовок и стартовая кнопка
    easyx::window_text_print(win_name("game"), text("GUESS THE NUMBER (1 - 100)"), pos(120, 120, pix), dpi(24), color("gold"));
    easyx::win_button(
        win_name("game"),
        button_name("start_btn"),
        button_text("PLAY!"),
        button_shape(circle),
        pos(centre),
        button_color("dodger blue"),
        button_text_color("white"),
        if_clicked(set_button_color("lime green"), started),
        button_else(started)
    );

    if (!started) return 0;

    easyx::remove_button(win_name("game"), button_name("start_btn"));
    easyx::clear_window(win_name("game"));

    // 2. Основной игровой цикл
    std::string hint = "Enter a number from 1 to 100 and press ENTER!";
    std::string hint_color = "white";

    while (true) {
        easyx::window_color_fill(win_name("game"), color("dark slate gray"), fill(full));
        easyx::window_text_print(win_name("game"), text("Attempts: " + std::to_string(attempts)), pos(30, 40, pix), dpi(18), color("light gray"));
        easyx::window_text_print(win_name("game"), text(hint), pos(90, 260, pix), dpi(20), color(hint_color));

        // Поле ввода числа сверху по центру
        easyx::make_input_box(
            win_name("game"),
            name("guess_box"),
            size(260, 80, pix),
            pos(top_centre),
            input_box_text("Your guess: "),
            input_box_color("white"),
            input_box_text_color("black"),
            input_to(guess),
            take_only("numbers")
        );

        // Ждем нажатия Enter и очищаем экран
        easyx::clear_window(win_name("game"), do_after(input_got == true));
        attempts++;

        if (guess == secret) {
            break; // Победа!
        } else if (guess < secret) {
            hint = std::to_string(guess) + " is TOO LOW! Try higher:";
            hint_color = "cyan";
        } else {
            hint = std::to_string(guess) + " is TOO HIGH! Try lower:";
            hint_color = "orange";
        }
    }

    // 3. Экран победы!
    easyx::window_color_fill(win_name("game"), color("dark green"), fill(full));
    easyx::window_draw_circle(win_name("game"), pos(300, 140, pix), radius(45), color("gold"), fill(full));
    easyx::window_draw_rect(win_name("game"), pos(285, 185, pix), size(30, 40, pix), color("gold"), fill(full));
    easyx::window_draw_rect(win_name("game"), pos(260, 225, pix), size(80, 15, pix), color("goldenrod"), fill(full));

    easyx::window_text_print(win_name("game"), text("VICTORY! Number was: " + std::to_string(secret)), pos(130, 300, pix), dpi(24), color("white"));
    easyx::window_text_print(win_name("game"), text("Total attempts: " + std::to_string(attempts)), pos(200, 345, pix), dpi(20), color("yellow"));
    easyx::kill_window(win_name("game"), wait(15s, after_spawning));

    return 0;
}
