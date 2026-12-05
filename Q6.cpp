// Question Six - Shortest safe route on a flood map by breadth-first search (C++17)
// Build: g++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined Q6.cpp -o Q6
// Usage: ./Q6 map.txt [--areas]
// Map file: one row per line, no spaces.  S = rescue base, E = safe zone, # = flooded, . = passable,
//           @ = a cell that is BOTH base and safe zone (used to test S and E in the same cell).
// Exit code: 0 route found, 1 no route, 2 bad input.
#include <algorithm>
#include <fstream>
#include <iostream>
#include <istream>
#include <optional>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct Cell { int r, c; };

struct Grid {
    int rows = 0, cols = 0;
    std::vector<std::string> cells;
    Cell start{-1, -1}, end{-1, -1};
    bool flooded(int r, int c) const { return cells[r][c] == '#'; }
    bool inside(int r, int c) const { return r >= 0 && r < rows && c >= 0 && c < cols; }
};

class GridError : public std::runtime_error {
public:
    explicit GridError(const std::string& m) : std::runtime_error(m) {}
};

Grid parseGrid(std::istream& in) {
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();     // tolerate Windows line endings
        lines.push_back(line);
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();   // ignore trailing blank lines
    if (lines.empty()) throw GridError("the map is empty");

    Grid g;
    g.rows = static_cast<int>(lines.size());
    g.cols = static_cast<int>(lines[0].size());
    int starts = 0, ends = 0;
    for (int r = 0; r < g.rows; ++r) {
        if (static_cast<int>(lines[r].size()) != g.cols)
            throw GridError("row " + std::to_string(r) + " has " + std::to_string(lines[r].size()) +
                            " columns, expected " + std::to_string(g.cols));
        for (int c = 0; c < g.cols; ++c) {
            char ch = lines[r][c];
            if (ch != '.' && ch != '#' && ch != 'S' && ch != 'E' && ch != '@')
                throw GridError(std::string("unknown character '") + ch + "' at (" + std::to_string(r) + "," + std::to_string(c) + ")");
            if (ch == 'S' || ch == '@') { ++starts; g.start = {r, c}; }
            if (ch == 'E' || ch == '@') { ++ends;   g.end = {r, c}; }
        }
    }
    if (starts != 1) throw GridError("the map must contain exactly one start (S), found " + std::to_string(starts));
    if (ends != 1)   throw GridError("the map must contain exactly one safe zone (E), found " + std::to_string(ends));
    g.cells = std::move(lines);
    return g;
}

// BFS from the start. Every cell is queued at most once, so time O(R*C) and space O(R*C).
// BFS explores in rings of equal distance, so the first time E is reached is by a shortest route.
std::optional<std::vector<Cell>> shortestRoute(const Grid& g) {
    const int R = g.rows, C = g.cols;
    std::vector<int> parent(R * C, -1);
    std::vector<char> seen(R * C, 0);
    auto id = [C](int r, int c) { return r * C + c; };

    std::queue<Cell> q;
    q.push(g.start);
    seen[id(g.start.r, g.start.c)] = 1;
    static const int dr[4] = {-1, 1, 0, 0}, dc[4] = {0, 0, -1, 1};   // up, down, left, right

    while (!q.empty()) {
        Cell cur = q.front(); q.pop();
        if (cur.r == g.end.r && cur.c == g.end.c) {                  // rebuild the route from parent links
            std::vector<Cell> route;
            for (int at = id(cur.r, cur.c); at != -1; at = parent[at]) route.push_back({at / C, at % C});
            std::reverse(route.begin(), route.end());
            return route;
        }
        for (int d = 0; d < 4; ++d) {
            int nr = cur.r + dr[d], nc = cur.c + dc[d];
            if (!g.inside(nr, nc) || g.flooded(nr, nc) || seen[id(nr, nc)]) continue;
            seen[id(nr, nc)] = 1;
            parent[id(nr, nc)] = id(cur.r, cur.c);
            q.push({nr, nc});
        }
    }
    return std::nullopt;                                             // queue emptied: E is unreachable
}

// Groups of '#' cells joined up/down/left/right (flood fill). Each group is returned sorted.
std::vector<std::vector<Cell>> floodedAreas(const Grid& g) {
    std::vector<std::vector<Cell>> areas;
    std::vector<char> seen(g.rows * g.cols, 0);
    static const int dr[4] = {-1, 1, 0, 0}, dc[4] = {0, 0, -1, 1};
    for (int r = 0; r < g.rows; ++r)
        for (int c = 0; c < g.cols; ++c) {
            if (!g.flooded(r, c) || seen[r * g.cols + c]) continue;
            std::vector<Cell> area;
            std::queue<Cell> q;
            q.push({r, c}); seen[r * g.cols + c] = 1;
            while (!q.empty()) {
                Cell cur = q.front(); q.pop();
                area.push_back(cur);
                for (int d = 0; d < 4; ++d) {
                    int nr = cur.r + dr[d], nc = cur.c + dc[d];
                    if (g.inside(nr, nc) && g.flooded(nr, nc) && !seen[nr * g.cols + nc]) {
                        seen[nr * g.cols + nc] = 1; q.push({nr, nc});
                    }
                }
            }
            std::sort(area.begin(), area.end(), [](const Cell& a, const Cell& b) { return a.r != b.r ? a.r < b.r : a.c < b.c; });
            areas.push_back(area);
        }
    return areas;
}

static std::string cellStr(const Cell& c) { return "(" + std::to_string(c.r) + "," + std::to_string(c.c) + ")"; }

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: " << argv[0] << " map.txt [--areas]\n"; return 2; }
    std::ifstream file(argv[1]);
    if (!file) { std::cerr << "Error: cannot open '" << argv[1] << "'\n"; return 2; }
    bool wantAreas = argc > 2 && std::string(argv[2]) == "--areas";

    Grid g;
    try { g = parseGrid(file); }
    catch (const GridError& e) { std::cerr << "Error: " << e.what() << "\n"; return 2; }

    auto route = shortestRoute(g);
    int code;
    if (!route) {
        std::cout << "No route: the safe zone " << cellStr(g.end) << " cannot be reached from the base " << cellStr(g.start) << ".\n";
        code = 1;
    } else {
        std::cout << "Shortest route: " << route->size() - 1 << " moves\nRoute: ";
        for (std::size_t i = 0; i < route->size(); ++i) std::cout << (i ? " -> " : "") << cellStr((*route)[i]);
        std::cout << "\n";
        std::vector<std::string> shown = g.cells;                    // draw the route with '*'
        for (const Cell& c : *route) if (shown[c.r][c.c] == '.') shown[c.r][c.c] = '*';
        for (const auto& row : shown) std::cout << "  " << row << "\n";
        code = 0;
    }
    if (wantAreas) {
        auto areas = floodedAreas(g);
        std::cout << "Flooded areas: " << areas.size() << "\n";
        for (std::size_t i = 0; i < areas.size(); ++i) {
            std::cout << "  Area " << i + 1 << ":";
            for (const Cell& c : areas[i]) std::cout << " " << cellStr(c);
            std::cout << "\n";
        }
    }
    return code;
}
