#include <fstream>
#include <istream>
#include <string>
#include <cctype>
#include <format>
#include <print>
#include <cstddef>
#include <iterator>
#include <vector>
#include <string_view>

using std::println;

const char TREE = '#';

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

struct GridAlignedSquare {
    int originX;
    int originY;
    int width;
};

struct RotatedSquare {
    Point first;
    Point second;
    Point Third() const {
      int y1 = first.y;
      int x1 = first.x;
      int y2 = second.y;
      int x2 = second.x;
      return Point {
        .y = y1+x2-x1,
        .x = x1-(y2-y1)
      };
    }
    Point Fourth() const {
      int y1 = first.y;
      int x1 = first.x;
      int y2 = second.y;
      int x2 = second.x;
      return Point {
        .y = y2+x2-x1,
        .x = x2-(y2-y1)
      };
    }
};

struct Map {
    int size;  // width == height
    std::vector<char> data;

    char GetValue(int row, int col) const {
        return data[row*this->size + col];        
    }

    bool isValid(const GridAlignedSquare &square) const {
        // we know that (originX,originY) is a tree, as well as (originX+width-1,originY)
        // check that other two corners, remembering the bound
        if (square.originX + square.width > this->size || square.originY + square.width > this->size) {
            return false;
        }
        char SW = this->GetValue(square.originY + square.width - 1, square.originX);
        char SE = this->GetValue(square.originY + square.width - 1, square.originX + square.width - 1);
        return SW == TREE && SE == TREE;
    }

    bool isValid(const RotatedSquare &square) const {
        auto third = square.Third();
        auto fourth = square.Fourth();
        if (third.x < 0 || third.x >= this->size || third.y < 0 || third.y >= this->size) return false;
        if (fourth.x < 0 || fourth.x >= this->size || fourth.y < 0 || fourth.y >= this->size) return false;
        if (this->GetValue(third.y, third.x) == TREE && this->GetValue(fourth.y, fourth.x) == TREE) return true;
        return false;
    }
};

Map ReadMap(std::istream &in) {
    Map map{0, {}};
    std::string line;

    if (!std::getline(in, line)) {
        return map;
    }
    map.size = static_cast<int>(line.size());
    map.data.reserve(static_cast<size_t>(map.size) * map.size);

    map.data.insert(map.data.end(), line.begin(), line.end());
    for (int i = 1; i < map.size && std::getline(in, line); ++i) {
        map.data.insert(map.data.end(), line.begin(), line.end());
    }

    return map;
}

// A range of Squares: for each row, every pair of TREEs (left < right) is the
// top edge of a Square whose width counts both corner cells (right - left + 1).
// `map` is held by pointer; it must outlive the range and its iterators.
class GridAlignedSquares {
public:
    class iterator {
    public:
        using value_type = GridAlignedSquare;
        using difference_type = std::ptrdiff_t;

        iterator() = default;
        iterator(const Map &map) : map_(&map) {
            left_ = FindTree(0, 0);
            right_ = left_ + 1;
            Seek();
        }

        GridAlignedSquare operator*() const {
            return GridAlignedSquare{.originX = left_, .originY = row_, .width = right_ - left_ + 1};
        }
        iterator &operator++() {
            ++right_;
            Seek();
            return *this;
        }
        void operator++(int) { ++*this; }
        bool operator==(std::default_sentinel_t) const { return row_ >= map_->size; }

    private:
        // First column >= col in `row` holding a TREE, or map_->size if none.
        int FindTree(int row, int col) const {
            if (row >= map_->size) return map_->size;
            for (; col < map_->size; ++col) {
                if (map_->GetValue(row, col) == TREE) return col;
            }
            return map_->size;
        }

        // Advance (row_, left_, right_) to the next valid pair at or after the current one.
        void Seek() {
          while (row_ < map_->size) {
            if (left_ < map_->size) {
              right_ = FindTree(row_, right_);
              if (right_ < map_->size) {
                if (map_->isValid(**this))
                  return;
                ++right_; // invalid Square: skip to the next candidate
                continue;
              }
              left_ = FindTree(row_, left_ + 1);
              right_ = left_ + 1;
            } else {
              ++row_;
              left_ = FindTree(row_, 0);
              right_ = left_ + 1;
            }
          }
        }

        const Map *map_ = nullptr;
        int row_ = 0;
        int left_ = 0;
        int right_ = 0;
    };

    explicit GridAlignedSquares(const Map &map) : map_(&map) {}
    iterator begin() const { return iterator(*map_); }
    std::default_sentinel_t end() const { return {}; }

private:
    const Map *map_;
};

// A range of Squares: for each row, every pair of TREEs (left < right) is the
// top edge of a Square whose width counts both corner cells (right - left + 1).
// `map` is held by pointer; it must outlive the range and its iterators.
class RotatedSquares {
public:
    class iterator {
    public:
        using value_type = RotatedSquare;
        using difference_type = std::ptrdiff_t;

        iterator() = default;
        iterator(const Map &map) : map_(&map), end_(Point{map.size,map.size}) {
            AdvanceFirst();
            second_ = Point{.y=first_.y, .x=first_.x+1};
            Seek();
        }

        RotatedSquare operator*() const {
            return RotatedSquare{
                .first = first_,
                .second = second_,
            };
        }
        iterator &operator++() {
            second_.x++;
            Seek();
            return *this;
        }
        void operator++(int) { ++*this; }
        bool operator==(std::default_sentinel_t) const { return first_.y >= map_->size; }

    private:

        // First Point after (row,col) holding a TREE, or (map_->size,map_->size) if none.
        void AdvanceFirst() {
            int curIdx = first_.y * map_->size + first_.x;
            auto pos = std::string_view(map_->data).find(TREE,curIdx);
            if (pos != std::string_view::npos) {
                first_ = Point{.y = static_cast<int>(pos)/map_->size, .x = static_cast<int>(pos)%map_->size};
            } else {
                first_ = end_;
            }
        }

        // First Point with x > col, y => row holding a TREE, or (map_->size,map_->size) if none.
        // This is a potential NE corner of the square, where `first` is the NW corner
        Point FindSecondTree(int row, int col) const {
            while (row < map_->size) {
                while (col < map_->size) {
                    if (map_->GetValue(row, col) == TREE) {
                      return Point{.y = row, .x = col};
                    }
                    ++col;
                }
                row++;
                col=first_.x+1;
            }
            return end_;
        }

        // Advance second_ to the next valid pair at or after the current one; when exhausted, advance first_
        void Seek() {
          while (first_.y < map_->size) {
            if (first_.x < map_->size) {
              // first is still in the map
              second_ = FindSecondTree(second_.y, second_.x);
              if (second_.x < map_->size && second_.y < map_->size) {
                if (map_->isValid(**this))
                  return;
                second_.x++;
                continue;
              }
              ++first_.x;
              AdvanceFirst();
              second_ = Point{first_.y, first_.x+1};
            } else {
              // advance first_ to the next row
              ++first_.y; first_.x = 0;
              AdvanceFirst();
              second_ = Point{first_.y, first_.x+1};
            }
          }
        }

        const Map *map_ = nullptr;
        const Point end_ = Point{0,0};
        Point first_ = Point{0,0};
        Point second_ = Point{0,0};
    };

    explicit RotatedSquares(const Map &map) : map_(&map) {}
    iterator begin() const { return iterator(*map_); }
    std::default_sentinel_t end() const { return {}; }

private:
    const Map *map_;
};

int CountSquares(const Map &map, bool part1) {
  int count = 0;
  if (part1) {
    for ([[maybe_unused]] const GridAlignedSquare &square : GridAlignedSquares(map)) {
      ++count;
    }
  } else {
    for ([[maybe_unused]] const RotatedSquare &square : RotatedSquares(map)) {
      ++count;
    }
  }
  return count;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);
    for (auto map = ReadMap(fin); map.size > 0; map = ReadMap(fin)) {
        println("{} size, {} squares", map.size, CountSquares(map,false));
    }

    return 0;
}