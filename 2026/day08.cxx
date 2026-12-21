#include <algorithm>
#include <array>
#include <format>
#include <fstream>
#include <functional>
#include <map>
#include <print>
#include <queue>
#include <ranges>
#include <set>
#include <span>
#include <sstream>
#include <stack>
#include <string>
#include <variant>
#include <vector>

using std::array;
using std::map;
using std::print;
using std::println;
using std::queue;
using std::set;
using std::stack;
using std::string;
using std::vector;
using std::span;
using std::variant;

struct Password {
    string seed;
    int start, length;
};

template <>
struct std::formatter<Password> : std::formatter<std::string> {
    auto format(const Password &p, std::format_context &ctx) const {
        return std::format_to(ctx.out(), "Password(seed={}, start={}, length={})",
                              p.seed, p.start, p.length);
    }
};

Password readProblem(std::istream &in) {
    Password p;
    string label1, label2;
    in >> label1 >> p.seed;                  // "Seed:" abcde
    in >> label1 >> label2 >> p.start;       // "Password" "start:" 60
    in >> label1 >> label2 >> p.length;      // "Password" "length:" 8
    return p;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    auto password = readProblem(fin);
    println("seed/params: {}", password);

    // println("Part 1: {}", x[labels.at("SHOVEL")]);
    // println("Part 2: {}", x[labels.at("X")]);

    return 0;
}