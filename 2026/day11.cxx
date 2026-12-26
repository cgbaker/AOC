#include <algorithm>
#include <array>
#include <format>
#include <fstream>
#include <functional>
#include <limits>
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
#include <optional>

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
using std::optional;

struct Extent {
    int64_t low = std::numeric_limits<int64_t>::min();
    int64_t high = std::numeric_limits<int64_t>::max();
};

struct Values {
    Extent domain, range;
};

enum class IType {
    ACC,
    SUB,
};

enum class Comparison {
    GT,
    LT,
};

struct Conditional {
    Comparison comp;
    int64_t value;
};

struct Instruction {
    IType type;
    int64_t value;
    optional<Conditional> cond;

    bool applies(int64_t acc) const {
        if (!this->cond)
            return true;
        auto [comp, v] = *this->cond;
        return comp == Comparison::GT ? acc > v : acc < v;
    }

    int64_t apply(int64_t acc) const {
        if (!this->applies(acc)) return acc;
        return (this->type == IType::ACC) ? acc + this->value : this->value - acc;
    }

    vector<Values> apply(const vector<Values> &values) const {
        return {};    
    }
};

using Instructions = vector<Instruction>;

// Lines look like:
//   acc = acc + V [if acc (<|>) N]   -> ACC with value V
//   acc = V - acc [if acc (<|>) N]   -> SUB with value V
Instructions readProgram(std::istream &in) {
    Instructions program;
    string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        string lhs, eq, first;
        if (!(ss >> lhs >> eq >> first)) continue; // skip blank lines

        Instruction inst{};
        string tok, op;
        if (first == "acc") {
            inst.type = IType::ACC;
            ss >> op >> inst.value; // "+" V
        } else {
            inst.type = IType::SUB;
            inst.value = std::stoll(first);
            ss >> op >> tok; // "-" "acc"
        }

        string kw, reg, cmp;
        int64_t n;
        if (ss >> kw >> reg >> cmp >> n) {
            inst.cond = Conditional{cmp == ">" ? Comparison::GT : Comparison::LT, n};
        }
        program.push_back(inst);
    }
    return program;
}

int64_t runProgram(const Instructions &program, int64_t init) {
    int64_t acc = init;
    for (const auto &i : program) {
        acc = i.apply(acc);
    }
    return acc;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    auto program = readProgram(fin);

    println("Part 1: {}", runProgram(program, 2026));
    // println("Part 2: {}", generatePassword(params));

    return 0;
}