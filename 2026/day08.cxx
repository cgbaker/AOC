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

int findRound(int offset) {
    int k=0;
    int acc = 0;
    while (offset > acc) {
        ++k;
        acc += k;
    }
    return k;
}

char getChar(PasswordParams params, int idx) {
    /*
       we want the character at idx
       we started with startLen chars
       step i added i characters in its step
       (i+1)*i/2 chars have been added, cummulatively, after step i
       we have startLen + (i+1)*i/2 chars after step i
       we need to figure out which round created the character at idx
       want to know the k such that
          k*(k-1)/2 + startLen < idx <= (k+1)*k/2 + startLen
       this means that it was created at step k

       k*(k-1)/2 < offset <= (k+1)*k/2

       startLen + 1                     = startLen + 1
       startLen + 1 + 2                 = startLen + 3
       startLen + 1 + 2 + 3             = startLen + 6
       startLen + 1 + 2 + 3 + 4         = startLen + 10
       startLen + 1 + 2 + 3 + 4 + 5     = startLen + 15
       startLen + 1 + 2 + 3 + 4 + 5 + 6 = startLen + 21

    */
    int startLen = params.seed.size();
    if (idx <= startLen) {
        return params.seed[idx-1];
    }    
    
    /*
    round k maps indices k        ... 2*k-1
                    to   base+k-1 ... base
                         ==================
                        base       base+1     ...     base+k-1
                        2*k-1      2*k-2              k
    */

    int offset = idx - startLen;
    int round = findRound(offset);
    int base = startLen + (round*round - round)/2 + 1;
    int posInRound = idx - base + 1;
    int progenitor = 2*round-posInRound;
    return getChar(params, progenitor);
}

string generatePassword(PasswordParams params) {
    string password;
    for (int i=params.start; i < params.start+params.length; ++i) {
        password.push_back(getChar(params, i));
    }

    return password;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    auto params = readProblem(fin);
    println("seed/params: {}", params);

    println("Part 1: {}", generatePassword(params));
    println("Part 2: {}", generatePassword(params));

    return 0;
}