#include <cstdint>
#include <fstream>
#include <istream>
#include <iterator>
#include <string>
#include <cctype>
#include <format>
#include <print>
#include <cstddef>
#include <vector>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <array>
#include <functional>
#include <utility>
#include <string_view>
#include <ranges>

using std::println;
using std::vector;

const char ROBOT = '@';
const char PATH = '.';
const char CRYSTAL = '#';
const char SHELTER = 'S';

struct Point {
    int y;
    int x;
    Point &operator=(const Point &) = default;
    bool operator==(const Point &) const = default;
    constexpr Point operator+(const Point &o) const { return Point{y + o.y, x + o.x}; }
};

template <>
struct std::formatter<Point> : std::formatter<std::string_view> {
    auto format(const Point &p, std::format_context &ctx) const {
        return std::format_to(ctx.out(), "({}, {})", p.y, p.x);
    }
};

struct Region {
    int width, height;
    vector<char> data;
    Point robot;
    Point shelter;

    bool contains(const Point &p) const {
        return p.y >= 0 && p.y < height && p.x >= 0 && p.x < width;
    }

    char getValue(int y, int x) const {
        return data[y*this->width + x];        
    }

    // Breadth-first search from robot to shelter over PATH cells.
    // Returns the minimum number of steps, or -1 if unreachable.
    int solveSingle() {
        if (robot == shelter) return 0;

        vector<int> dist(data.size(), -1);
        std::queue<Point> queue;
        dist[robot.y*width + robot.x] = 0;
        queue.push(robot);

        constexpr Point dirs[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
        while (!queue.empty()) {
            const Point cur = queue.front();
            queue.pop();
            const int d = dist[cur.y*width + cur.x];
            for (const auto &dir : dirs) {
                const Point next = cur + dir;
                if (!contains(next)) continue;
                const int idx = next.y*width + next.x;
                if (dist[idx] != -1 || getValue(next.y, next.x) != PATH) continue;
                dist[idx] = d + 1;
                if (next == shelter) return d + 1;
                queue.push(next);
            }
        }
        return -1;
    }
};

vector<Region> ReadRegions(std::istream &in) {
    std::string line1, line;
    vector<Point> robots;
    vector<Point> shelters;
    vector<Region> regions;

    if (!std::getline(in, line1) || line1.empty()) {
        return regions;
    }
    int fullWidth = static_cast<int>(line1.size());

    std::getline(in, line);
    const int numSubregions = std::ranges::distance(std::views::split(line,ROBOT)) - 1;
    const int width = (fullWidth-1)/numSubregions + 1;

    for (int r=0; r < numSubregions; r++) {
      Region region{};
      line[ r*(width-1) + 1 ] = PATH;
      region.data.insert(region.data.end(), line1.begin(), line1.begin()+width);
      region.data.insert(region.data.end(), line.begin() + r*(width-1), line.begin() + r*(width-1)+width);
      region.width = width;
      region.height = 2;
      region.robot = Point{1,1};
      regions.push_back(region);
    }

    while (std::getline(in, line) && !line.empty()) {
      for (int r=0; r < numSubregions; r++) {
        regions[r].height++;
        if (line.find(SHELTER) != std::string::npos) {
          // next to last line; record the location of the shelter
          line[r * (width - 1) + width - 2] = PATH;
          regions[r].shelter = Point{regions[r].height-1, width-2};
        }
        regions[r].data.insert(regions[r].data.end(),
                               line.begin() + r * (width - 1),
                               line.begin() + r * (width - 1) + width);
      }
    }
    
    return regions;
}

int64_t NumSteps(const vector<Region> &regions) {
    int64_t numSteps = 0;
    for (auto region : regions) {
        numSteps += region.solveSingle();
    }
    return numSteps;
}

struct StateHash {
    size_t operator()(const vector<int> &s) const {
        size_t h = 1469598103934665603ull;
        for (int v : s) h = (h ^ static_cast<size_t>(v)) * 1099511628211ull;
        return h;
    }
};

// A* search over the joint state of all robots. Each step moves every robot in the
// same direction (N/S/E/W), except a robot stays put if the move would enter a CRYSTAL.
// The heuristic is the largest remaining shortest-path distance (to its own shelter)
// of any single robot; one step moves a robot at most one cell closer, so it never
// overestimates. Returns the number of steps until all robots are on their shelters
// at the same time, or -1 if impossible.
int solveGroup(const vector<Region> &regions) {
    using State = vector<int>;  // cell index (y*width + x) per region
    const size_t n = regions.size();

    // Per-region distance from the shelter to every cell (-1 = unreachable).
    vector<vector<int>> toShelter(n);
    constexpr Point dirs[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (size_t r = 0; r < n; r++) {
        const Region &reg = regions[r];
        auto &dist = toShelter[r];
        dist.assign(reg.data.size(), -1);
        std::queue<Point> q;
        dist[reg.shelter.y*reg.width + reg.shelter.x] = 0;
        q.push(reg.shelter);
        while (!q.empty()) {
            const Point cur = q.front();
            q.pop();
            for (const auto &dir : dirs) {
                const Point p = cur + dir;
                const int idx = p.y*reg.width + p.x;
                if (dist[idx] != -1 || reg.getValue(p.y, p.x) == CRYSTAL) continue;
                dist[idx] = dist[cur.y*reg.width + cur.x] + 1;
                q.push(p);
            }
        }
    }

    auto heuristic = [&](const State &s) {
        int h = 0;
        for (size_t r = 0; r < n; r++) h = std::max(h, toShelter[r][s[r]]);
        return h;
    };

    State start(n), goal(n);
    for (size_t r = 0; r < n; r++) {
        start[r] = regions[r].robot.y*regions[r].width + regions[r].robot.x;
        goal[r] = regions[r].shelter.y*regions[r].width + regions[r].shelter.x;
        if (toShelter[r][start[r]] < 0) return -1;  // this robot can never reach its shelter
    }

    // Per-region index offset for each direction.
    vector<std::array<int, 4>> delta(n);
    for (size_t r = 0; r < n; r++)
        for (int d = 0; d < 4; d++) delta[r][d] = dirs[d].y*regions[r].width + dirs[d].x;

    struct Node {
        int f, g;
        State s;
        bool operator>(const Node &o) const { return f != o.f ? f > o.f : g < o.g; }
    };
    std::priority_queue<Node, vector<Node>, std::greater<Node>> open;
    std::unordered_map<State, int, StateHash> best;
    best[start] = 0;
    open.push({heuristic(start), 0, start});

    while (!open.empty()) {
        Node cur = std::move(const_cast<Node &>(open.top()));
        open.pop();
        if (cur.s == goal) return cur.g;
        if (cur.g > best[cur.s]) continue;  // stale queue entry
        for (int d = 0; d < 4; d++) {
            State next = cur.s;
            bool anyMoved = false;
            for (size_t r = 0; r < n; r++) {
                const int p = next[r] + delta[r][d];
                if (regions[r].data[p] == CRYSTAL) continue;
                next[r] = p;
                anyMoved = true;
            }
            if (!anyMoved) continue;
            const int g = cur.g + 1;
            auto [it, inserted] = best.try_emplace(next, g);
            if (!inserted) {
                if (it->second <= g) continue;
                it->second = g;
            }
            const int f = g + heuristic(next);
            open.push({f, g, std::move(next)});
        }
    }
    return -1;
}


int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);
    int64_t acc1 = 1, acc2 = 1;
    for (auto regions = ReadRegions(fin); regions.size() > 0; regions = ReadRegions(fin)) {
        println("region has {} subregions", regions.size());
        acc1 *= NumSteps(regions);
        auto steps2 = solveGroup(regions);
        // println("{} steps for part two",steps2);
        acc2 *= steps2;
    }
    println("Part 1: {}", acc1);
    println("Part 2: {}", acc2);

    return 0;
}