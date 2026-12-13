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

using std::println;
using std::vector;
using std::map;
using std::string;

using Problem = map<char,vector<int>>;

Problem &operator+=(Problem &lhs, const Problem &rhs) {
    for (const auto &[key, values] : rhs) {
        auto &dest = lhs[key];
        dest.insert(dest.end(), values.begin(), values.end());
    }
    return lhs;
}

Problem ReadProblem(const string &line) {
    Problem problem{};
    for (int i=0; i<line.size(); i++) {
        if (line[i] != '?') {
            problem[line[i]].push_back(i);
        }
    }
    return problem;
}

bool hasSolution(int N, const Problem &problem) {
    const char EMPTY = '\0';
    vector<char> solution(N, EMPTY);
    for (const auto &[letter, positions] : problem) {
        for (const auto &p : positions) {
            int inputPos = p % N;
            if (solution[inputPos] == EMPTY || solution[inputPos] == letter) {
                solution[inputPos] = letter;
            } else {
                return false;
            }
        }
    }
    return true;
}

int MinimumSolution(const Problem &problem) {
    const int numDistinct = problem.size();
    if (numDistinct == 0) return 1;
    for (int N=numDistinct; ; N++) {
        if (hasSolution(N, problem)) {
            return N;
        }
    }
    throw new std::runtime_error("did not find solution");
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);
    int64_t acc1 = 0;
    string line;
    string bigLine;

    while (std::getline(fin, line) && !line.empty()) {
        bigLine += line;
        Problem problem = ReadProblem(line);
        int min = MinimumSolution(problem);
        acc1 += min;
    }
    println("Part 1: {}", acc1);

    Problem bigProblem = ReadProblem(bigLine);
    println("Part 2: {}", MinimumSolution(bigProblem));

    return 0;
}