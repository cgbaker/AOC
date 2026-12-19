#include <algorithm>
#include <functional>
#include <fstream>
#include <string>
#include <sstream>
#include <format>
#include <print>
#include <vector>
#include <map>
#include <set>
#include <queue>
#include <array>
#include <variant>

#include "utils.hxx"

using std::print;
using std::println;
using std::vector;
using std::map;
using std::set;
using std::string;
using std::queue;
using Point = utils::Point<float>;
using std::variant;

enum class InstructionType {
    Delta,
    Between,
};

struct Instruction {
    InstructionType iType;
    Point delta;
    string a, b;
    float alpha = 1.0f;
};

template <>
struct std::formatter<Instruction> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }
    auto format(const Instruction &i, auto &ctx) const {
        if (i.iType == InstructionType::Delta)
            return std::format_to(ctx.out(), "Delta{{{} from {}}}", i.delta, i.a);
        return std::format_to(ctx.out(), "Between{{{} and {}}}", i.a, i.b);
    }
};

using Positions = map<string,Point>;
using Instructions = map<string,Instruction>;

void readProblem(std::istream &in, Positions &positions, Instructions &instructions) {
  string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::istringstream ls(line);
    string key, is, word;
    if (!(ls >> key >> is >> word) || is != "is") continue;
    if (instructions.contains(key)) 
        println("{} already has an instruction", key);

    if (word == "at") {
      Point p;
      char comma;
      if (ls >> p.x >> comma >> p.y && comma == ',')
        positions[key] = p;
    } else if (word == "between") {
      Instruction ins;
      string andWord;
      ins.iType = InstructionType::Between;
      if (ls >> ins.a >> andWord >> ins.b && andWord == "and")
        instructions[key] = ins;
    } else {
      // "+17,-161 from A" -- word holds "+17,-161"
      Instruction ins;
      ins.iType = InstructionType::Delta;
      char comma;
      std::istringstream ds(word);
      string from;
      if (ds >> ins.delta.x >> comma >> ins.delta.y && comma == ',' &&
          ls >> from >> ins.a && from == "from")
        instructions[key] = ins;
    }
  }
}

Point evaluate(string label, Positions &positions, Instructions &instructions) {
    if (positions.contains(label)) {
        return positions.at(label);
    }
    if (instructions.contains(label)) {
        auto [iType, delta, a, b, alpha] = instructions.at(label);
        Point value{};
        switch (iType)
        {
        case InstructionType::Between:
            value = (evaluate(a, positions, instructions) + evaluate(b, positions, instructions)) / 2;
            break;
        case InstructionType::Delta:
            value = evaluate(a, positions, instructions) * alpha + delta;
            break;
        }
        positions[label] = value;
        return value;
    }
    throw std::runtime_error("no solution");
}

bool reducible(string lbl, Instruction inst, const Positions &positions) {
    vector<string> vars{lbl};
    auto [iType, delta, a, b, alpha] = inst;
    switch (iType)
    {
    case InstructionType::Between:
        vars.insert(vars.end(), {a,b});
        break;
    case InstructionType::Delta:
        vars.push_back(a);
        break;
    }
    return std::ranges::any_of(vars, [&](auto &k) { return positions.contains(k); });
}

void doReductions(const vector<string> &reducible, Instructions &instructions, Positions &positions) {
    for (auto lbl : reducible) {
        auto [iType, delta, a, b, alpha] = instructions.at(lbl);
        switch (iType)
        {
        case InstructionType::Between:
            // lbl = 0.5 a + 0.5 b
            // if we have any two, we can solve for the third
            // if we have only one, we can rewrite as a Delta instruction
            if (positions.contains(a) && positions.contains(b)) {
                auto val = evaluate(lbl, positions, instructions);
                positions[lbl] = val;
                instructions.erase(lbl);
            } else if (positions.contains(lbl) && positions.contains(a)) {
                // b = 2 (lhs - 0.5 a) = 2 * lhs - a
                auto lhs = positions.at(lbl);
                auto aval = positions.at(a);
                positions[b] = (lhs * 2) - aval;
                instructions.erase(lbl);
            } else if (positions.contains(lbl) && positions.contains(b)) {
                // a = 2 (lhs - 0.5 b) = 2 * lhs - b
                auto lhs = positions.at(lbl);
                auto bval = positions.at(b);
                positions[a] = (lhs * 2) - bval;
                instructions.erase(lbl);
            } else {
                if (positions.contains(lbl)) {
                    // lbl = 0.5 a + 0.5 b
                    // => 2 lbl = a + b
                    // => a = b * -1 + 2 lbl
                    auto lhs = positions.at(lbl);
                    instructions.erase(lbl);
                    instructions[a] = Instruction{
                        .iType = InstructionType::Delta,
                        .delta = lhs * 2,
                        .a = b,
                        .alpha = -1,
                    }; 
                } 
                else if (positions.contains(a)) {
                    // lbl = 0.5 a + 0.5 b
                    auto aVal = positions.at(a);
                    instructions[lbl] = Instruction{
                        .iType = InstructionType::Delta,
                        .delta = aVal * 0.5f,
                        .a = b,
                        .alpha = 0.5f,
                    }; 
                } 
                else if (positions.contains(b)) {
                    // lbl = 0.5 a + 0.5 b
                    auto bVal = positions.at(b);
                    instructions[lbl] = Instruction{
                        .iType = InstructionType::Delta,
                        .delta = bVal * 0.5f,
                        .a = a,
                        .alpha = 0.5f,
                    }; 
                } else {
                    throw new std::runtime_error("bad reduction");
                }
            }
            break;
        case InstructionType::Delta:
            if (positions.contains(a)) {
                auto val = evaluate(lbl, positions, instructions);
                positions[lbl] = val;
                instructions.erase(lbl);
            } else {
                // lhs = a + delta 
                // =>   a = lhs - delta
                instructions.erase(lbl);
                positions[a] = positions.at(lbl) - delta;
            }
            break;
        }
    }
}

bool canReduce(string lbl, Instruction inst, const Positions &positions) {
    vector<string> vars{lbl};
    auto [iType, delta, a, b, alpha] = inst;
    switch (iType)
    {
    case InstructionType::Between:
        vars.insert(vars.end(), {a,b});
        break;
    case InstructionType::Delta:
        vars.push_back(a);
        break;
    }
    return std::ranges::any_of(vars, [&](auto &k) { return positions.contains(k); });
}

bool solve(Positions &positions, Instructions &instructions) {
    while (!instructions.empty()) {
        vector<string> reducible;
        for (auto &[k, v] : instructions)
            if (canReduce(k, v, positions))
                reducible.push_back(k);
        if (reducible.empty())
            return false;
        doReductions(reducible, instructions, positions);
    }
    return true;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    Positions positions;
    Instructions instructions;

    readProblem(fin, positions, instructions);
    if (!solve(positions, instructions)) {
        println("!!! Could not solve all values");
        println("{}",positions);
        println("{}",instructions);
    }

    println("Part 1: {}", evaluate("SHOVEL", positions, instructions));
    println("Part 2: {}", evaluate("X", positions, instructions));

    return 0;
}