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
#include <cmath>
#include <limits>

#include "utils.hxx"

using std::print;
using std::println;
using std::vector;
using std::map;
using std::set;
using std::string;
using std::queue;
using utils::Point;

enum class InstructionType {
    Delta,
    Between,
};

struct Instruction {
    InstructionType iType;
    Point delta;
    string a, b;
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
    auto [iType, delta, a, b] = instructions.at(label);
    Point value{};
    switch (iType) {
        case InstructionType::Between: 
            value = (evaluate(a, positions, instructions) + evaluate(b, positions, instructions))/2;
            break;
        case InstructionType::Delta:
            value = evaluate(a, positions, instructions) + delta;
            break;
    }
    positions[label] = value;
    return value;
}

Point solveProblem(Positions &positions, Instructions &instructions) {
    return evaluate("SHOVEL", positions, instructions);
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    Positions positions;
    Instructions instructions;

    readProblem(fin, positions, instructions);

    println("Part 1: {}", solveProblem(positions, instructions));

    return 0;
}