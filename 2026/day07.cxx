#include <mdspan/mdspan.hpp> // must precede <experimental/linalg>
#include <experimental/linalg>
#include <algorithm>
#include <array>
#include <format>
#include <fstream>
#include <functional>
#include <map>
#include <print>
#include <queue>
#include <ranges>
#include <set>
#include <span>
#include <sstream>
#include <stack>
#include <string>
#include <variant>
#include <vector>

#include "utils.hxx"

using std::array;
using std::map;
using std::print;
using std::println;
using std::queue;
using std::set;
using std::stack;
using std::string;
using std::vector;
using Point = utils::Point<float>;
using std::span;
using std::variant;
using Kokkos::mdspan;
namespace la = Kokkos::Experimental::linalg;

using Matrix = mdspan<double, Kokkos::dextents<size_t, 2>, Kokkos::layout_left>;
using RHS = mdspan<Point, Kokkos::dextents<size_t, 1>, Kokkos::layout_left>;

// I cheated: I had Claude implemented LU with full pivoting. I really tried to take advantage of the sparsity of the system to avoid explicitly 
// factoring the linear system, but couldn't come up with a heuristic. oh well.

map<string, int> labels;
void registerLabel(const string &name) {
    labels.try_emplace(name, static_cast<int>(labels.size()));
}

struct Equation {
    // Equation is sum(coeffs[i]*vars[i]) = constant
    vector<float> coeffs;
    vector<string> vars;
    Point constant{0.0f, 0.0f};
};

template <> struct std::formatter<Equation> : std::formatter<std::string> {
    auto format(const Equation &e, auto &ctx) const {
        std::string s;
        for (size_t i = 0; i < e.coeffs.size(); ++i)
            s += std::format("{}*{} + ", e.coeffs[i], e.vars[i]);
        s += std::format(" = {}", e.constant);
        return std::formatter<std::string>::format(s, ctx);
    }
};

using Equations = vector<Equation>;

// Non-mutating partition: returns {matching, rest}, preserving relative order.
template <typename Pred> std::pair<Equations, Equations> partitionBy(const Equations &eqs, Pred &&pred) {
    Equations yes, no;
    std::ranges::copy_if(eqs, std::back_inserter(yes), pred);
    std::ranges::copy_if(eqs, std::back_inserter(no), [&](const Equation &e) { return !pred(e); });
    return {std::move(yes), std::move(no)};
}

inline bool mentions(const Equation &e, const string &var) { return std::ranges::find(e.vars, var) != e.vars.end(); }

void readProblem(std::istream &in, Equations &eqs) {
    string line;
    while (std::getline(in, line)) {
        if (line.empty())
            continue;
        std::istringstream ls(line);
        string lbl, is, word;
        string a, b;
        Point delta;
        if (!(ls >> lbl >> is >> word) || is != "is")
            continue;

        if (word == "at") {
            Point p;
            char comma;
            if (ls >> p.x >> comma >> p.y && comma == ',') {
                eqs.push_back(Equation{
                    .coeffs = {1.0f},
                    .vars = {lbl},
                    .constant = p,
                });
            }
        } else if (word == "between") {
            string andWord;
            if (ls >> a >> andWord >> b && andWord == "and") {
                // "lbl is between a and b"
                eqs.push_back(Equation{
                    .coeffs = {0.5f, 0.5f, -1.0f},
                    .vars = {a, b, lbl},
                });
            }
        } else {
            // "lbl is +17,-161 from A" -- word holds "+17,-161"
            char comma;
            std::istringstream ds(word);
            string from;
            // lbl = delta + a
            // => lbl - a = delta
            if (ds >> delta.x >> comma >> delta.y && comma == ',' && ls >> from >> a && from == "from") {
                eqs.push_back(Equation{
                    .coeffs = {1.0f, -1.0f},
                    .vars = {lbl, a},
                    .constant = delta,
                });
            }
        }
    }
}

Equations partitionProblem(std::span<const string> roots, Equations remaining) {
    stack<string> frontier(std::from_range, roots);
    set<string> visited;
    Equations keep;

    while (!frontier.empty()) {
        string cur = frontier.top();
        frontier.pop();

        registerLabel(cur);
        if (!visited.insert(cur).second)
            continue;

        // consume all equations that include this variable
        auto [includes, excludes] = partitionBy(remaining, [&](const Equation &e) { return mentions(e, cur); });
        remaining = std::move(excludes);
        for (const auto &v : includes | std::views::transform(&Equation::vars) | std::views::join)
            frontier.push(v);
        keep.insert(keep.end(), std::make_move_iterator(includes.begin()), std::make_move_iterator(includes.end()));
    }
    return keep;
}

using View = mdspan<double, Kokkos::dextents<size_t, 2>, Kokkos::layout_stride>;

// Rows [r0, r0+nr) x columns [c0, c0+nc) of A, sharing storage.
View block(View A, size_t r0, size_t c0, size_t nr, size_t nc) {
    return Kokkos::submdspan(A, std::pair{r0, r0 + nr}, std::pair{c0, c0 + nc});
}

// Entries here are O(1) (coefficients 0.5, 1, -1), so an absolute tolerance is enough to call a pivot zero.
constexpr double kPivotTol = 1e-9;

void swapRows(View A, size_t i, size_t j) {
    if (i == j) return;
    for (size_t c = 0; c < A.extent(1); ++c)
        std::swap(A[i, c], A[j, c]);
}

// Apply the row interchanges recorded in piv (row t was swapped with row piv[t], in order) to A
// (std::linalg has no equivalent; this is LAPACK's laswp).
void applyPivots(View A, std::span<const size_t> piv) {
    for (size_t t = 0; t < piv.size(); ++t)
        swapRows(A, t, piv[t]);
}

// In-place recursive LU with partial (row) pivoting, for any m x n A: P A = L U. On return the strict lower part
// of A holds L (unit diagonal implied, rows permuted consistently) and the upper part holds U. piv has min(m,n)
// entries: row t was swapped with row piv[t] (relative to this block) before eliminating column t. The row swaps
// and Gauss transforms are applied to b as they happen, so b becomes L^-1 P b. A column that is all zero below
// (and including) the diagonal is skipped, leaving a zero on U's diagonal.
// Splits the min(m,n) pivot columns in half:
//   factor the left panel [A11; A21]; swap rows of the right columns to match; A12 := L11^-1 A12;
//   A22 -= A21 A12; recurse on A22; swap rows of A21 to match.
void luRecursive(View A, RHS b, std::span<size_t> piv) {
    const size_t m = A.extent(0), n = A.extent(1);
    if (m == 0 || n == 0) return;

    if (m == 1 || n == 1) { // single pivot column (or single row: nothing to eliminate)
        size_t p = 0;
        for (size_t i = 1; i < m; ++i)
            if (std::abs(A[i, 0]) > std::abs(A[p, 0])) p = i;
        piv[0] = p;
        if (std::abs(A[p, 0]) <= kPivotTol) return; // (numerically) zero column
        if (p != 0) {
            std::swap(A[0, 0], A[p, 0]);
            std::swap(b[0], b[p]);
        }
        for (size_t i = 1; i < m; ++i) { // n == 1 here whenever m > 1
            A[i, 0] /= A[0, 0];
            b[i] -= b[0] * static_cast<float>(A[i, 0]);
        }
        return;
    }

    const size_t n1 = std::min(m, n) / 2;
    luRecursive(block(A, 0, 0, m, n1), b, piv.first(n1));
    applyPivots(block(A, 0, n1, m, n - n1), piv.first(n1));

    View A11 = block(A, 0, 0, n1, n1), A12 = block(A, 0, n1, n1, n - n1);
    View A21 = block(A, n1, 0, m - n1, n1), A22 = block(A, n1, n1, m - n1, n - n1);
    la::triangular_matrix_matrix_left_solve(A11, la::lower_triangle, la::implicit_unit_diagonal, A12, A12);
    la::matrix_product(la::scaled(-1.0, A21), A12, A22, A22); // A22 -= A21 * A12

    auto tail = piv.subspan(n1);
    luRecursive(A22, RHS(b.data_handle() + n1, m - n1), tail);
    applyPivots(A21, tail);
    for (auto &p : tail) p += n1; // make relative to this block
}

// Greedy left-to-right rank-revealing pass on a copy of A: a column is a pivot column if it is independent of the
// pivot columns before it. Returns a column order with the pivot columns first, then the rest, and the rank.
// (Needed because the LU above has no column pivoting: with more unknowns than independent equations the leading
// columns need not be independent, and a zero on U's diagonal cannot simply be skipped.)
std::pair<vector<size_t>, size_t> independentColumnsFirst(Matrix A) {
    const size_t m = A.extent(0), n = A.extent(1);
    vector<double> w(m * n);
    View W(w.data(), View::mapping_type(Kokkos::dextents<size_t, 2>(m, n), array<size_t, 2>{1, m}));
    for (size_t j = 0; j < n; ++j)
        for (size_t i = 0; i < m; ++i) W[i, j] = A[i, j];

    vector<size_t> pivots, dependent;
    vector<double> l(m);
    size_t r = 0;
    for (size_t c = 0; c < n; ++c) {
        size_t p = r;
        for (size_t i = r + 1; i < m; ++i)
            if (std::abs(W[i, c]) > std::abs(W[p, c])) p = i;
        if (r == m || std::abs(W[p, c]) <= kPivotTol) {
            dependent.push_back(c);
            continue;
        }
        for (size_t j = c; j < n; ++j) std::swap(W[r, j], W[p, j]);
        for (size_t i = r + 1; i < m; ++i) l[i] = W[i, c] / W[r, c];
        for (size_t j = c + 1; j < n; ++j)
            for (size_t i = r + 1; i < m; ++i)
                W[i, j] -= l[i] * W[r, j];
        pivots.push_back(c);
        ++r;
    }
    pivots.insert(pivots.end(), dependent.begin(), dependent.end());
    return {std::move(pivots), r};
}

// Solves A x = b (in place: A and b are destroyed). Steps:
//   1. choose a column order that puts independent columns first, and permute A's columns to match;
//   2. P A = L U with row pivoting; b becomes L^-1 P b;
//   3. back-substitute U x = b over the leading rank x rank block; the unknowns for the remaining (dependent)
//      columns are set to 0 (a basic solution);
//   4. undo the column permutation, so x is indexed by the original columns (i.e. by label).
// If the system is underdetermined, only unknowns determined by the equations are meaningful. Redundant equations
// (rank < rows) are not checked for consistency.
void solveSystem(Matrix A, RHS b, RHS x) {
    const size_t m = A.extent(0), n = A.extent(1);
    auto [perm, rank] = independentColumnsFirst(A); // perm[new column] = original column

    vector<double> copy(m * n);
    for (size_t j = 0; j < n; ++j)
        for (size_t i = 0; i < m; ++i) copy[i + j * m] = A[i, perm[j]];
    for (size_t j = 0; j < n; ++j)
        for (size_t i = 0; i < m; ++i) A[i, j] = copy[i + j * m];

    vector<size_t> piv(std::min(m, n));
    luRecursive(View(A), b, piv);

    vector<Point> y(n); // solution in permuted column order; defaults to 0
    for (size_t i = rank; i-- > 0;) {
        Point s = b[i];
        for (size_t j = i + 1; j < rank; ++j)
            s -= y[j] * static_cast<float>(A[i, j]);
        y[i] = s / static_cast<float>(A[i, i]);
    }
    for (size_t j = 0; j < n; ++j) x[perm[j]] = y[j];
}

// Fill `matrix` (one row per equation, one column per label, plus a final constants column).
void fillMatrix(Matrix A, RHS b, const Equations &equations, const map<string, int> &labels) {
    for (int i=0; i < equations.size(); i++) {
        auto &eq = equations[i];
        for (int k=0; k < eq.coeffs.size(); k++) {
            int j = labels.at(eq.vars[k]);
            A[i, j] = eq.coeffs[k];
        }
        b[i] = eq.constant;
    }
}

int main(int argc, char *argv[]) {
    std::ifstream fin(argv[1]);

    Equations equations;
    registerLabel("X");
    registerLabel("SHOVEL");

    readProblem(fin, equations);
    println("before: {} equations", equations.size());
    equations = partitionProblem(array<string, 2>{"SHOVEL", "X"}, std::move(equations));
    println("partitioned: {} variables and {} equations", labels.size(), equations.size());

    // Column-major (layout_left) matrix: one row per equation, one column per variable label.
    const size_t rows = equations.size(), cols = labels.size();
    vector<double> storage(rows * cols, 0.0);
    Matrix system(storage.data(), rows, cols);
    vector<Point> bStorage(rows), xStorage(cols);
    RHS b(bStorage.data(), rows), x(xStorage.data(), cols);
    fillMatrix(system, b, equations, labels);
    solveSystem(system, b, x);

    println("Part 1: {}", x[labels.at("SHOVEL")]);
    println("Part 2: {}", x[labels.at("X")]);

    return 0;
}