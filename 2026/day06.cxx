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
        println("cur: {} @ {}", cur, problem[cur].location);
        // REMOVE: quit late
        if (problem[cur].location == middle) {
            return cur;
        }
        if (cur == -1) {
            println("oops");
            return -1;
        }
        // find (at most two) "unvisited" neighbors
        east = -1;
        south = -1;
        // things are weird at the beginning and end of rows
        // at the end, we have no east neighbor
        // at the beginning, south neighbor is deficient
        // on the first row, east neighbor has not been seen
        const bool onEdge = problem[cur].neighbors.size() < 4;
        for (auto n : problem[cur].neighbors) {
            // did we already visit this one
            if (problem[n].location != -1 && problem[n].location < problem[cur].location) {
                if (problem[n].location == problem[cur].location - 1) {
                    println("\twest: {}", n);
                } else if (problem[n].location == problem[cur].location - width) {
                    println("\tnorth: {}", n);
                } else {
                    println("bad neighbor: {}", n);
                    return -1;
                }
                continue;
            }
            // east neighbor I have seen before
            else if (problem[n].location == problem[cur].location + 1) {
                east = n;
                problem[east].location = problem[cur].location + 1;
                println("\teast: {}", east);
            }
            // end of row: unknown neighbor is south
            else if (problem[cur].location % width == 0 && problem[n].location == -1) {
                // south neighbor will always be internal, because we stop halfway through
                problem[n].location = problem[cur].location + width;
                println("\tsouth: {}", n);
                if (nextSouth == -1) {
                    nextSouth = n;
                    println("new nextSouth: {}",nextSouth);
                }
                // quit early
                // if (problem[n].location == middle) {
                //     return n;
                // }
            }
            // east neighbor is either top edge
            // this is still wrong
            else if (problem[n].neighbors.size() == 3 && problem[n].location != -1) {
                east = n;
                problem[east].location = problem[cur].location + 1;
                println("\teast: {}", east);
            }
            // internal south neighbor
            else if (problem[n].location == -1) {
                // south neighbor will always be internal, because we stop halfway through
                problem[n].location = problem[cur].location + width;
                println("\tsouth: {}", n);
                if (nextSouth == -1) {
                    nextSouth = n;
                    println("new nextSouth: {}",nextSouth);
                }
                // quit early
                // if (problem[n].location == middle) {
                //     return n;
                // }
            } else {
                println("bad neighbor: {} @ {}", n, problem[n].location);
                return -1;
            }
        }
        if (east == -1) {
            if (nextSouth == -1) {
                println("don't know where to go");
                return -1;
            }
            cur = nextSouth;
            println("starting new row: {} @ {}",cur,problem[cur].location);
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