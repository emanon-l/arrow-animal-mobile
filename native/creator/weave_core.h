// Internal C17 path builder shared by offline presets and the local sketch generator.
// Each translation unit owns one scratch workspace. Calls within a workspace are serialized.
#pragma once
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { WEAVE_SIDE = 320, MAX = 120, STEP = 6, LIM = 256 };
typedef struct {
    int x, y;
} Point;
typedef struct {
    int n;
    Point p[LIM];
} Line;
typedef struct {
    int count, w, h, open, depth;
    Line line[MAX];
} Map;
static Map grid, best;
static int reserved[WEAVE_SIDE][WEAVE_SIDE];
static int owner[WEAVE_SIDE][WEAVE_SIDE];
static uint32_t seed;
static int roll(int n) {
    seed = 1664525u * seed + 1013904223u;
    return (seed >> 8) % n;
}

static int dist(Point a, Point b) { return abs(a.x - b.x) + abs(a.y - b.y); }
static const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
static void add(Line *l, Point q) {
    if (l->n >= LIM)
        abort();
    l->p[l->n++] = q;
}
static int insert(Line l) {
    if (grid.w > WEAVE_SIDE || grid.h > WEAVE_SIDE || grid.count >= MAX || l.n < 13)
        return 0;
    for (int k = 0; k < l.n; k++) {
        Point q = l.p[k];
        if (q.x < 2 || q.y < 2 || q.x >= grid.w - 2 || q.y >= grid.h - 2)
            return 0;
        for (int y = -2; y <= 2; y++)
            for (int x = -2; x <= 2; x++)
                if (owner[q.y + y][q.x + x])
                    return 0;
    }
    for (int k = 0; k < l.n; k++) {
        Point q = l.p[k];
        if (owner[q.y][q.x])
            return 0;
        owner[q.y][q.x] = grid.count + 1;
    }
    grid.line[grid.count++] = l;
    return 1;
}
// Sample complete contours first. Splitting by travelled distance rather than
// angle keeps petals and sharply curved regions from producing tiny fragments.
typedef struct {
    int n;
    Point p[16384];
} Ribbon;
static Ribbon ribbon;
static int sample(double x, double y) {
    Point q = {(int)lround(x), (int)lround(y)};
    int n = ribbon.n;
    if (n >= (int)(sizeof ribbon.p / sizeof ribbon.p[0]) - 2)
        return 0;
    if (n) {
        Point prev = ribbon.p[n - 1];
        if (!dist(prev, q))
            return 1;
        if (n > 1 && !dist(ribbon.p[n - 2], q)) {
            ribbon.n--;
            return 1;
        }
        if (dist(prev, q) > 1) {
            if (abs(prev.x - q.x) != 1 || abs(prev.y - q.y) != 1)
                return 0;
            ribbon.p[ribbon.n++] = (Point){prev.x, q.y};
        }
    }
    ribbon.p[ribbon.n++] = q;
    return 1;
}
static int split(int pitch, int closed) {
    int n = ribbon.n;
    if (closed && n > 1 && !dist(ribbon.p[0], ribbon.p[n - 1]))
        n--;
    int pieces = (n + pitch / 2) / pitch;
    if (!pieces)
        pieces = 1;
    int start = closed ? roll(n) : 0;
    // Reserve a pair of sweeping arcs on long spirals and one on large rings.
    // Pay for the extra length across the whole contour, keeping its neighbors playable.
    int spans = pieces >= 24 ? 2 : pieces >= 8 ? 1 : 0;
    int stride = spans ? pieces / spans : 1;
    int special = spans ? roll(stride) : -1;
    int a = 0, weight = 0;
    for (int j = 1; j <= pieces; j++) {
        weight += 1 + (spans && (j - 1) % stride == special && j <= stride * spans);
        int edge = j == pieces ? n : n * weight / (pieces + spans) + roll(13) - 6;
        int limit = edge - (closed || j < pieces ? 8 : 0);
        if (limit - a < 49 || limit - a > LIM - 2)
            return 0;
        Line line = {0};
        for (int k = a; k < limit; k++)
            add(&line, ribbon.p[(k + start) % n]);
        if (!insert(line))
            return 0;
        a = edge;
    }
    return 1;
}
// In the Wildlife chapter, the contour is playable too. Its paths are laid
// first, then a coarser interior grid ensures clearance at the turns.
enum { PITCH = 8, MASK = 42 };
static int wildlife, opening_goal;
static int animal_mask[MASK][MASK];
static int animal_width, animal_height;
static double dot_distance(double x, double y) { return x * x + y * y; }
static int fill_interior(int pitch, int ox, int oy) {
    int taken[MASK][MASK];
    memcpy(taken, animal_mask, sizeof taken);
    int w = animal_width, h = animal_height;
    for (int trial = 0; trial < w * h * 3; trial++) {
        int x = roll(w), y = roll(h);
        if (taken[y][x])
            continue;
        Point run[16];
        int straight = trial < w * h / 18 && roll(3) == 0;
        int goal = straight ? 6 + roll(5) : 8 + roll(7);
        int pref = roll(2) ? 20 : 55;
        int dir = -1, n = 0;
        while (n < goal) {
            run[n++] = (Point){x, y};
            taken[y][x] = 1;
            int d = -1, top = -1;
            for (int k = 0; k < 4; k++) {
                int X = x + dx[k], Y = y + dy[k];
                if (X < 0 || Y < 0 || X >= w || Y >= h || taken[Y][X])
                    continue;
                if (straight && dir >= 0 && dir != k)
                    continue;
                int score = roll(100) + (dir == k ? pref : 0);
                if (score > top) {
                    top = score;
                    d = k;
                }
            }
            if (d < 0)
                break;
            dir = d;
            x += dx[d];
            y += dy[d];
        }
        if (n < 6) {
            for (int i = 0; i < n; i++)
                taken[run[i].y][run[i].x] = 0;
            continue;
        }
        Line l = {0};
        add(&l, (Point){ox + pitch * run[0].x, oy + pitch * run[0].y});
        for (int j = 1; j < n; j++)
            for (int i = 1; i <= pitch; i++) {
                Point prev = l.p[l.n - 1];
                add(&l, (Point){prev.x + run[j].x - run[j - 1].x, prev.y + run[j].y - run[j - 1].y});
            }
        if (!insert(l))
            return 0;
    }
    return 1;
}
static int distinct_paths(void) {
    int straights = 0;
    for (int i = 0; i < grid.count; i++) {
        Line *l = &grid.line[i];
        if (dist(l->p[0], l->p[l->n - 1]) == l->n - 1 &&
            (l->p[0].x == l->p[l->n - 1].x || l->p[0].y == l->p[l->n - 1].y))
            straights++;
    }
    return straights;
}
typedef struct {
    int end, trim, dir, ext, depth, score;
} Move;
static int exits(int i, int end, int trim, int dir, int ext, int *depth, int *links, int *last,
                 int *removed, int *rank) {
    Line *l = &grid.line[i];
    Point head = l->p[end ? l->n - 1 - trim : trim];
    int x = head.x, y = head.y;
    *depth = 1;
    *last = *links = 0;
    for (int step = 1;; step++) {
        x += dx[dir];
        y += dy[dir];
        if (x < 0 || y < 0 || x >= grid.w || y >= grid.h)
            return 1;
        if (step <= ext) {
            if (reserved[y][x] || x < 2 || y < 2 || x >= grid.w - 2 || y >= grid.h - 2)
                return 0;
            int gap = wildlife ? 4 : 2;
            if (x < gap || y < gap || x >= grid.w - gap || y >= grid.h - gap)
                return 0;
            for (int a = -gap; a <= gap; a++)
                for (int b = -gap; b <= gap; b++)
                    if (owner[y + a][x + b] && owner[y + a][x + b] != i + 1)
                        return 0;
        }
        int k = owner[y][x] - 1;
        if (k < 0)
            continue;
        if (k == i || !removed[k])
            return 0;
        if (*depth <= rank[k])
            *depth = rank[k] + 1;
        if (*last < removed[k])
            *last = removed[k];
        (*links)++;
    }
}
// Peel from either end. A later exit may cross any number of already removed paths.
// Reject cycles, prefer long dependency chains, and allow a short exit elbow as a fallback.
static int orient(int ring) {
    memset(reserved, 0, sizeof reserved);
    int removed[MAX] = {0}, rank[MAX] = {0};
    static Map result;
    result = (Map){0};
    result.w = grid.w;
    result.h = grid.h;
    for (int step = 0; step < grid.count; step++) {
        int chosen = -1;
        Move bestMove = {.score = INT_MIN};
        for (int i = 0; i < grid.count; i++)
            if (!removed[i]) {
                Line *l = &grid.line[i];
                for (int e = 0; e < 2; e++)
                    for (int variant = 0; variant < 5; variant++) {
                        int trim = ring && variant < 3 ? variant : 0;
                        if (!ring && variant > 0 && variant < 3)
                            continue;
                        Point a = l->p[e ? l->n - 1 - trim : trim],
                              b = l->p[e ? l->n - 2 - trim : trim + 1];
                        int dir = a.x > b.x ? 1 : a.x < b.x ? 3 : a.y > b.y ? 2 : 0;
                        int ext = variant >= 3 ? (wildlife ? 3 : 2) : 0;
                        if (l->n - trim + ext > LIM)
                            continue;
                        if (ext)
                            dir = (dir + (variant == 3 ? 1 : 3)) % 4;
                        int depth, links, last;
                        if (!exits(i, e, trim, dir, ext, &depth, &links, &last, removed, rank))
                            continue;
                        Point ref = l->p[e ? l->n - 1 - trim - 5 : trim + 5];
                        int tangent = dx[dir] * (a.x - ref.x) + dy[dir] * (a.y - ref.y);
                        int score = depth * 8 + (last == step ? 18 : 0) + (links > 0 ? 25 : 0) +
                                    roll(26) - ext * 11 - trim * 3 + tangent * (wildlife ? 6 : 3);
                        // Reserve independent exits at the start, then pursue deep chains.
                        if (step < opening_goal && depth == 1)
                            score += 500;
                        if (opening_goal && tangent < 3)
                            score -= 18;
                        if (score > bestMove.score) {
                            bestMove = (Move){e, trim, dir, ext, depth, score};
                            chosen = i;
                        }
                    }
            }
        if (chosen < 0)
            return 0;
        Move m = bestMove;
        Line *src = &grid.line[chosen], dst = {0};
        int start = m.end ? src->n - 1 - m.trim : m.trim;
        Point p = src->p[start];
        for (int j = 0; j < m.trim; j++) {
            Point q = src->p[m.end ? src->n - 1 - j : j];
            owner[q.y][q.x] = 0;
        }
        for (int j = m.ext; j > 0; j--) {
            Point q = {p.x + dx[m.dir] * j, p.y + dy[m.dir] * j};
            owner[q.y][q.x] = chosen + 1;
            add(&dst, q);
        }
        for (int k = start; k >= 0 && k < src->n; k += m.end ? -1 : 1)
            add(&dst, src->p[k]);
        for (int x = p.x, y = p.y; x >= 0 && x < grid.w && y >= 0 && y < grid.h;
             x += dx[m.dir], y += dy[m.dir])
            reserved[y][x] = 1;
        removed[chosen] = step + 1;
        rank[chosen] = m.depth;
        result.line[result.count++] = dst;
    }
    // Recompute after trimming. Later elbows must never obstruct an earlier exit.
    memset(owner, 0, sizeof owner);
    memset(reserved, 0, sizeof reserved);
    for (int i = 0; i < result.count; i++) {
        Line *a = &result.line[i];
        int depth = 1;
        Point p = a->p[0], q = a->p[1];
        for (int x = p.x, y = p.y; x >= 0 && x < result.w && y >= 0 && y < result.h;
             x += p.x - q.x, y += p.y - q.y) {
            if (owner[y][x] >= depth)
                depth = owner[y][x] + 1;
            reserved[y][x] = 1;
        }
        for (int j = 0; j < a->n; j++) {
            Point t = a->p[j];
            if (j && reserved[t.y][t.x])
                return 0;
            owner[t.y][t.x] = depth;
        }
        if (depth == 1)
            result.open++;
        if (depth > result.depth)
            result.depth = depth;
    }
    grid = result;
    return 1;
}
// Reject opposing tips and swept wings that are too close in the fitted view.
// Lattice spacing alone does not account for the footprint of the arrowhead.
static int separated_tips(int bold) {
    typedef struct {
        double x, y;
    } TipPoint;
    double s = fmin(640. / grid.w, 494. / grid.h), r = bold ? fmax(6.9, 2.64 * s) : fmax(5.9, 2.28 * s);
    TipPoint corners[MAX][3];
    for (int i = 0; i < grid.count; i++) {
        Point a = grid.line[i].p[0], b = grid.line[i].p[1];
        double ux = a.x - b.x, uy = a.y - b.y;
        for (int k = -1; k <= 1; k++) {
            double advance = .55 * s + (k ? -1.29 : .47) * r;
            TipPoint m = {a.x * s + ux * advance - uy * k * r, a.y * s + uy * advance + ux * k * r};
            corners[i][k + 1] = m;
            for (int j = 0; j < i; j++)
                for (int p = 0; p < 3; p++) {
                    TipPoint t = corners[j][p];
                    if (dot_distance(m.x - t.x, m.y - t.y) < 30.25)
                        return 0;
                }
        }
    }
    return 1;
}
