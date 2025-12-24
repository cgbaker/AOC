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
using std::println;
using std::print;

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
    bool operator==(const Point &b) {
        return x == b.x && y == b.y;
    }
};

template <>
struct std::formatter<Point> {
    // Parse format specifiers (none supported, so ignore)
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }

    // Format the Point
    auto format(const Point& p, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "({}, {})", p.x, p.y);
    }
};

enum Side { UP, DOWN, LEFT, RIGHT };

template <>
struct std::formatter<Side> {
    // Parse format specifiers (none supported, so ignore)
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }

    // Format the Side
    auto format(const Side& s, std::format_context& ctx) const {
        switch (s)
        {
        case UP:
            return std::format_to(ctx.out(), "UP");
            break;
        case DOWN:
            return std::format_to(ctx.out(), "DOWN");
            break;
        case LEFT:
            return std::format_to(ctx.out(), "LEFT");
            break;
        case RIGHT:
            return std::format_to(ctx.out(), "RIGHT");
            break;
        }
    }
};

struct Edge {
    Point beg, end;
    Side side;
    bool is_vert() {
        return beg.x == end.x;
    }
    bool violates(const Edge &b) {
        if (is_vert()) {
            int ymin = std::min(beg.y, end.y);
            int ymax = std::max(beg.y, end.y);
            int xmin = std::min(b.beg.x, b.end.x);
            int xmax = std::max(b.beg.x, b.end.x);
            if (ymin <= b.beg.y && b.beg.y <= ymax) {
                if (side == LEFT) {
                    return xmin <= beg.x && beg.x < xmax;
                } else {
                    return xmin < beg.x && beg.x <= xmax; 
                }
            }
        } else {
            int xmin = std::min(beg.x, end.x);
            int xmax = std::max(beg.x, end.x);
            int ymin = std::min(b.beg.y, b.end.y);
            int ymax = std::max(b.beg.y, b.end.y);
            if (xmin <= b.beg.x && b.beg.x <= xmax) {
                if (side == UP) {
                    return ymin < beg.y && beg.y <= ymax;
                } else {
                    return ymin <= beg.y && beg.y < ymax;
                }
            }
        }
        return false;
    }
};

template <>
struct std::formatter<Edge> {
    // Parse format specifiers (none supported, so ignore)
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }

    // Format the Point
    auto format(const Edge& e, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "{}-{}", e.beg, e.end);
    }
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
    if (curr.is_vert()) {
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
        /* 
            edge (11, 1)-(11, 7) LEFT
            edge (11, 7)-(9, 7) DOWN // should be UP
        */
        bool moving_right = curr.end.x > curr.beg.x;
        bool above_prev = curr.beg.y < prev.beg.y;
        if ( (!moving_right && above_prev && prev.side == RIGHT) || 
             (moving_right && above_prev && prev.side == LEFT) ||
             (moving_right && !above_prev && prev.side == RIGHT) ||
             (!moving_right && !above_prev && prev.side == LEFT) )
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
        println("edge {} {}",edge,edge.side);
        edges.push_back(edge);
    }
    return edges;
}

bool escapes_loop(const vector<Edge> &loop_edges, std::initializer_list<Edge> rectangle) {
    for (auto loop_edge : loop_edges) {
        for (auto rect_edge : rectangle) {
            // optimization: could have partitioned these to avoid these checks
            if (loop_edge.is_vert() == rect_edge.is_vert()) {
                continue;
            } else if (loop_edge.violates(rect_edge)) {
                println("exits loop via {} against {}{}",rect_edge,loop_edge,loop_edge.side);
                return true;
            }
        }
    }
    return false;
}

auto part2(const vector<Point> &points) {
    int64_t ans = 0;
    auto edges = build_edges(points);
    for (auto p1 = points.begin(); p1 != points.end(); p1++) {
        auto p3 = p1;
        ++p3;
        for (; p3 != points.end(); p3++) {
            int64_t candidate_area = p1->area(*p3);
            print("Candidate {} x {} has area {}... ", *p1, *p3, candidate_area);
            if (candidate_area <= ans) {
                // don't bother
                println("too small");
                continue;
            }
            // p1 and p3 are on the edge of the loop (and therefore are valid)
            // the rectangle defined by p1,p3 has four edges
            // we must follow those edges without crossing a barrier of the loop
            Point p2({p1->x,p3->y}),
                  p4({p3->x,p1->y});
            print("(copoints {} and {}... ",p2,p4);
            // Create the edges; side doesn't matter
            Edge e1({*p1,p2,DOWN}),
                 e2({p2,*p3,DOWN}),
                 e3({*p3,p4,DOWN}),
                 e4({p4,*p1,DOWN});
            auto rec_sides = {e1,e2,e3,e4};
            if ( std::find_first_of(edges.begin(), edges.end(), rec_sides.begin(), rec_sides.end(), [](auto e1, auto e2){
                return e1.beg == e2.beg && e1.end == e2.end;
            }) != edges.end() ) {
                println("current max (matched edge)");
                ans = candidate_area;
            }
            if ( !escapes_loop(edges, {e1,e2,e3,e4}) ) {
                println("current max (didn't escape)");
                ans = candidate_area;
            }
        }
    }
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
    println("Read {} points",points.size());
    println("Part 1: {}",part1(points));
    println("Part 2: {}",part2(points));
    return 0;
}