#include <cstdint>
#include <fstream>
#include <istream>
#include <iterator>
#include <string>
#include <map>
#include <format>
#include <print>
#include <vector>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <array>
#include <functional>
#include <utility>
#include <string_view>
#include <ranges>
#include <optional>

using std::println;
using std::vector;
using std::map;

const char EMPTY = '.';
const char OBSTACLE = '#';
const char VERT = '|';
const char HORZ = '-';
const char DR = 'F';
const char DL = '7';
const char UR = 'L';
const char UL = 'J';

const map<char, int> baseTimes = {
    {'|', 2}, {'-', 3}, {'F', 5}, {'7', 7}, {'L', 11}, {'J', 13}
};

const map<int,char> deductions = {
//     udrl
    {0b0011, HORZ},
    {0b0101, DL},
    {0b1001, UL},
    {0b0110, DR},
    {0b1010, UR},
    {0b1100, VERT}
};

struct Board {
    int width, height;
    vector<char> data;
    int goal = 0;        // number of cells that are not OBSTACLE
    int numVisited = 0;  // cells on the current DFS path

    // Undo log for speculative writes (guesses and forced moves), so we can backtrack.
    struct Change { int idx; char old; };
    vector<Change> trail;

    char getValue(int y, int x) const {
        if (y < 0 || y >= height) return OBSTACLE;
        if (x < 0 || x >= width) return OBSTACLE;
        return data[y*this->width + x];
    }

    void putValue(int y, int x, char val) {
        data[y*this->width + x] = val;
    }

    char deduce(char up, char down, char left, char right) {
        int upBit = (up == EMPTY || up == DL || up == DR || up == VERT) ? 0b1000 : 0;
        int downBit = (down == EMPTY || down == UL || down == UR || down == VERT) ? 0b0100 : 0;
        int rightBit = (right == EMPTY || right == UL || right == DL || right == HORZ) ? 0b0010 : 0;
        int leftBit = (left == EMPTY || left == UR || left == DR || left == HORZ) ? 0b0001 : 0;
        int idx = upBit + downBit + rightBit + leftBit;
        if (deductions.contains(idx)) return deductions.at(idx);

        upBit = (up == DL || up == DR || up == VERT) ? 0b1000 : 0;
        downBit = (down == UL || down == UR || down == VERT) ? 0b0100 : 0;
        rightBit = (right == UL || right == DL || right == HORZ) ? 0b0010 : 0;
        leftBit = (left == UR || left == DR || left == HORZ) ? 0b0001 : 0;
        idx = upBit + downBit + rightBit + leftBit;
        if (deductions.contains(idx)) return deductions.at(idx);

        return EMPTY;
    }

    void part1() {
        bool updated = true;
        while (updated) {
            updated = false;
            for (int r=0; r < height; ++r) {
                for (int c=0; c < width; ++c) {
                    if (getValue(r,c) != EMPTY) continue;
                    char up = getValue(r-1,c),
                        down = getValue(r+1,c),
                        right = getValue(r,c+1),
                        left = getValue(r,c-1);
                    char val = deduce(up,down,left,right);
                    if (val != EMPTY) {
                        putValue(r,c,val);
                        updated = true;
                    } 
                }
            }
        }

    }

    // Directions of travel, indexed 0..3.
    enum Dir { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3 };
    static constexpr int DY[4] = {-1, 1, 0, 0};
    static constexpr int DX[4] = {0, 0, -1, 1};
    static constexpr int opposite(int d) { return d ^ 1; }

    // does `pipe` have an opening on side `d` (UP/DOWN/LEFT/RIGHT)?
    static bool opensToward(char pipe, int d) {
        switch (pipe) {
        case VERT: return d == UP || d == DOWN;
        case HORZ: return d == LEFT || d == RIGHT;
        case DR:   return d == DOWN || d == RIGHT;
        case DL:   return d == DOWN || d == LEFT;
        case UR:   return d == UP || d == RIGHT;
        case UL:   return d == UP || d == LEFT;
        }
        return false;
    }

    // Can the path step between adjacent cells a=(ay,ax) and b=(ay+DY[d], ax+DX[d])?
    // EMPTY cells can still be shaped to fit; pipes must have matching openings.
    bool compatible(int ay, int ax, int d) const {
        char a = getValue(ay, ax), b = getValue(ay + DY[d], ax + DX[d]);
        if (a == OBSTACLE || b == OBSTACLE) return false;
        if (a != EMPTY && !opensToward(a, d)) return false;
        if (b != EMPTY && !opensToward(b, opposite(d))) return false;
        return true;
    }

    // Pruning. The path currently sits on a placed cell and is about to step to (ny,nx).
    // Returns false if the remaining cells can no longer form a single tour:
    //  - every unvisited non-obstacle cell, and the start, must be reachable from (ny,nx)
    //    through compatible edges over unvisited cells;
    //  - every unvisited cell needs >= 2 usable neighbours (the head counts for (ny,nx)).
    bool feasible(int ny, int nx, int startY, int startX, const vector<bool> &visited) const {
        if (ny < 0 || ny >= height || nx < 0 || nx >= width) return false;
        auto idx = [&](int yy, int xx) { return yy*width + xx; };
        const bool nextIsStart = (ny == startY && nx == startX);
        if (nextIsStart) return true;  // the final check happens in dfs

        vector<bool> seen(data.size(), false);
        vector<std::pair<int,int>> stack;
        stack.push_back({ny, nx});
        seen[idx(ny, nx)] = true;
        int reached = 0;
        bool startReached = false;
        while (!stack.empty()) {
            auto [cy, cx] = stack.back();
            stack.pop_back();
            reached++;
            int deg = (cy == ny && cx == nx) ? 1 : 0;  // the head we came from
            for (int d = 0; d < 4; ++d) {
                int yy = cy + DY[d], xx = cx + DX[d];
                if (!compatible(cy, cx, d)) continue;
                bool isStart = (yy == startY && xx == startX);
                if (!isStart && visited[idx(yy, xx)]) continue;
                deg++;
                if (isStart) { startReached = true; continue; }
                if (!seen[idx(yy, xx)]) {
                    seen[idx(yy, xx)] = true;
                    stack.push_back({yy, xx});
                }
            }
            if (deg < 2) return false;
        }
        // reached counts unvisited cells; plus the visited ones and nothing else
        return startReached && reached + numVisited == goal;
    }

    // we are standing on a pipe piece `pipe` ({FJ7L|-}) and arrived
    // while travelling in direction `dirIn`. Return the direction we leave in,
    // or nullopt if the pipe cannot be entered that way.
    std::optional<Dir> follow(char pipe, int dirIn) const {
        switch (pipe) {
        case UR:
            if (dirIn == DOWN) return RIGHT;
            else if (dirIn == LEFT) return UP;
            break;
        case DR:
            if (dirIn == UP) return RIGHT;
            else if (dirIn == LEFT) return DOWN;
            break;
        case UL:
            if (dirIn == DOWN) return LEFT;
            else if (dirIn == RIGHT) return UP;
            break;
        case DL:
            if (dirIn == UP) return LEFT;
            else if (dirIn == RIGHT) return DOWN;
            break;
        case HORZ:
            if (dirIn == RIGHT) return RIGHT;
            else if (dirIn == LEFT) return LEFT;
            break;
        case VERT:
            if (dirIn == UP) return UP;
            else if (dirIn == DOWN) return DOWN;
            break;
        }
        return std::nullopt;
    }

    // Write a cell, remembering the old value so undoTo() can restore it.
    void setCell(int y, int x, char v) {
        int idx = y*width + x;
        trail.push_back({idx, data[idx]});
        data[idx] = v;
    }

    // Roll back every write made since the trail had `mark` entries.
    void undoTo(size_t mark) {
        while (trail.size() > mark) {
            auto [idx, old] = trail.back();
            trail.pop_back();
            data[idx] = old;
        }
    }

    // Does `piece` placed at (y,x) agree with all four neighbours?
    // EMPTY neighbours can still be shaped to fit; obstacles/off-grid must not be faced;
    // pipe neighbours need openings that match on both sides of the shared edge.
    bool fits(char piece, int y, int x) const {
        for (int d = 0; d < 4; ++d) {
            char n = getValue(y + DY[d], x + DX[d]);
            if (n == EMPTY) continue;
            bool neighbourOpen = (n != OBSTACLE) && opensToward(n, opposite(d));
            if (opensToward(piece, d) != neighbourOpen) return false;
        }
        return true;
    }

    // Forced-move propagation. Starting from the cells in `queue`, any EMPTY cell that has
    // exactly one fitting piece gets that piece; a cell with none is a contradiction.
    // Every write goes through setCell, so the caller can undoTo() a mark on failure.
    // The start cell is left alone: its piece is decided when the loop closes.
    bool propagate(vector<int> queue) {
        static constexpr char PIECES[6] = {VERT, HORZ, DR, DL, UR, UL};
        while (!queue.empty()) {
            int idx = queue.back();
            queue.pop_back();
            int y = idx / width, x = idx % width;
            if (idx == 0 || data[idx] != EMPTY) continue;
            char only = EMPTY;
            int count = 0;
            for (char c : PIECES) {
                if (fits(c, y, x)) { only = c; count++; }
            }
            if (count == 0) return false;
            if (count > 1) continue;
            setCell(y, x, only);
            for (int n : neighboursOf(y, x)) queue.push_back(n);
        }
        return true;
    }

    // Cells whose options may have changed because (y,x) was written.
    vector<int> neighboursOf(int y, int x) const {
        vector<int> out;
        for (int d = 0; d < 4; ++d) {
            int ny = y + DY[d], nx = x + DX[d];
            if (ny >= 0 && ny < height && nx >= 0 && nx < width) out.push_back(ny*width + nx);
        }
        return out;
    }

    // we are standing on an EMPTY cell and arrived travelling in
    // direction `dirIn`, at coordinates (y,x). Return the pipe pieces we could place here (each must
    // be enterable going `dirIn`), in the order they should be tried.
    vector<char> guess(int y, int x, int dirIn) const {
        static const map<char,vector<char>> candidates = {
            {RIGHT, {UL,HORZ,DL}},
            {LEFT,  {UR,HORZ,DR}},
            {UP,    {DR,VERT,DL}},
            {DOWN,  {UR,VERT,UL}}
        };
        vector<char> options;
        for (char c : candidates.at(dirIn))
            if (fits(c, y, x)) options.push_back(c);
        return options;
    }

    // Depth-first search. We are at (y,x), having arrived while travelling `dirIn`.
    // Returns true if a complete tour was found (grid is left filled in);
    // on false, the grid is exactly as it was on entry.
    bool dfs(int y, int x, int dirIn, int startY, int startX, vector<bool> &visited) {
        if (y == startY && x == startX) {
            // Closed the loop. The start cell connects RIGHT (our first move) and
            // the side we just came from.
            char startVal = getValue(y, x);
            if (numVisited != goal) return false;
            if (startVal == EMPTY) {
                // came in travelling dirIn => entered from side opposite(dirIn); leaves RIGHT
                int bits = 0b0010;  // udrl: right
                if (opposite(dirIn) == UP)   bits |= 0b1000;
                if (opposite(dirIn) == DOWN) bits |= 0b0100;
                if (opposite(dirIn) == LEFT) bits |= 0b0001;
                auto it = deductions.find(bits);
                if (it == deductions.end()) return false;
                putValue(y, x, it->second);
                return true;
            }
            auto out = follow(startVal, dirIn);
            return out && *out == RIGHT;
        }

        if (y < 0 || y >= height || x < 0 || x >= width) return false;
        char val = getValue(y, x);
        if (val == OBSTACLE || visited[y*width + x]) return false;

        visited[y*width + x] = true;
        numVisited++;
        bool found = false;

        auto advance = [&](int dirOut) {
            if (!feasible(y + DY[dirOut], x + DX[dirOut], startY, startX, visited)) return false;
            return dfs(y + DY[dirOut], x + DX[dirOut], dirOut, startY, startX, visited);
        };

        if (val == EMPTY) {
            for (char piece : guess(y, x, dirIn)) {
                auto out = follow(piece, dirIn);
                if (!out) continue;
                size_t mark = trail.size();
                setCell(y, x, piece);    // tentative
                if (propagate(neighboursOf(y, x)) && advance(*out)) { found = true; break; }
                undoTo(mark);            // undoes the guess and everything it forced
            }
        } else {
            auto out = follow(val, dirIn);
            if (out) found = advance(*out);
        }

        if (!found) {
            visited[y*width + x] = false;
            numVisited--;
        }
        return found;
    }

    bool part2() {
        // Start at the top-left corner and make the first move to the right.
        vector<bool> visited(data.size(), false);
        visited[0] = true;
        numVisited = 1;
        if (width < 2) return false;
        // Initial forced moves over the whole grid; these are never undone.
        vector<int> all(data.size());
        for (size_t i = 0; i < all.size(); ++i) all[i] = static_cast<int>(i);
        if (!propagate(all)) return false;
        trail.clear();
        return dfs(0, 1, RIGHT, 0, 0, visited);
    }

    int64_t timeToPrint() {
        int64_t acc = 0;
        for (int r = 0; r < height; ++r) {
            for (int c = 0; c < width; ++c) {
                char val = getValue(r,c);
                if (val == EMPTY || val == OBSTACLE) continue;
                acc += baseTimes.at(val) * (1 + r + 1000 * c);
            }
        }
        return acc;
    }
};

template <>
struct std::formatter<Board> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

    auto format(const Board &b, std::format_context &ctx) const {
        auto out = ctx.out();
        for (int r = 0; r < b.height; ++r) {
            for (int c = 0; c < b.width; ++c) {
                *out++ = b.getValue(r, c);
            }
            if (r + 1 < b.height) *out++ = '\n';
        }
        return out;
    }
};

Board ReadBoard(std::istream &in) {
    Board board{0, 0, {}};
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (board.height == 0) {
            board.width = static_cast<int>(line.size());
        }
        board.data.insert(board.data.end(), line.begin(), line.end());
        ++board.height;
    }
    board.goal = static_cast<int>(std::ranges::count_if(board.data, [](char c) { return c != OBSTACLE; }));
    return board;
}

int main(int argc, char *argv[]) {
    (void)argc;
    std::ifstream fin(argv[1]);
    Board board = ReadBoard(fin);
    board.part1();

    println("Part 1: {}", board.timeToPrint());
    
    bool solved = board.part2();
    println("part2 {}", solved ? "solved" : "no solution");
    println("Part 2: {}", board.timeToPrint());

    return 0;
}