#define CHECK(cond, msg)                                              \
    do {                                                              \
        ++g_checks;                                                   \
        if (!(cond)) {                                                \
            ++g_fail;                                                 \
            if (g_fail <= 20) std::cerr << "FAIL: " << msg << "\n";   \
        }                                                             \
    } while (0)

// 方向顺序与 Direction 枚举一致：上、右、下、左
static const int DR[4] = { -1, 0, 1, 0 };
static const int DC[4] = { 0, 1, 0, -1 };

static bool isOpen(const Cell& c, int d) {
    switch (d) {
    case 0: return !c.wallTop;
    case 1: return !c.wallRight;
    case 2: return !c.wallBottom;
    default: return !c.wallLeft;
    }
}

static void setWall(Cell& c, int d, bool v) {
    switch (d) {
    case 0: c.wallTop = v; break;
    case 1: c.wallRight = v; break;
    case 2: c.wallBottom = v; break;
    default: c.wallLeft = v; break;
    }
}

static bool inBounds(int r, int c, int W, int H) { return r >= 0 && r < H && c >= 0 && c < W; }

static bool sameCell(const Cell& a, const Cell& b) {
    return a.wallTop == b.wallTop && a.wallRight == b.wallRight &&
        a.wallBottom == b.wallBottom && a.wallLeft == b.wallLeft;
}

static bool sameGrid(const MazeGrid& a, const MazeGrid& b) {
    if (a.size() != b.size()) return false;
    for (size_t r = 0; r < a.size(); ++r) {
        if (a[r].size() != b[r].size()) return false;
        for (size_t c = 0; c < a[r].size(); ++c)
            if (!sameCell(a[r][c], b[r][c])) return false;
    }
    return true;
}

static std::string tag(const std::string& what, int W, int H) {
    return what + " [" + std::to_string(W) + "x" + std::to_string(H) + "]";
}

// ---------- A / G. 迷宫结构 ----------
// perfect = true：必须恰好 N-1 条通路（生成树）；false：带环路，通路数 >= N-1，且规模足够大时 > N-1
static void checkMazeStructure(const MazeGrid& m, int W, int H, const std::string& name, bool perfect) {
    CHECK((int)m.size() == H, name << ": row count");
    if ((int)m.size() != H) return;
    for (int r = 0; r < H; ++r) {
        CHECK((int)m[r].size() == W, name << ": row " << r << " width");
        if ((int)m[r].size() != W) return;
    }
    for (int r = 0; r < H; ++r)
        for (int c = 0; c < W; ++c) {
            if (r == 0) CHECK(m[r][c].wallTop, name << ": top boundary open at " << r << "," << c);
            if (r == H - 1) CHECK(m[r][c].wallBottom, name << ": bottom boundary open at " << r << "," << c);
            if (c == 0) CHECK(m[r][c].wallLeft, name << ": left boundary open at " << r << "," << c);
            if (c == W - 1) CHECK(m[r][c].wallRight, name << ": right boundary open at " << r << "," << c);
            if (c + 1 < W)
                CHECK(m[r][c].wallRight == m[r][c + 1].wallLeft,
                    name << ": wall mismatch between " << r << "," << c << " and right neighbor");
            if (r + 1 < H)
                CHECK(m[r][c].wallBottom == m[r + 1][c].wallTop,
                    name << ": wall mismatch between " << r << "," << c << " and lower neighbor");
        }
    long edges = 0;
    for (int r = 0; r < H; ++r)
        for (int c = 0; c < W; ++c) {
            if (c + 1 < W && !m[r][c].wallRight) ++edges;
            if (r + 1 < H && !m[r][c].wallBottom) ++edges;
        }
    long tree = (long)W * H - 1;
    if (perfect)
        CHECK(edges == tree, name << ": open passages " << edges << ", expected " << tree);
    else {
        CHECK(edges >= tree, name << ": open passages " << edges << " < spanning tree size " << tree);
        if ((long)W * H >= 600)
            CHECK(edges > tree, name << ": loopRate > 0 but maze has no loop (open passages " << edges << ")");
    }

    std::vector<char> seen((size_t)W * H, 0);
    std::queue<int> q;
    q.push(0);
    seen[0] = 1;
    long cnt = 1;
    while (!q.empty()) {
        int cur = q.front();
        q.pop();
        int r = cur / W, c = cur % W;
        for (int d = 0; d < 4; ++d) {
            if (!isOpen(m[r][c], d)) continue;
            int nr = r + DR[d], nc = c + DC[d];
            if (!inBounds(nr, nc, W, H)) continue;
            int id = nr * W + nc;
            if (!seen[id]) {
                seen[id] = 1;
                ++cnt;
                q.push(id);
            }
        }
    }
    CHECK(cnt == (long)W * H, name << ": only " << cnt << " of " << (long)W * H << " cells reachable");
}

// ---------- B. 拆墙记录回放 ----------
static long countEdges(const MazeGrid& m, int W, int H) {
    long edges = 0;
    for (int r = 0; r < H; ++r)
        for (int c = 0; c < W; ++c) {
            if (c + 1 < W && !m[r][c].wallRight) ++edges;
            if (r + 1 < H && !m[r][c].wallBottom) ++edges;
        }
    return edges;
}

// loopRate 的约定：先生成树(N-1 条通路)，再额外拆除 floor(loopRate * 剩余内部墙数) 面墙，1 则全部打开
static long expectedEdges(int W, int H, double loopRate) {
    long tree = (long)W * H - 1;
    long internalWalls = (long)(W - 1) * H + (long)(H - 1) * W;
