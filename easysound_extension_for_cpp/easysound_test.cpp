#include <easysound_extension_for_cpp>
#include <iostream>

int main() {
    std::cout << "1. Coin sound...\n";
    easysound::play_preset(sound(coin), wait_done(true));

    std::cout << "2. Laser sound...\n";
    easysound::play_preset(sound(laser), wait_done(true));

    std::cout << "3. Jump sound...\n";
    easysound::play_preset(sound(jump), wait_done(true));

    std::cout << "4. Explosion sound...\n";
    easysound::play_preset(sound(explosion), wait_done(true));

    std::cout << "5. Custom beep (880 Hz)...\n";
    easysound::beep(freq(880, hz), duration(250ms), wave(sine), volume(0.5f), wait_done(true));

    std::cout << "6. Victory fanfare!\n";
    easysound::play_preset(sound(win), wait_done(true));
    return 0;
}
