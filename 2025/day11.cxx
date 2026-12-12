#include <sstream>
#include <string>
#include <iostream>
#include <algorithm>
#include <list>
#include <numeric>
#include <ranges>
#include <functional>
#include <vector>
#include <format>
#include <iostream>
#include <print>
#include <set>
#include <string>
#include <string_view>
#include <fstream>
#include <map>
#include <set>
#include <queue>
#include <charconv>

using std::cout;
using std::endl;
using std::list;
using std::pair;
using std::string;
using std::vector;
using std::map;
using std::set;
using std::tuple;
using std::println;
using std::print;


auto part1(const map<string, list<string>> &graph)
{
    int64_t ans = 0;
    return ans;
}

auto part2(const map<string, list<string>> &graph) {
    int64_t ans = 0;
    return ans;
}

list<string> split(const string& s) {
    list<string> result;
    for (auto part : s | std::views::split(' ')) {
        result.emplace_back(part.begin(), part.end());
    }
    return result;
}

int main(int argc, char *argv[])
{
    std::ifstream fin(argv[1]);
    string ln;
    map<string, list<string>> graph;
    while (std::getline(fin,ln)) {
        std::stringstream ss(ln);
        auto node = ln.substr(0,3);
        auto edges = split(ln.substr(5, ln.length()-5));
        graph[node] = edges;
    }
    return 0;
}