#include "easysound_extension_for_cpp"
#include <vector>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <algorithm>

namespace easysound {

static std::vector<int16_t> gen_tone(double f_start, double f_end, int ms, WaveType wt, float vol) {
    int rate = 44100;
    int samples = (rate * ms) / 1000;
    std::vector<int16_t> buf(samples);
    double phase = 0.0;
    for (int i = 0; i < samples; ++i) {
        double t = (double)i / samples;
        double f = f_start + (f_end - f_start) * t;
        double env = 1.0 - t * 0.6; // плавное затухание без щелчков
        double val = 0.0;
        if (wt == sine) val = std::sin(phase);
        else if (wt == square) val = std::sin(phase) >= 0 ? 0.7 : -0.7;
        else if (wt == saw) val = 2.0 * (phase / (2.0 * 3.14159265) - std::floor(phase / (2.0 * 3.14159265) + 0.5));
        else if (wt == noise) val = ((double)std::rand() / RAND_MAX) * 2.0 - 1.0;

        phase += 2.0 * 3.14159265 * f / rate;
        if (phase > 2.0 * 3.14159265) phase -= 2.0 * 3.14159265;
        double out = val * env * std::clamp(vol, 0.0f, 1.0f) * 32000.0;
        buf[i] = (int16_t)std::clamp(out, -32767.0, 32767.0);
    }
    return buf;
}

static void stream_pcm(std::vector<int16_t> pcm, PlayMode m) {
    auto task = [data = std::move(pcm)]() {
        FILE* pipe = popen("aplay -q -f S16_LE -r 44100 -c 1 2>/dev/null", "w");
        if (pipe) {
            fwrite(data.data(), sizeof(int16_t), data.size(), pipe);
            pclose(pipe);
        }
    };
    if (m == sync) task();
    else std::thread(std::move(task)).detach();
}

void play_file_impl(file f, mode m) {
    if (f.val.empty()) return;
    std::string cmd = "aplay -q \"" + f.val + "\" 2>/dev/null";
    if (m.val == sync) {
        int res = std::system(cmd.c_str()); (void)res;
    } else {
        std::thread([cmd]() { int res = std::system(cmd.c_str()); (void)res; }).detach();
    }
}

void beep_impl(freq f, duration d, wave w, volume v, mode m) {
    stream_pcm(gen_tone(f.val, f.val, d.ms.count(), w.val, v.val), m.val);
}

void play_preset_impl(sound s, volume v, mode m) {
    std::vector<int16_t> pcm;
    if (s.val == coin) {
        auto p1 = gen_tone(987.77, 987.77, 70, square, v.val);
        auto p2 = gen_tone(1318.51, 1318.51, 220, square, v.val);
        pcm.insert(pcm.end(), p1.begin(), p1.end());
        pcm.insert(pcm.end(), p2.begin(), p2.end());
    } else if (s.val == laser) {
        pcm = gen_tone(1100.0, 180.0, 180, saw, v.val);
    } else if (s.val == jump) {
        pcm = gen_tone(220.0, 620.0, 160, square, v.val);
    } else if (s.val == explosion) {
        pcm = gen_tone(120.0, 30.0, 450, noise, v.val);
    } else if (s.val == win) {
        for (double f : {523.25, 659.25, 783.99, 1046.50}) {
            auto n = gen_tone(f, f, 120, square, v.val);
            pcm.insert(pcm.end(), n.begin(), n.end());
        }
    } else if (s.val == gameover) {
        for (double f : {440.0, 392.0, 349.23, 293.66}) {
            auto n = gen_tone(f, f, 180, saw, v.val);
            pcm.insert(pcm.end(), n.begin(), n.end());
        }
    }
    stream_pcm(std::move(pcm), m.val);
}

void stop_all() {
    int res = std::system("pkill -9 aplay 2>/dev/null"); (void)res;
}
}
