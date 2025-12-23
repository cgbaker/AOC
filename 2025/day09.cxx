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

using std::cout;
using std::endl;
using std::list;
using std::pair;
using std::string;
using std::vector;
using std::map;
using std::set;
using std::tuple;

struct Point {
    int x, y;
    int64_t area(const Point &b) const {
        int64_t w = int64_t(b.x) - int64_t(x);
        if (w < 0) {
            w *= -1;
        }
        w++;
        int64_t h = int64_t(b.y) - int64_t(y);
        if (h < 0) {
            h *= -1;
        }
        h++;
        return w*h;
    }
};

enum Side { UP, DOWN, LEFT, RIGHT };

struct Edge {
    Point beg, end;
    Side side;
};

auto part1(const vector<Point> &points)
{
    int64_t ans = 0;
    for (auto p1 = points.begin(); p1 != points.end(); p1++) {
        auto p2 = p1;
        ++p2;
        for (; p2 != points.end(); p2++) {
            int64_t candidate = p1->area(*p2);
            if (candidate > ans) {
                ans = candidate;
            }
        }
    }
    return ans;
}

void determine_side(Edge &curr, const Edge &prev) {
    bool is_vert = (curr.beg.x == curr.end.x);
    if (is_vert) {
        bool moving_up = curr.end.y < curr.beg.y;
        bool left_of_prev = prev.beg.x > curr.end.x;
        if ( (left_of_prev && !moving_up && prev.side == DOWN) ||
             (!left_of_prev && !moving_up && prev.side == UP) ||
             (!left_of_prev && moving_up && prev.side == DOWN) ||
             (left_of_prev && moving_up && prev.side == UP) )
        {
            curr.side = RIGHT;
        } else {
            curr.side = LEFT;
        }
    } else {
        bool moving_right = curr.end.x > curr.beg.x;
        bool above_prev = curr.beg.y < prev.beg.y;
        if ( (!moving_right && above_prev && prev.side == RIGHT) || 
             (moving_right && above_prev && prev.side == LEFT) ||
             (moving_right && !above_prev && prev.side == RIGHT) ||
             (moving_right && !above_prev && prev.side == LEFT) )
        {
            curr.side = UP;
        } else {
            curr.side = DOWN;
        }
    }
}

auto build_edges(const vector<Point> &points) {
    vector<Edge> edges;
    // find the edges
    for (int i=0; i<points.size(); i++) {
        auto beg = points[i % points.size()];
        auto end = points[(i+1) % points.size()];
        Edge edge = Edge{beg, end, DOWN};
        if (i != 0) {
            determine_side(edge, edges[i-1]);
        } else {
            // just pick an orientation, we'll swap it if we're wrong
            if (beg.x == end.x) {
                edge.side = RIGHT;
            } else {
                edge.side = DOWN;
            }
        }
        edges.push_back(edge);
    }
    return edges;
}


auto part2(const vector<Point> &points) {
    int64_t ans = 0;
    auto edges = build_edges(points);
    return ans;
}

int main(int argc, char *argv[])
{
    std::ifstream fin(argv[1]);
    string ln;
    vector<Point> points;
    while (std::getline(fin,ln)) {
        int x, y;
        char comma;
        std::stringstream ss(ln);
        ss >> x >> comma >> y;
        points.push_back({x,y});
    }
    std::println("Read {} points",points.size());
    std::println("Part 1: {}",part1(points));
    std::println("Part 2: {}",part2(points));
    return 0;
}