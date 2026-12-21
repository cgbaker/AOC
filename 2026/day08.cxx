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

struct PasswordParams {
    string seed;
    int start, length;
};

template <>
struct std::formatter<PasswordParams> : std::formatter<std::string> {
    auto format(const PasswordParams &p, std::format_context &ctx) const {
        return std::format_to(ctx.out(), "PasswordParams(seed={}, start={}, length={})",
                              p.seed, p.start, p.length);
    }
};

PasswordParams readProblem(std::istream &in) {
    PasswordParams p;
    string label1, label2;
    in >> label1 >> p.seed;                  // "Seed:" abcde
    in >> label1 >> label2 >> p.start;       // "Password" "start:" 60
    in >> label1 >> label2 >> p.length;      // "Password" "length:" 8
    return p;
}

char getChar(PasswordParams params, int round, int idx) {
    return 'a';
}

string generatePassword(PasswordParams params) {
    // we need lastCharId chars
    // we start with startLen chars
    // step i adds i characters in its step
    // (i+1)*i/2 chars have been added, cummulatively, after step i
    // we have startLen + (i+1)*i/2 chars after step i
    // we need to know k such that
    //     neededChars <= startLen + (k+1)*k/2
    //     2*(neededChars - startLen) <= (k+1)*k = k^2 + k
    int startLen = params.seed.size();
    int neededChars = params.start + params.length - 1;

    //  1 goes to start +  1    round 1

    //  2 goes to start +  3    round 2
    //  3 goes to start +  2    

    //  4 goes to start +  6    round 3
    //  5 goes to start +  5    
    //  6 goes to start +  4

    //  7 goes to start + 10    round 4
    //  8 goes to start +  9
    //  9 goes to start +  8
    // 10 goes to start +  7

    // 11 goes to start + 15    round 5
    // 12 goes to start + 14
    // 13 goes to start + 13
    // 14 goes to start + 12
    // 15 goes to start + 11

    // 16 goes to start + 21    round 6
    // 17 goes to start + 20
    // 18 goes to start + 19
    // 19 goes to start + 18
    // 20 goes to start + 17
    // 21 goes to start + 16

    string password;
    int lastRound = 0;
    for (int i=params.start; i < params.start+params.length; ++i) {
        password.push_back(getChar(params, lastRound, i));
    }

    return password;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    auto params = readProblem(fin);
    println("seed/params: {}", params);

    println("Part 1: {}", generatePassword(params));
    // println("Part 2: {}", x[labels.at("X")]);

    return 0;
}