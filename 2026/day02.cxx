#include <map>
#include <fstream>
#include <string>
#include <cctype>
#include <print>


//                       012345
const std::string waypoints = "roygbv";

auto buildDistances() {
  std::map<std::tuple<char, char>, int> distances{};
  for (int i = 0; i < 6; i++) {
    distances[{waypoints[i], waypoints[i]}] = 6;
    for (int j = i + 1; j < 6; j++) {
      distances[{waypoints[i], waypoints[j]}] = j - i;
      distances[{waypoints[j], waypoints[i]}] = 6 - (j - i);
    }
  }
  return distances;
}

int numSteps(const std::string &program, auto &distances) {
    char currentWayPoint = 'r';
    int numSteps = 0;
    for (char next : program) {
        numSteps += distances[{currentWayPoint,next}];
        currentWayPoint = next;
    }
    return numSteps;
}

char findMaxStep(auto& distances, char currentWayPoint, const std::map<char,int> &programMap) {
    char bestWP = '\0';
    char bestWPStep = -1;
    for (const auto& [wp,count] : programMap) {
        if (count > 0) {
            if (distances[{currentWayPoint,wp}] > bestWPStep) {
                bestWP = wp;
                bestWPStep = distances[{currentWayPoint,bestWP}];
            }
        }    
    }
    return bestWP;
}

int maxSteps(const std::string &programStr, auto &distances) {
    std::map<char,int> programMap;
    for (char wp : programStr) {
        programMap[wp]++;
    }    
    // std::println("{}",programMap);

    char currentWayPoint = 'r';
    int numSteps = 0;
    int numMovements = programStr.length();
    while (numMovements > 0) {
        int newWP = findMaxStep(distances, currentWayPoint, programMap);
        numSteps += distances[{currentWayPoint,newWP}];
        currentWayPoint = newWP;
        programMap[newWP]--;
        numMovements--;
    }
    return numSteps;
}

int main(int argc, char *argv[]) {
    auto distances = buildDistances();
    // std::println("{}", distances);

    std::ifstream fin(argv[1]);
    std::string program;
    while (std::getline(fin,program)) {
        std::println("Part 1: {}", numSteps(program, distances));
        std::println("Part 2: {}", maxSteps(program, distances));
    }

    // std::cout << "Part 2:  " << std::get<0>(mins[0]) * std::get<0>(mins[1]) * std::get<0>(mins[2]) << std::endl;

    return 0;
}