#include <fstream>
#include <string>
#include <sstream>
#include <format>
#include <print>
#include <vector>
#include <map>
#include <set>
#include <queue>

using std::print;
using std::println;
using std::vector;
using std::map;
using std::set;
using std::string;
using std::queue;

struct Node {
    set<int> neighbors;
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
      problem[key].neighbors.insert(value);
      problem[value].neighbors.insert(key);
      while (in >> sep >> value && sep == ',') {
        problem[key].neighbors.insert(value);
        problem[value].neighbors.insert(key);
      }
    }
    return problem;
}

void checkProblem(Problem &problem) {
    int two = 0, three = 0, four = 0;
    for (const auto &[k,v] : problem) {
        switch (v.neighbors.size())
        {
        case 2:
            two++;
            break;
        case 3:
            three++;
            break;
        case 4:
            four++;
            break;
        default:
            throw new std::runtime_error("fuck");
        }
    }
    println("corners: {}   edges: {}   internal: {}",two,three,four);
}

int solveProblem(Problem &problem) {
    // width     
    const int width = sqrt(problem.size());
    const int middle = width*(width/2) + width/2;
    println("width is {}, middle is {}",width, middle);

    // find any corner piece
    int cur;
    for (const auto &[k,v] : problem) {
        if (v.neighbors.size() == 2) {
            cur = k;
            problem[cur].location = 0;
            break;
        }
    }
    // println("{}",cur);

    // now begin filling the map; arbitrary neighbor for east
    int east = *problem[cur].neighbors.begin();
    problem[east].location = 1;
    int south = *std::next(problem[cur].neighbors.begin());
    problem[south].location = width;
    cur = east;
    int nextSouth = south;

    // for every element in the queue, it already has a location and one of it's neighbors has a location
    while (true) {
        println("cur: {}", cur);
        if (cur == -1 || cur == 612) {
            println("oops");
        }
        // find (at most two) "unvisited" neighbors
        // one is east; it's already in the list
        east = -1;
        for (auto n : problem[cur].neighbors) {
            // did we already visit this one
            if (problem[n].location != -1 && problem[n].location < problem[cur].location) continue;
            // east neighbor is either an edge or I saw it from the previous row scan
            else if (problem[n].neighbors.size() < 4 || problem[n].location != -1) {
                east = n;
                problem[n].location = problem[cur].location + 1;
            }
            else if (problem[n].location == -1) {
                // south neighbor will always be internal, because we stop halfway through
                if (nextSouth == -1) {
                    nextSouth = n;
                    println("new south: {}",nextSouth);
                }
                problem[n].location = problem[cur].location + width;
                if (problem[n].location == middle) {
                    return n;
                }
            }
        }
        if (east == -1) {
            if (nextSouth == -1) {
                println("oops");
            }
            cur = nextSouth;
            println("new row: {}",cur);
            nextSouth = -1;
        } else {
            cur = east;
        }
    }
    return -1;
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    Problem problem = ReadProblem(fin);
    // for (const auto &[key, node] : problem)
    //     println("{}: ({}) {}", key, node.location, node.neighbors);
    checkProblem(problem);
    println("Part 1: {}", solveProblem(problem));

    return 0;
}