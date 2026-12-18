#include "creator.h"
#include "weave_core.h"

// Work at a fixed long edge. This leaves room for outward turns even when
// adaptive recognition used all 256 cells, and keeps the source editable.
enum { PAD = 6, EDGE = SIDE - 2 * PAD };
static unsigned char inked[CELLS], wall[CELLS], inside[CELLS], feature[CELLS], edges[CELLS],
    near_rim[CELLS];
static int queue[CELLS], index_at[CELLS];
static int w, h;
static double scale;
static int project(int x) { return PAD + (int)lround(x * scale); }
static void mark(unsigned char *mask, int x, int y, int radius) {
    for (int j = y - radius; j <= y + radius; j++)
        if (j >= 0 && j < h)
            for (int i = x - radius; i <= x + radius; i++)
                if (i >= 0 && i < w)
                    mask[j * w + i] = 1;
}
static void raster(const Grid *g) {
    int extent = g->cols > g->rows ? g->cols : g->rows;
    scale = (EDGE - 1.) / (extent - 1.);
    w = project(g->cols - 1) + PAD + 1;
    h = project(g->rows - 1) + PAD + 1;
    memset(inked, 0, sizeof inked);
    for (int i = 0; i < g->cols * g->rows; i++)
        if (g->ink[i]) {
            int x = i % g->cols, y = i / g->cols;
            int X = project(x), Y = project(y);
            inked[Y * w + X] = 1;
            if (x + 1 < g->cols && (g->links[i] & 2))
                for (int j = X; j <= project(x + 1); j++)
                    inked[Y * w + j] = 1;
            if (y + 1 < g->rows && (g->links[i] & 4))
                for (int j = Y; j <= project(y + 1); j++)
                    inked[j * w + X] = 1;
        }
}
static void dilate(int radius) {
    memset(wall, 0, sizeof wall);
    for (int i = 0; i < w * h; i++)
        if (inked[i])
            mark(wall, i % w, i / w, radius);
}
// A small closing seals scanner gaps. Keep all sizable enclosed regions,
// without following whiskers or isolated strokes into the background.
static void regions(int radius) {
    dilate(radius);
    memset(inside, 0, sizeof inside);
    memset(feature, 0, sizeof feature);
    for (int i = 0; i < w * h; i++)
        if (!wall[i]) {
            queue[0] = i;
            int n = 1, border = 0;
            wall[i] = 1;
            for (int j = 0; j < n; j++) {
                int x = queue[j] % w, y = queue[j] / w;
                for (int d = 0; d < 4; d++) {
                    int X = x + dx[d], Y = y + dy[d];
                    if (X < 0 || X >= w || Y < 0 || Y >= h) {
                        border = 1;
                        continue;
                    }
                    int k = Y * w + X;
                    if (!wall[k]) {
                        wall[k] = 1;
                        queue[n++] = k;
                    }
                }
            }
            // Small enclosed spaces are often eyes, ears, windows or a symbol
            // on the body. Preserve their negative space as well as the ink.
            if (!border && n < w * h / 17)
                for (int j = 0; j < n; j++)
                    feature[queue[j]] = 1;
            if (!border && n >= 72)
                for (int j = 0; j < n; j++)
                    mark(inside, queue[j] % w, queue[j] / w, radius + 1);
        }
}
// Trace directed pixel edges with the filled side on the right. At diagonal
// contacts prefer a right turn, so two touching shapes stay distinct.
static int contour(void) {
    memset(edges, 0, sizeof edges);
    for (int i = w + 1; i < w * (h - 1); i++)
        if (inside[i]) {
            if (!inside[i - w])
                edges[i] |= 2;
            if (!inside[i + 1])
                edges[i + 1] |= 4;
            if (!inside[i + w])
                edges[i + w + 1] |= 8;
            if (!inside[i - 1])
                edges[i + w] |= 1;
        }
    static int loop[CREATOR_OUTLINE_MAX];
    int largest = 0, len = 0;
    for (int i = 0; i < w * h; i++)
        while (edges[i]) {
            int p = i, d = 0, n = 0, area = 0;
            do {
                const int turns[] = {1, 0, 3, 2};
                int k = 0;
                while (k < 4 && !(edges[p] & (1 << ((d + turns[k]) % 4))))
                    k++;
                if (k == 4)
                    return 0;
                d = (d + turns[k]) % 4;
                edges[p] &= ~(1 << d);
                if (n < CREATOR_OUTLINE_MAX)
                    queue[n] = p;
                n++;
                area += (p % w) * dy[d];
                p += dy[d] * w + dx[d];
            } while (p != i);
            if (area > largest) {
                if (n > CREATOR_OUTLINE_MAX)
                    return 0;
                largest = area;
                len = n;
                memcpy(loop, queue, n * sizeof(int));
            }
        }
    if (largest < 1350)
        return 0;
    ribbon.n = 0;
    for (int i = 0; i <= len; i++) {
        int x = 0, y = 0;
        for (int j = -4; j <= 4; j++) {
            int p = loop[(i + j + len) % len];
            x += p % w;
            y += p / w;
        }
        if (!sample(x / 9. - .5, y / 9. - .5))
            return 0;
    }
    // Erase tiny loops produced when a tight corner rounds onto itself.
    memset(index_at, 0, sizeof index_at);
    int n = 0;
    for (int i = 0; i < ribbon.n - 1; i++) {
        Point p = ribbon.p[i];
        int k = p.y * w + p.x;
        if (index_at[k]) {
            while (n > index_at[k]) {
                Point t = ribbon.p[--n];
                index_at[t.y * w + t.x] = 0;
            }
        } else {
            ribbon.p[n++] = p;
            index_at[k] = n;
        }
    }
    ribbon.n = n;
    return n >= 120 && n <= CREATOR_OUTLINE_MAX && dist(ribbon.p[0], ribbon.p[n - 1]) == 1;
}
// Smooth only along the stroke. A branch, endpoint or nearby but
// unrelated feature must never be dragged into the average.
static Anchor stroke_point(const Grid *src, int i) {
    Anchor p = src->point[i];
    int mask = src->links[i], n = 0;
    for (int d = 0; d < 4; d++)
        n += !!(mask & (1 << d));
    if (n != 2)
        return p;
    float weight = 4;
    p.x *= weight;
    p.y *= weight;
    for (int d = 0; d < 4; d++)
        if (mask & (1 << d)) {
            int dir = d, k = i;
            for (int j = 3; j > 0; j--) {
                k += dx[dir] + dy[dir] * src->cols;
                if (k < 0 || k >= src->cols * src->rows || !src->ink[k])
                    break;
                p.x += j * src->point[k].x;
                p.y += j * src->point[k].y;
                weight += j;
                int next = src->links[k] & ~(1 << ((dir + 2) % 4));
                if (!next || (next & (next - 1)))
                    break;
                dir = next == 1 ? 0 : next == 2 ? 1 : next == 4 ? 2 : 3;
            }
        }
    return (Anchor){p.x / weight, p.y / weight};
}
static void artwork(CreatorArt *a, const Grid *src) {
    a->source_scale = (float)scale;
    a->source_offset = PAD + .5f - .5f * (float)scale;
    memset(near_rim, 0, sizeof near_rim);
    for (int i = 0; i < ribbon.n; i++) {
        Point p = ribbon.p[i];
        a->outline[a->outline_count++] = (Anchor){p.x + .5f, p.y + .5f};
        mark(near_rim, p.x, p.y, 3);
    }
    for (int i = 0; i < src->rows * src->cols; i++)
        if (src->ink[i]) {
            int x = i % src->cols, y = i / src->cols;
            if (near_rim[project(y) * w + project(x)])
                continue;
            for (int d = 1; d <= 2; d++) {
                if (!(src->links[i] & (1 << d)) && (src->links[i] || d == 2))
                    continue;
                int k = src->links[i] ? i + dx[d] + dy[d] * src->cols : i;
                if (k >= src->rows * src->cols || !src->ink[k])
                    continue;
                if (a->detail_count >= CREATOR_DETAIL_MAX)
                    return;
                Anchor p = stroke_point(src, i), q = stroke_point(src, k);
                int id = a->detail_count++;
                a->detail[id].a = (Anchor){PAD + .5f + (float)((p.x - .5) * scale),
                                           PAD + .5f + (float)((p.y - .5) * scale)};
                a->detail[id].b = (Anchor){PAD + .5f + (float)((q.x - .5) * scale),
                                           PAD + .5f + (float)((q.y - .5) * scale)};
            }
        }
}
static int interior(int pitch) {
    int ox = roll(pitch), oy = roll(pitch);
    animal_width = (w - 1 - ox) / pitch + 1;
    animal_height = (h - 1 - oy) / pitch + 1;
    for (int y = 0; y < animal_height; y++)
        for (int x = 0; x < animal_width; x++) {
            int i = (oy + pitch * y) * w + ox + pitch * x;
            animal_mask[y][x] = !inside[i] || wall[i] || feature[i];
        }
    return fill_interior(pitch, ox, oy);
}
// Measure empty cells between arrows, capped at nine, including exit elbows.
static int clearance(void) {
    memset(owner, 0, sizeof owner);
    int gap = SIDE;
    for (int i = 0; i < grid.count; i++) {
        Line *l = &grid.line[i];
        for (int j = 0; j < l->n; j++) {
            Point p = l->p[j];
            int r = gap < 9 ? gap : 9;
            for (int y = -r; y <= r; y++)
                for (int x = -r; x <= r; x++) {
                    if (p.y + y < 0 || p.y + y >= h || p.x + x < 0 || p.x + x >= w)
                        continue;
                    int id = owner[p.y + y][p.x + x];
                    if (id && id != i + 1) {
                        int g = (abs(x) > abs(y) ? abs(x) : abs(y)) - 1;
                        if (g < gap)
                            gap = g;
                    }
                }
            owner[p.y][p.x] = i + 1;
        }
    }
    return gap > 9 ? 9 : gap;
}
static void build_board(Board *b, const Grid *src, int rim, int gap) {
    Grid *g = &b->grid;
    g->rows = h;
    g->cols = w;
    g->scale = 1;
    b->count = best.count;
    int n = 0;
    for (int i = 0; i < best.count; i++) {
        Line *l = &best.line[i];
        Point p = l->p[0], q = l->p[1];
        int dir = p.x > q.x ? 1 : p.x < q.x ? 3 : p.y > q.y ? 2 : 0;
        b->arrow[i] = (Arrow){n, l->n, dir, (i / 3) % 3};
        for (int j = 0; j < l->n; j++) {
            p = l->p[j];
            int k = p.y * w + p.x;
            g->ink[k] = 1;
            g->point[k] = (Anchor){p.x + .5f, p.y + .5f};
            if (j) {
                q = l->p[j - 1];
                int d = p.x > q.x ? 1 : p.x < q.x ? 3 : p.y > q.y ? 2 : 0;
                g->links[b->path[n - 1]] |= 1 << d;
                g->links[k] |= 1 << ((d + 2) % 4);
            }
            b->path[n++] = k;
        }
    }
    artwork(&b->art, src);
    b->art.depth = best.depth;
    b->art.initial_moves = best.open;
    b->art.gap = gap;
    b->art.rim_arrows = rim;
    reset(b);
}
Result creator_generate_mixed(const Grid *src, uint32_t layout_seed, Board *out) {
    if (!src || !out || src == &out->grid || src->cols < 1 || src->rows < 1 || src->cols > SIDE ||
        src->rows > SIDE)
        return INVALID;
    if (src->rows < 5 || src->cols < 5)
        return EMPTY;
    raster(src);
    regions(1);
    if (!contour()) {
        regions(3);
        if (!contour())
            return EMPTY;
    }
    dilate(7);
    wildlife = 1;
    seed = layout_seed ^ 0xe4319b29u;
    // Spend more attempts on small areas, where a straight run and a long
    // chain are less likely to coexist. Retain a fully playable fallback.
    int high = INT_MIN, rim = 0, gap = 0;
    for (int t = 0; t < 320; t++) {
        if (t == 140 && high != INT_MIN && best.count >= 42 && best.depth >= 28 && best.open == 3 &&
            high >= 10000)
            break;
        grid.count = 0;
        grid.w = w;
        grid.h = h;
        memset(owner, 0, sizeof owner);
        // If the perimeter cannot be divided safely, keep it as pen work.
        if (t < 300 && !split(79 + roll(17), 1))
            continue;
        if (t == 300 && high != INT_MIN)
            break;
        int border = grid.count;
        opening_goal = t % 4 == 0 ? 2 : 3;
        if (!interior(7 + roll(2)) || grid.count <= border || grid.count < 4 || !orient(1) ||
            grid.open < 2 || !separated_tips(1))
            continue;
        int straights = distinct_paths();
        // Prefer layouts containing at least one completely straight arrow.
        int score =
            grid.count * 11 + grid.depth * 18 - abs(grid.open - 3) * 48 + (straights >= 2 ? 20 : 0);
        if (straights)
            score += 10000;
        if (score <= high)
            continue;
        int space = clearance();
        if (space < 4)
            continue;
        high = score;
        best = grid;
        rim = border;
        gap = space;
    }
    if (high == INT_MIN)
        return EMPTY;
    Board *b = calloc(1, sizeof *b);
    if (!b)
        return MEMORY;
    build_board(b, src, rim, gap);
    for (int i = 0; i < b->count; i++)
        if (!take(b, i)) {
            free(b);
            return REPLAY;
        }
    reset(b);
    memcpy(out, b, sizeof *b);
    free(b);
    return OK;
}
