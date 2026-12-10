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

    char GetValue(int y, int x) const {
        return data[y*this->width + x];        
    }

    // Breadth-first search from robot to shelter over PATH cells.
    // Returns the minimum number of steps, or -1 if unreachable.
    int solve() {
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
                const Point next{cur.y + dir.y, cur.x + dir.x};
                if (next.y < 0 || next.y >= height || next.x < 0 || next.x >= width) continue;
                const int idx = next.y*width + next.x;
                if (dist[idx] != -1 || GetValue(next.y, next.x) != PATH) continue;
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
        numSteps += region.solve();
    }
    return numSteps;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);
    int64_t acc = 1;
    for (auto regions = ReadRegions(fin); regions.size() > 0; regions = ReadRegions(fin)) {
        println("region has {} subregions", regions.size());
        acc *= NumSteps(regions);
    }
    println("Part 1: {}", acc);

    return 0;
}