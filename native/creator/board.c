#include "creator.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
static int next(const Grid *g, int i, int d) {
    int c = g->cols;
    if (d == 0)
        return i >= c ? i - c : -1;
    if (d == 1)
        return i % c + 1 < c ? i + 1 : -1;
    if (d == 2)
        return i + c < c * g->rows ? i + c : -1;
    return i % c ? i - 1 : -1;
}
void reset(Board *b) {
    b->left = b->count;
    b->last = -1;
    b->streak = b->score = b->combos = 0;
    for (int i = 0; i < b->grid.rows * b->grid.cols; i++)
        b->owner[i] = -1;
    for (int id = 0; id < b->count; id++) {
        Arrow a = b->arrow[id];
        for (int k = 0; k < a.len; k++)
            b->owner[b->path[a.start + k]] = id;
    }
}
int blocker(const Board *b, int id) {
    if (!b || id < 0 || id >= b->count)
        return -2;
    Arrow a = b->arrow[id];
    int i = b->path[a.start], t = 0;
    if (b->owner[i] != id)
        return -2;
    while ((i = next(&b->grid, i, a.dir)) >= 0) {
        t++;
        int hit = b->owner[i];
        if (hit >= 0 && hit != id)
            return hit;
        if (hit == id)
            for (int k = 0; k < a.len - t; k++)
                if (b->path[a.start + k] == i)
                    return id;
    }
    return -1;
}
int take(Board *b, int id) {
    if (blocker(b, id) != -1)
        return 0;
    Arrow a = b->arrow[id];
    for (int k = 0; k < a.len; k++)
        b->owner[b->path[a.start + k]] = -1;
    b->left--;
    b->score += 10;
    b->streak = b->last == a.animal ? b->streak + 1 : 1;
    b->last = a.animal;
    if (b->streak == 3) {
        b->last = -1;
        b->streak = 0;
        b->combos++;
        b->score += 30;
    }
    return 1;
}
#define PATH_CAP 64
#define MAX_ARROWS 2000
static uint32_t random_word(uint32_t *s) {
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *s = x;
}
static int grow(Board *b, int cell, int d, int *out, int limit) {
    int n = 0;
    while (n < limit) {
        out[n++] = cell;
        b->owner[cell] = 0;
        int best = -1;
        for (int z = 0; z < (n == 1 ? 1 : 4); z++) {
            int dir = (d + z) % 4;
            if (!(b->grid.links[cell] & (1 << dir)))
                continue;
            int j = next(&b->grid, cell, dir);
            if (j >= 0 && b->owner[j] == 1) {
                best = j;
                d = dir;
                break;
            }
        }
        if (best < 0)
            break;
        cell = best;
    }
    for (int k = 0; k < n; k++)
        b->owner[out[k]] = 1;
    return n;
}
/* Reserve a halo only after claiming the entire path, so a stroke's own
   bends stay connected. Never erase an already selected cell. */
static int reserve_halo(Board *b, int i, int gap) {
    int c = b->grid.cols, x = i % c, y = i / c, erased = 0;
    for (int row = y - gap; row <= y + gap; row++) {
        if (row < 0 || row >= b->grid.rows)
            continue;
        for (int col = x - gap; col <= x + gap; col++) {
            if (col < 0 || col >= c)
                continue;
            int j = row * c + col;
            if (!b->owner[j])
                continue;
            b->owner[j] = 0;
            edit(&b->grid, j, 0);
            erased++;
        }
    }
    return erased;
}
/* Monotone frontiers. At each step any frontier head can leave with
   every unassigned cell occupied. The construction order is a witness. */
static Result construct(const Grid *g, Board *b, uint32_t seed, unsigned cap,
                        int gap, CreatorSpacing *report) {
    if (!g || !b || g->rows < 1 || g->cols < 1 || g->rows > SIDE ||
        g->cols > SIDE)
        return INVALID;
    int c = g->cols, r = g->rows, total = 0, used = 0, edges[4 * SIDE],
        dir[4 * SIDE], m = 0;
    int ceiling = cap ? (int)cap : 12 + (c > r ? c : r) / 6;
    for (int i = 0; i < c * r; i++) {
        b->owner[i] = !!g->ink[i];
        total += b->owner[i];
        if (g->ink[i] && !(fabs(g->point[i].x - (i % c + .5)) <= .501 &&
                           fabs(g->point[i].y - (i / c + .5)) <= .501))
            return INVALID;
    }
    if (!total)
        return EMPTY;
    if (total > 24000)
        return TOO_DENSE;
    b->count = 0;
    b->grid = *g;
    for (int x = 0; x < c; x++) {
        edges[m] = x;
        dir[m++] = 0;
        edges[m] = (r - 1) * c + x;
        dir[m++] = 2;
    }
    for (int y = 0; y < r; y++) {
        edges[m] = y * c;
        dir[m++] = 3;
        edges[m] = y * c + c - 1;
        dir[m++] = 1;
    }
    /* Permute the frontier so tie breaks vary without changing ink links. */
    if (seed)
        for (int k = m - 1; k > 0; k--) {
            int j = (int)(random_word(&seed) % (unsigned)(k + 1));
            int t = edges[j];
            edges[j] = edges[k];
            edges[k] = t;
            t = dir[j];
            dir[j] = dir[k];
            dir[k] = t;
        }
    report->source_cells = total;
    while (used < total) {
        if (b->count >= MAX_ARROWS)
            return TOO_DENSE;
        int limit = ceiling;
        if (seed)
            limit -= (int)(random_word(&seed) % (unsigned)(1 + ceiling / 4));
        int best[PATH_CAP], candidate[PATH_CAP], n = 0, d = 0;
        for (int z = 0; z < m; z++) {
            int k = (z + b->count * 37) % m, in = (dir[k] + 2) % 4;
            while (edges[k] >= 0 && !b->owner[edges[k]])
                edges[k] = next(g, edges[k], in);
            if (edges[k] < 0)
                continue;
            int len = grow(b, edges[k], in, candidate, limit);
            if (len > n) {
                memcpy(best, candidate, len * sizeof(int));
                n = len;
                d = dir[k];
            }
            if (n == limit)
                break;
        }
        if (!n)
            return REPLAY;
        int id = b->count++;
        b->arrow[id] = (Arrow){used, n, d, id / 3 % 3};
        for (int k = 0; k < n; k++) {
            b->path[used++] = best[k];
            b->owner[best[k]] = 0;
        }
        if (gap)
            for (int k = 0; k < n; k++)
                total -= reserve_halo(b, best[k], gap);
    }
    report->retained_cells = used;
    reset(b);
    for (int i = 0; i < b->count; i++)
        if (!take(b, i))
            return REPLAY;
    reset(b);
    return OK;
}
Result generate(const Grid *g, Board *b) {
    return creator_generate_layout(g, 0, 0, b, NULL);
}
/* Every other piece on a head's exit ray must leave first. The replay
   already established that every such piece has a smaller index. */
static CreatorLayoutStats measure(const Board *b) {
    int depth[MAX_ARROWS] = {0};
    CreatorLayoutStats r = {0};
    r.arrows = b->count;
    for (int id = 0; id < b->count; id++) {
        Arrow a = b->arrow[id];
        int i = b->path[a.start];
        r.singletons += a.len == 1;
        depth[id] = 1;
        while ((i = next(&b->grid, i, a.dir)) >= 0) {
            int j = b->owner[i];
            if (j >= 0 && j < id && depth[j] + 1 > depth[id])
                depth[id] = depth[j] + 1;
        }
        r.initial_moves += depth[id] == 1;
        if (depth[id] > r.chain_length)
            r.chain_length = depth[id];
    }
    return r;
}
Result creator_generate_layout(const Grid *g, uint32_t seed, unsigned cap,
                               Board *b, CreatorLayoutStats *stats) {
    return creator_generate_spaced(g, seed, cap, CREATOR_AUTO_GAP, b, stats,
                                   NULL);
}
/* Protect small details independently of total coverage. Traverse links
   in the original grid, not the gaps already opened in the draft. */
typedef struct {
    uint8_t seen[CELLS];
    int queue[CELLS];
} Walk;
static int preserves_components(const Grid *g, const Grid *draft, Walk *w) {
    memset(w->seen, 0, sizeof(w->seen));
    for (int i = 0; i < g->cols * g->rows; i++) {
        if (!g->ink[i] || w->seen[i])
            continue;
        int n = 1, kept = 0;
        w->queue[0] = i;
        w->seen[i] = 1;
        for (int k = 0; k < n; k++) {
            int j = w->queue[k];
            kept += !!draft->ink[j];
            for (int d = 0; d < 4; d++) {
                if (!(g->links[j] & (1 << d)))
                    continue;
                int v = next(g, j, d);
                if (v < 0 || w->seen[v] || !g->ink[v])
                    continue;
                w->seen[v] = 1;
                w->queue[n++] = v;
            }
        }
        if (kept * 3 < n * 2)
            return 0;
    }
    return 1;
}
Result creator_generate_spaced(const Grid *g, uint32_t seed, unsigned cap,
                               int gap, Board *b, CreatorLayoutStats *stats,
                               CreatorSpacing *spacing) {
    if (!g || !b || g == &b->grid || cap == 1 || cap > PATH_CAP ||
        gap < CREATOR_AUTO_GAP || gap > 4 || g->cols < 1 || g->rows < 1 ||
        g->rows > SIDE || g->cols > SIDE)
        return INVALID;
    if (gap == CREATOR_AUTO_GAP) {
        int side = g->cols > g->rows ? g->cols : g->rows;
        gap = (side + 63) / 64;
    }
    Board *trial = calloc(1, sizeof(*trial));
    Walk *walk = gap ? malloc(sizeof(*walk)) : NULL;
    if (!trial || (gap && !walk)) {
        free(trial);
        free(walk);
        return MEMORY;
    }
    CreatorSpacing rep = {0};
    rep.target_gap = gap;
    Result r;
    for (;; gap--) {
        rep.applied_gap = gap;
        r = construct(g, trial, seed, cap, gap, &rep);
        if (!gap || (r != OK && r != TOO_DENSE))
            break;
        if (r == OK && rep.retained_cells * 5 >= rep.source_cells * 4 &&
            preserves_components(g, &trial->grid, walk))
            break;
        memset(trial, 0, sizeof(*trial));
    }
    free(walk);
    if (r == OK) {
        if (spacing)
            *spacing = rep;
        if (stats)
            *stats = measure(trial);
        memcpy(b, trial, sizeof(*trial));
    }
    free(trial);
    return r;
}
static void decimal(FILE *f, float value) {
    int u = (int)lroundf(fmaxf(0, value) * 10000);
    fprintf(f, "%d.%04d", u / 10000, u % 10000);
}
int export_draft(FILE *f, const Board *b) {
    const char *dir[] = {"up", "right", "down", "left"},
               *animal[] = {"cat", "rabbit", "fox"};
    if (!b || !f || !b->count)
        return 0;
    int c = b->grid.cols;
    fprintf(f,
            "{\"board\":{\"id\":\"creator-draft\",\"version\":%d,"
            "\"rulesVersion\":2,\"rows\":%d,\"columns\":%d,\"tiles\":[\n",
            b->art.outline_count ? CREATOR_MIXED_VERSION : 1, b->grid.rows, c);
    for (int id = 0; id < b->count; id++) {
        Arrow a = b->arrow[id];
        int head = b->path[a.start];
        fprintf(f,
                "%s{\"id\":\"arrow-%d\",\"row\":%d,\"col\":%d,\"direction\":\"%"
                "s\",\"animal\":\"%s\",\"cells\":[",
                id ? "," : "", id + 1, head / c, head % c, dir[a.dir],
                animal[a.animal]);
        for (int k = 0; k < a.len; k++) {
            int i = b->path[a.start + k];
            fprintf(f, "%s[%d,%d]", k ? "," : "", i / c, i % c);
        }
        fprintf(f, "],\"curve\":[");
        for (int k = 0; k < a.len; k++) {
            Anchor p = b->grid.point[b->path[a.start + k]];
            fprintf(f, "%s[", k ? "," : "");
            decimal(f, p.y);
            fputc(',', f);
            decimal(f, p.x);
            fputc(']', f);
        }
        fputs(!b->art.outline_count || id + 1 < b->count ? "]}\n" : "]}", f);
    }
    fputc(']', f);
    if (b->art.outline_count) {
        const CreatorArt *art = &b->art;
        fprintf(f, ",\"artwork\":{\"rimArrows\":%d,\"outline\":[", art->rim_arrows);
        for (int i = 0; i < art->outline_count; i++) {
            fprintf(f, "%s[", i ? "," : "");
            decimal(f, art->outline[i].y);
            fputc(',', f);
            decimal(f, art->outline[i].x);
            fputc(']', f);
        }
        fprintf(f, "],\"detail\":[");
        for (int i = 0; i < art->detail_count; i++) {
            fprintf(f, "%s[", i ? "," : "");
            decimal(f, art->detail[i].a.y);
            fputc(',', f);
            decimal(f, art->detail[i].a.x);
            fputc(',', f);
            decimal(f, art->detail[i].b.y);
            fputc(',', f);
            decimal(f, art->detail[i].b.x);
            fputc(']', f);
        }
        fprintf(f, "]}");
    }
    fprintf(f, "},\"clearOrder\":[");
    for (int i = 0; i < b->count; i++)
        fprintf(f, "%s\"arrow-%d\"", i ? "," : "", i + 1);
    fprintf(f, "]}\n");
    return !ferror(f);
}
