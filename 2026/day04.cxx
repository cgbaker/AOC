#include <cstdint>
#include <fstream>
#include <istream>
#include <string>
#include <cctype>
#include <format>
#include <print>
#include <cstddef>
#include <vector>
#include <string_view>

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
    vector<Point> robots;
    vector<Point> shelters;

    char GetValue(int y, int x) const {
        return data[y*this->width + x];        
    }
};

Region ReadRegion(std::istream &in) {
    Region region{0, {}};
    std::string line;

    while (std::getline(in, line)) {
      if (line.empty()) {
        return region;
      }
      region.width = static_cast<int>(line.size());
      ++region.height;

      for (auto pos = line.find_first_of("@S"); pos != std::string::npos; pos = line.find_first_of("@S", pos + 1)) {
        if (line[pos] == ROBOT) {
          region.robots.push_back(Point{region.height - 1, static_cast<int>(pos)});
        } else {
          region.shelters.push_back(Point{region.height - 1, static_cast<int>(pos)});
        }
      }
      region.data.insert(region.data.end(), line.begin(), line.end());
    }
    return region;
}

int NumSteps(const Region &region) {
    return region.robots.size();
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);
    int32_t acc = 1;
    for (auto region = ReadRegion(fin); region.width > 0; region = ReadRegion(fin)) {
        println("region {}x{} has {} robots", region.width, region.height, region.robots.size());
        acc *= NumSteps(region);
    }
    println("Part 1: {}", acc);

    return 0;
}