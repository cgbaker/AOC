#include <fstream>
#include <istream>
#include <string>
#include <cctype>
#include <print>
#include <cstddef>
#include <iterator>
#include <vector>

const char TREE = '#';

struct Square {
    int originX;
    int originY;
    int width;
};

struct Map {
    int size;  // width == height
    std::vector<char> data;

    char GetValue(int row, int col) const {
        return data[row*this->size + col];        
    }

    bool isValid(const Square &square) const {
        // std::println("checking {} {} {}",square.originX,square.originY,square.width);
        // we know that (originX,originY) is a tree, as well as (originX+width-1,originY)
        // check that other two corners, remembering the bound
        if (square.originX + square.width > this->size || square.originY + square.width > this->size) {
            return false;
        }
        char SW = this->GetValue(square.originY + square.width - 1, square.originX);
        char SE = this->GetValue(square.originY + square.width - 1, square.originX + square.width - 1);
        return SW == TREE && SE == TREE;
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
class Squares {
public:
    class iterator {
    public:
        using value_type = Square;
        using difference_type = std::ptrdiff_t;

        iterator() = default;
        iterator(const Map &map) : map_(&map) {
            left_ = FindTree(0, 0);
            right_ = left_ + 1;
            Seek();
        }

        Square operator*() const {
            return Square{.originX = left_, .originY = row_, .width = right_ - left_ + 1};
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
            // std::println("FindTree({},{})",row,col);
            if (row >= map_->size) return map_->size;
            for (; col < map_->size; ++col) {
                if (map_->GetValue(row, col) == TREE) return col;
            }
            return map_->size;
        }

        // Advance (row_, left_, right_) to the next valid pair at or after the current one.
        void Seek() {
        //   std::println("seeking from {} {} {}", row_, left_, right_);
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

    explicit Squares(const Map &map) : map_(&map) {}
    iterator begin() const { return iterator(*map_); }
    std::default_sentinel_t end() const { return {}; }

private:
    const Map *map_;
};

int CountSquares(const Map &map) {
  int count = 0;
  for ([[maybe_unused]] const Square &square : Squares(map)) {
    ++count;
  }
  return count;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    for (auto map = ReadMap(fin); map.size > 0; map = ReadMap(fin)) {
        std::println("{} size, {} squares", map.size, CountSquares(map));
    }

    return 0;
}