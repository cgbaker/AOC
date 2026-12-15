#include <fstream>
#include <string>
#include <sstream>
#include <format>
#include <print>
#include <vector>
#include <map>
#include <queue>

using std::println;
using std::vector;
using std::map;
using std::string;
using std::queue;

struct Node {
    vector<int> neighbors;
    int location = -1;
};

using Problem = map<int,Node>;

// Parses "A-B,C,D,..." : A is the key, B and every C, D, ... go in its set.
Problem ReadProblem(std::istream &in) {
    Problem problem;
    string line;
    while (std::getline(in, line)) {
      std::istringstream in(line);
      int key, value;
      char sep;
      if (!(in >> key >> sep >> value) || sep != '-')
        return problem;
      problem[key].neighbors.push_back(value);
      problem[value].neighbors.push_back(key);
      while (in >> sep >> value && sep == ',') {
        problem[key].neighbors.push_back(value);
        problem[value].neighbors.push_back(key);
      }
    }
    return problem;
}

int solveProblem(Problem &problem) {
    // width     
    const int width = sqrt(problem.size());
    const int middle = width*(width/2) + width/2;
    println("width is {}, middle is {}",width, middle);
    queue<int> next{};

    // find any corner piece
    int cur;
    for (const auto &[k,v] : problem) {
        if (v.neighbors.size() == 2) {
            cur = k;
            problem[cur].location = 0;
            break;
        }
    }

    // now begin filling the map
    int east = problem[cur].neighbors[0];
    problem[east].location = 1;
    next.push(east);
    int south = problem[cur].neighbors[1];
    problem[south].location = width;
    next.push(south);

    // for every element in the queue, it already has a location and one of it's neighbors has a location
    while (!next.empty()) {
        cur = std::move(next.front());
        next.pop();
    }
    
    return 0;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    Problem problem = ReadProblem(fin);
    for (const auto &[key, node] : problem)
        println("{}: ({}) {}", key, node.location, node.neighbors);
    println("Part 1: {}", solveProblem(problem));

    return 0;
}