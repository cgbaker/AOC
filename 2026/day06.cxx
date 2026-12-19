#include <fstream>
#include <string>
#include <sstream>
#include <format>
#include <print>
#include <vector>
#include <map>
#include <set>
#include <queue>
#include <array>
#include <cmath>
#include <limits>

#include "utils.hxx"

using std::print;
using std::println;
using std::vector;
using std::map;
using std::set;
using std::string;
using std::queue;
using Point = utils::Point<int>;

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
      if (line.empty()) continue;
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
}

int solveProblem(Problem &problem) {
    // width     
    const int width = sqrt(problem.size());
    const int middle = width*(width/2) + width/2;

    // find any corner piece
    int cur;
    for (const auto &[k,v] : problem) {
        if (v.neighbors.size() == 2) {
            cur = k;
            problem[cur].location = 0;
            break;
        }
    }

    int answer = -1;

    // now begin filling the map; arbitrary neighbor for east
    int east = *problem[cur].neighbors.begin();
    problem[east].location = 1;
    int south = *std::next(problem[cur].neighbors.begin());
    problem[south].location = width;
    
    cur = east;
    int nextSouth = south;

    // for every element in the queue, it already has a location and one of it's neighbors has a location
    bool topEdge = true;
    while (problem[cur].location < problem.size()-width) {
        if (problem[cur].location == middle) {
            answer = cur;
        }
        // find (at most two) "unvisited" neighbors
        east = -1;
        south = -1;
        // things are weird at the edge of the map
        // on the first row, east neighbor has not been seen
        // at the end, we have no east neighbor
        // at the beginning, south neighbor is deficient

        const bool rowExtreme = 
            problem[cur].location % width == 0  ||
            problem[cur].location % width == width - 1 ||
            problem[cur].location / width == width - 2;
        for (auto n : problem[cur].neighbors) {
            // did we already visit this one
            if (problem[n].location != -1 && problem[n].location < problem[cur].location) {
                continue;
            }
            // east neighbor I have seen before
            else if (problem[n].location == problem[cur].location + 1) {
                east = n;
            }
            // at row start/end or penultimate row, unknown neighbor is south
            else if (rowExtreme && problem[n].location == -1) {
                south = n;    
            }
            // normal internal south
            else if (problem[n].neighbors.size() == 4 && problem[n].location == -1) {
                south = n;
            }
            else if (topEdge && problem[n].neighbors.size() < 4 && problem[n].location == -1) {
                east = n;
            }
            else {
                // bad neighbor; freak out
                return -1;
            }
        }

        if (south == -1) {
            // shouldn't happen
            return -1;
        }
        if (east != -1)
        {
            problem[east].location = problem[cur].location + 1;
        }
        problem[south].location = problem[cur].location + width;
        if (nextSouth == -1)
        {
            nextSouth = south;
        }

        if (east == -1) {
            if (nextSouth == -1) {
                // shouldn't happen
                return -1;
            }
            cur = nextSouth;
            topEdge = false;
            nextSouth = -1;
        } else {
            cur = east;
        }
    }
    return answer;
}

// Barycentric coordinates {u, v, w} of p with respect to triangle (a, b, c),
// so that p = u*a + v*b + w*c and u + v + w = 1. All three are in [0, 1]
// iff p is inside the triangle (or on its boundary). If the triangle is
// degenerate (collinear vertices), every component is NaN.
static std::array<double, 3> Barycentric(const Point &a, const Point &b,
                                         const Point &c, const Point &p) {
    // Convert to double immediately; all arithmetic below is in double.
    const double ax = a.x, ay = a.y;
    const double v0x = b.x - ax, v0y = b.y - ay;
    const double v1x = c.x - ax, v1y = c.y - ay;
    const double v2x = p.x - ax, v2y = p.y - ay;
    const double det = v0x * v1y - v1x * v0y;  // twice the signed triangle area
    if (det == 0.0) {
        constexpr double nan = std::numeric_limits<double>::quiet_NaN();
        return {nan, nan, nan};
    }
    const double v = (v2x * v1y - v1x * v2y) / det;
    const double w = (v0x * v2y - v2x * v0y) / det;
    return {1.0 - v - w, v, w};
}

static Point getCoords(const Problem &problem, int nodeId) {
    const int width = sqrt(problem.size());
    const int location = problem.at(nodeId).location;
    return Point{
        .x = location % width,
        .y = location / width
    };
}

// Inverse of Barycentric: the point u*a + v*b + w*c for bary = {u, v, w} and
// triangle (a, b, c). Computed in double; each component is rounded to the
// nearest int (halves away from zero) only when building the resulting Point.
static Point FromBarycentric(const std::array<double, 3> &bary, const Point &a,
                             const Point &b, const Point &c) {
    const auto [u, v, w] = bary;
    const double x = u * double(a.x) + v * double(b.x) + w * double(c.x);
    const double y = u * double(a.y) + v * double(b.y) + w * double(c.y);
    return {int(std::lround(x)), int(std::lround(y))};
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    int aNodeId, bNodeId, cNodeId;
    Point aCoords, bCoords, cCoords;
    auto readVertex = [&fin](int &id, Point &pt) {
        char at, comma;
        fin >> id >> at >> pt.x >> comma >> pt.y;
    };
    readVertex(aNodeId, aCoords);
    readVertex(bNodeId, bCoords);
    readVertex(cNodeId, cCoords);
    int testNode;
    fin >> testNode;

    Problem problem = ReadProblem(fin);
    checkProblem(problem);
    println("Part 1: {}", solveProblem(problem));

    Point a = getCoords(problem, aNodeId),
          b = getCoords(problem, bNodeId),
          c = getCoords(problem, cNodeId),
          p = getCoords(problem, testNode);
    auto bary = Barycentric(a, b, c, p);
    auto xformed = FromBarycentric(bary, aCoords, bCoords, cCoords);
    println("Part 2: {}", xformed);

    return 0;
}