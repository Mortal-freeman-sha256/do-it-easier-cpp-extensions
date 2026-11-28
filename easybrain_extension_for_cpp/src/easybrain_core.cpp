#include "easybrain_extension_for_cpp"
#include <map>
#include <cmath>
#include <cstdlib>
#include <ctime>

namespace easybrain {
static std::map<std::string, std::map<std::string, double>> memory;
static std::map<std::string, std::string> bots;
static bool seeded = false;

static void init_rng() { if (!seeded) { std::srand((unsigned)std::time(nullptr)); seeded = true; } }

void reward_impl(name n, action a, score s) {
    memory[n.val][a.val] += s.val;
}

std::string best_action_impl(name n) {
    auto it = memory.find(n.val);
    if (it == memory.end() || it->second.empty()) return "none";
    std::string best;
    double max_v = -1e18;
    for (const auto& kv : it->second) {
        if (kv.second > max_v) { max_v = kv.second; best = kv.first; }
    }
    return best;
}

std::string choose_impl(std::vector<std::pair<std::string, int>> options) {
    init_rng();
    int total = 0;
    for (const auto& o : options) if (o.second > 0) total += o.second;
    if (total <= 0) return options.empty() ? "" : options.front().first;
    int r = std::rand() % total, acc = 0;
    for (const auto& o : options) {
        if (o.second <= 0) continue;
        acc += o.second;
        if (r < acc) return o.first;
    }
    return options.back().first;
}

void make_bot_impl(name n, state s) { bots[n.val] = s.val; }
void set_state_impl(name n, state s, when w) { if (w.cond) bots[n.val] = s.val; }
std::string get_state_impl(name n) { auto it = bots.find(n.val); return it != bots.end() ? it->second : "none"; }

pos2d step_to_impl(from f, to t, speed sp) {
    float dx = t.x - f.x, dy = t.y - f.y;
    float dist = std::hypot(dx, dy);
    if (dist <= sp.val || dist < 0.0001f) return pos2d(t.x, t.y);
    return pos2d(f.x + (dx / dist) * sp.val, f.y + (dy / dist) * sp.val);
}
}
