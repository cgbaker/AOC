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

using Problem = map<char,vector<int>>;

Problem ReadProblem(std::istream &in) {
    std::string line;

    Problem problem{};

    if (!std::getline(in, line) || line.empty()) {
        return problem;
    }
    // print("{}: ",line);
    for (int i=0; i<line.size(); i++) {
        problem[line[i]].push_back(i);
    }
    // println("{}", problem);
    return problem;
}

bool hasSolution(int N, const Problem &problem) {
    const char EMPTY = '\0';
    vector<char> solution(N, EMPTY);
    for (const auto &[letter, positions] : problem) {
        if (letter == '?') continue;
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
    const int numDistinct = problem.size() - problem.count('?');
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
    for (auto problem = ReadProblem(fin); !problem.empty(); problem = ReadProblem(fin)) {
        int min = MinimumSolution(problem);
        // println("{}", min);
        acc1 += min;
    }
    println("Part 1: {}", acc1);
    // println("Part 2: {}", acc2);

    return 0;
}