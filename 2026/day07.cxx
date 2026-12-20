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

using std::array;
using std::print;
using std::println;
using std::vector;
using std::map;
using std::set;
using std::string;
using std::queue;
using Point = utils::Point<float>;
using std::variant;

using Positions = map<string,Point>;

struct Equation {
    // Equation is sum(coeffs[i]*vars[i]) = constant
    vector<float> coeffs;
    vector<string> vars;
    Point constant{0.0f, 0.0f};
    bool reduce(const Positions &positions) {
        bool reduced = false;
        for (int i=0; i<coeffs.size(); ) {
            if (positions.contains(vars[i])) {
                reduced = true;
                constant -= positions.at(vars[i]) * coeffs[i];
                coeffs.erase(coeffs.begin() + i);
                vars.erase(vars.begin() + i);
            } else {
                ++i;
            }
        }
        return reduced;
    }
};

template <>
struct std::formatter<Equation> : std::formatter<std::string> {
    auto format(const Equation &e, auto &ctx) const {
        std::string s;
        for (size_t i = 0; i < e.coeffs.size(); ++i)
            s += std::format("{}*{} + ", e.coeffs[i], e.vars[i]);
        s += std::format(" = {}", e.constant);
        return std::formatter<std::string>::format(s, ctx);
    }
};

using Equations = vector<Equation>;

void readProblem(std::istream &in, Positions &positions, Equations &eqs) {
  string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::istringstream ls(line);
    string lbl, is, word;
    string a, b;
    Point delta;
    if (!(ls >> lbl >> is >> word) || is != "is") continue;

    if (word == "at") {
      Point p;
      char comma;
      if (ls >> p.x >> comma >> p.y && comma == ',')
        positions[lbl] = p;
    } else if (word == "between") {
      string andWord;
      if (ls >> a >> andWord >> b && andWord == "and") {
        // "lbl is between a and b"
        eqs.push_back(Equation{
            .coeffs = {0.5f,0.5f,-1.0f},
            .vars = {a, b, lbl},
        });
      }
    } else {
      // "lbl is +17,-161 from A" -- word holds "+17,-161"
      char comma;
      std::istringstream ds(word);
      string from;
      // lbl = delta + a
      // => lbl - a = delta
      if (ds >> delta.x >> comma >> delta.y && comma == ',' && ls >> from >> a && from == "from") {
        eqs.push_back(Equation{
            .coeffs = {1.0f, -1.0f},
            .vars =   { lbl,     a},
            .constant = delta,
        });
      }
    }
  }
}

bool solve(Positions &positions, Equations &equations) {
    while (!equations.empty()) {
        bool progress = false;
        for (auto it = equations.begin(); it != equations.end();) {
            progress |= it->reduce(positions);
            if (it->vars.size() == 1) {
                Equation eq = *it;
                positions[eq.vars[0]] = eq.constant / eq.coeffs[0];
                it = equations.erase(it);
            } else {
                it++;
            }
        }
        if (!progress) 
            return false;
    }
    return true;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    Positions positions;
    Equations equations;

    readProblem(fin, positions, equations);
    if (!solve(positions, equations)) {
        println("!!! Could not solve all values");
        println("{}",positions);
        println("{}",equations);
    }

    println("Part 1: {}", positions.at("SHOVEL"));
    println("Part 2: {}", positions.at("X"));

    return 0;
}