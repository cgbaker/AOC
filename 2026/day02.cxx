#include <map>
#include <fstream>
#include <string>
#include <iostream>
#include <functional>
#include <ranges>
#include <iterator>
#include <limits>
#include <cctype>
#include <print>

std::map<std::tuple<char,char>,int> distances{};

//                       012345
std::string waypoints = "roygbv";
void buildDistances() {
    for (int i=0; i<6; i++) {
        distances[{waypoints[i],waypoints[i]}] = 6;
        for (int j=i+1; j<6; j++) {
            distances[{waypoints[i],waypoints[j]}] = j-i;
            distances[{waypoints[j],waypoints[i]}] = 6-(j-i);
        }
    }        
}

int numSteps(const std::string &program) {
    char currentWayPoint = 'r';
    int numSteps = 0;
    for (char next : program) {
        numSteps += distances[{currentWayPoint,next}];
        currentWayPoint = next;
    }
    return numSteps;
}

int main(int argc, char *argv[]) {
    buildDistances();
    std::println("{}", distances);

    std::ifstream fin(argv[1]);
    std::string ln;
    while (std::getline(fin,ln)) {
        std::cout << "Part 1:  " << numSteps(ln) << std::endl;
    }

    // std::cout << "Part 2:  " << std::get<0>(mins[0]) * std::get<0>(mins[1]) * std::get<0>(mins[2]) << std::endl;

    return 0;
}