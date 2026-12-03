#include <map>
#include <fstream>
#include <string>
#include <iostream>
#include <functional>
#include <ranges>
#include <iterator>
#include <limits>

int findLowest(const std::array<std::tuple<int,int>, 3> &maxes) {
    int v0 = std::get<1>(maxes[0]),
        v1 = std::get<1>(maxes[1]),
        v2 = std::get<1>(maxes[2]);
    if (v0 <= v1 && v0 <= v2) {
        return 0;
    } else if (v1 <= v0 && v1 <= v2) {
        return 1;
    } else {
        return 2;
    }
}

int findHighest(const std::array<std::tuple<int,int>, 3> &mins) {
    int v0 = std::get<1>(mins[0]),
        v1 = std::get<1>(mins[1]),
        v2 = std::get<1>(mins[2]);
    if (v0 >= v1 && v0 >= v2) {
        return 0;
    } else if (v1 >= v0 && v1 >= v2) {
        return 1;
    } else {
        return 2;
    }
}

int main(int argc, char *argv[]) {
    constexpr int BIGGEST  = std::numeric_limits<int>::max(); 
    std::ifstream fin(argv[1]);
    std::string ln;
    std::map<int,int> counts{};
    while (std::getline(fin,ln)) {
        int id = std::atoi(ln.c_str());
        counts[id]++;
    }
    
    std::array<std::tuple<int,int>, 3> maxes{{ 
            {0,-3}, {0,-2}, {0,-1} 
    }};
    std::array<std::tuple<int,int>, 3> mins{{ 
            {0,BIGGEST}, {0,BIGGEST}, {0,BIGGEST} 
    }};
    int lowestIdx = 0;
    int highestIdx = 0;
    
    for (const auto& [id, count] : counts) {
        if (count > std::get<1>(maxes[lowestIdx])) {
            maxes[lowestIdx] = {id,count};
            lowestIdx = findLowest(maxes);
        }
        if (count < std::get<1>(mins[highestIdx])) {
            mins[highestIdx] = {id,count};
            highestIdx = findHighest(mins);
        }
    }

    std::cout << "Part 1:  " << std::get<0>(maxes[0]) * std::get<0>(maxes[1]) * std::get<0>(maxes[2]) << std::endl;
    std::cout << "Part 2:  " << std::get<0>(mins[0]) * std::get<0>(mins[1]) * std::get<0>(mins[2]) << std::endl;

    return 0;
}