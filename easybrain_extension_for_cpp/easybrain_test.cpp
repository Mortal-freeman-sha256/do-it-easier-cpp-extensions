#include <easybrain_extension_for_cpp>
#include <iostream>

int main() {
    // 1. Обучение ИИ
    easybrain::teach_ai(ai_name("fighter"), for_action("fireball"), give_reward(+15));
    easybrain::teach_ai(ai_name("fighter"), for_action("heal"), give_reward(-5));
    std::cout << "Best move: " << easybrain::ask_ai(ai_name("fighter"), what_is(best_move)) << "\n";

    // 2. Поведение бота
    easybrain::make_bot(bot_name("orc"), start_with(state("patrol")));
    int hp = 15;
    easybrain::bot_rule(bot_name("orc"), if_true(hp < 20), then_switch_to(state("run_away")));
    std::cout << "Orc state: " << easybrain::get_state(bot_name("orc")) << "\n";

    // 3. Преследование цели
    pos2d enemy(0, 0), player(10, 0);
    easybrain::bot_chase(from_pos(enemy), target_pos(player), at_speed(2.5f));
    std::cout << "Enemy moved to: " << enemy.x << ", " << enemy.y << "\n";

    // 4. Взвешенное решение
    std::cout << "Tactic: " << easybrain::decide_between({ chance("attack", 70), chance("dodge", 30) }) << "\n";
    return 0;
}
