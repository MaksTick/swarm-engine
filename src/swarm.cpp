#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int width = 256, height = 96, count = 1000;
constexpr int spacing = 64, walls = 4, halfWall = 3, radius = 7;
constexpr int span = spacing - 2 * halfWall;
static_assert(walls * spacing == width);
const std::array<std::vector<int>, walls> gates{{
    {16, 48, 80}, {31, 65}, {14, 46, 78}, {29, 63}
}};
using Route = std::array<int, walls + 1>;
struct Agent {
    Route route;
    int x, y, color;
};

bool open(int wall, int y) {
    for (int center : gates[wall])
        if (std::abs(y - center) <= radius) return true;
    return false;
}

// One sampled waypoint per opening. Duplicate the start at the far seam.
Route plan(std::mt19937& rng) {
    std::array<std::vector<int>, walls + 1> rows;
    for (int w = 0; w < walls; ++w)
        for (int center : gates[w])
            rows[w].push_back(center + int(rng() % (2 * radius + 1)) - radius);
    rows[0] = {rows[0][rng() % rows[0].size()]};
    rows[walls] = rows[0];

    // Shortest path on the layered graph. Random tolls vary gate preferences.
    std::array<std::vector<int>, walls + 1> parent;
    std::vector<int> costs{0};
    for (int w = 1; w <= walls; ++w) {
        std::vector<int> next;
        for (int y : rows[w]) {
            int best = 1000000, from = -1;
            for (size_t i = 0; i < costs.size(); ++i) {
                int dy = y - rows[w - 1][i];
                int cost = costs[i] + dy * dy;
                if (cost < best) {
                    best = cost;
                    from = int(i);
                }
            }
            next.push_back(best + int(rng() % 1600));
            parent[w].push_back(from);
        }
        costs.swap(next);
    }
    Route route{};
    int index = 0;
    for (int w = walls; w > 0; --w) {
        route[w] = rows[w][index];
        index = parent[w][index];
    }
    route[0] = rows[0][index];
    return route;
}

int position(const Route& route, int x) {
    int phase = (x + width - spacing / 2) % width;
    int w = phase / spacing;
    double t = std::clamp(phase % spacing - halfWall, 0, span) / double(span);
    double blend = t * t * (3 - 2 * t);
    return int(std::lround(route[w] + (route[w + 1] - route[w]) * blend));
}

using Swarm = std::array<Agent, count>;
Swarm create() {
    std::mt19937 rng(741);
    Swarm swarm{};
    for (auto& a : swarm) {
        a.route = plan(rng);
        a.x = int(rng() % width);
        a.y = position(a.route, a.x);
        a.color = int(rng() % 5);
    }
    return swarm;
}

void step(Swarm& swarm) {
    for (auto& a : swarm) {
        a.x = (a.x + 1) % width;
        a.y = position(a.route, a.x);
    }
}

void check(bool ok) {
    if (!ok) throw std::runtime_error("simulation invariant failed");
}

void test() {
    auto swarm = create();
    const auto start = create();
    bool visited[walls][height]{};
    for (int tick = 0; tick < width; ++tick) {
        for (auto& a : swarm) {
            check(a.x >= 0 && a.x < width && a.y >= 0 && a.y < height);
            check(a.route.front() == a.route.back());
            int w = a.x / spacing;
            if (std::abs(a.x % spacing - spacing / 2) <= halfWall) {
                check(open(w, a.y));
                visited[w][a.y] = true;
            }
        }
        step(swarm);
    }
    for (int w = 0; w < walls; ++w)
        for (int c : gates[w])
            check(std::any_of(visited[w]+c-radius, visited[w]+c+radius+1,
                              [](bool seen){ return seen; }));
    for (int i = 0; i < count; ++i) {
        const auto& a = swarm[i];
        const auto& b = start[i];
        check(a.route == b.route && a.x == b.x && a.y == b.y && a.color == b.color);
    }
    std::cout << "PASS: bounds, wall clearance, gate coverage, repeatability, loop closure\n";
}

void bench() {
    using Clock = std::chrono::steady_clock;
    constexpr int ticks = 10000;
    auto swarm = create();
    std::vector<double> samples;
    unsigned checksum = 0;
    for (int trial = 0; trial < 8; ++trial) {
        auto start = Clock::now();
        for (int tick = 0; tick < ticks; ++tick) {
            step(swarm);
            checksum += swarm[tick % count].y;
        }
        auto us = std::chrono::duration<double, std::micro>(Clock::now()-start).count();
        if (trial) samples.push_back(us / ticks);
    }
    std::sort(samples.begin(), samples.end());
    std::cout << "us/tick min " << samples.front() << " median " << samples[3]
              << " max " << samples.back() << " checksum " << checksum << '\n';
}

void record() {
    auto swarm = create();
    std::cout << width << ' ' << height << ' ' << count << ' ' << halfWall << '\n';
    for (int w = 0; w < walls; ++w) {
        std::cout << spacing / 2 + spacing * w;
        for (int y = 0; y < height; ++y) std::cout << ' ' << !open(w,y);
        std::cout << '\n';
    }
    std::cout << "frames\n";
    for (int tick = 0; tick < width; ++tick) {
        for (const auto& a : swarm)
            std::cout << a.x << ' ' << a.y << ' ' << a.color << '\n';
        step(swarm);
    }
}
}

int main(int argc, char** argv) {
    std::string mode = argc == 2 ? argv[1] : "";
    if (argc == 1) record();
    else if (mode == "test") test();
    else if (mode == "bench") bench();
    else return 2;
}
