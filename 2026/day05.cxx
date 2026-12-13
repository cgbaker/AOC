#include <cstdint>
#include <fstream>
#include <istream>
#include <iterator>
#include <string>
#include <format>
#include <print>
#include <vector>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <array>
#include <functional>
#include <utility>
#include <string_view>
#include <ranges>
#include <map>
#include <set>
#include <numeric>

using std::println;
using std::vector;
using std::map;
using std::string;

enum class Op {
    Literal,
    Mult,
    Div,
    Oct,
    Bksp,
    Sub,
};

struct Button {
    Op op;
    int arg1;
    int arg2;
};

// [9] [*9] [/2] [1->9] [oct] [bksp]
vector<Button> sample = {
    {Op::Literal, 9, 0},
    {Op::Mult, 9, 0},
    {Op::Div, 2, 0},
    {Op::Sub, 1, 9},
    {Op::Oct, 0, 0},
    {Op::Bksp, 0, 0},
};
// [9] [bksp] [*9] [/2] [*5] [oct] [1->9] [0->2] [3]
vector<Button> input = {
    {Op::Literal, 9, 0},
    {Op::Bksp, 0, 0},
    {Op::Mult, 9, 0},
    {Op::Div, 2, 0},
    {Op::Mult, 5, 0},
    {Op::Oct, 0, 0},
    {Op::Sub, 1, 9},
    {Op::Sub, 0, 2},
    {Op::Literal, 3, 0},
};

int advance(int value, Button button) {
    auto [op, arg1, arg2] = button;
    switch (op)
    {
    case Op::Literal:
        if (value == 0)
            return arg1;
        return 10 * value + arg1;
    case Op::Mult:
        return value * arg1;
    case Op::Div:
        return value / arg1;
    case Op::Oct:
    {
        // Reinterpret value's octal digits as a decimal number (e.g. 9 -> 11)
        int result = 0, place = 1;
        while (value > 0)
        {
            result += (value % 8) * place;
            place *= 10;
            value /= 8;
        }
        return result;
    }
    case Op::Bksp:
        value /= 10;
        return value;
    case Op::Sub:
    {
        // Replace every digit arg1 with digit arg2 (e.g. 1->9 turns 121 into 929)
        string s = std::to_string(value);
        std::ranges::replace(s, static_cast<char>('0' + arg1), static_cast<char>('0' + arg2));
        return std::stoi(s);
    }
    }
    std::unreachable();
}

// Returns the values reachable from `value` by pressing each button once.
vector<int> nextSteps(int value, const vector<Button> &buttons) {
    vector<int> result;
    for (const auto &button : buttons) {
        result.push_back( advance(value, button) );
    }
    return result;
}

int Part1(const vector<Button> &buttons) {
    int startValue = 0;
    std::set<int> leaves;

    std::function<void(int, int)> visit = [&](int value, int depth) {
        vector<int> next;
        if (depth < 3) {
            next = nextSteps(value, buttons);
        }
        if (next.empty()) {
            leaves.insert(value);
            return;
        }
        for (int n : next) {
            visit(n, depth + 1);
        }
    };

    visit(startValue, 0);
    return std::accumulate(leaves.begin(), leaves.end(), 0);
}

int Part2(const vector<Button> &buttons) {
    int startValue = 0;
    std::set<int> leaves;

    // Every value reachable (staying <= 9999) counts.
    std::function<void(int)> visit = [&](int value) {
        if (!leaves.insert(value).second) {
            return;
        }
        for (int n : nextSteps(value, buttons)) {
            if (n <= 9999) {
                visit(n);
            }
        }
    };

    visit(startValue);
    return std::accumulate(leaves.begin(), leaves.end(), 0);
}

int main(int argc, char *argv[]) {

    println("Sample, Part 1: {}", Part1(sample));
    println("Input, Part 1: {}", Part1(input));

    println("Sample, Part 2: {}", Part2(sample));
    println("Input, Part 2: {}", Part2(input));

    return 0;
}