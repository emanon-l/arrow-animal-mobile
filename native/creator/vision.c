#include "creator.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Guo-Hall two subiterations, simultaneous deletion within each pass.
   Visit only foreground pixels after the initial threshold. */
static int thin(uint8_t *p, int s, int *live, int n) {
    for (int iter = 0; iter < 160; iter++) {
        int old = n;
        for (int phase = 0; phase < 2; phase++) {
            for (int k = 0; k < n; k++) {
                int i = live[k], a = !!p[i - s], b = !!p[i - s + 1],
                    c = !!p[i + 1], d = !!p[i + s + 1], e = !!p[i + s],
                    f = !!p[i + s - 1], g = !!p[i - 1], h = !!p[i - s - 1];
                int cross = (!a && (b || c)) + (!c && (d || e)) +
                            (!e && (f || g)) + (!g && (h || a));
                int l = (h || a) + (b || c) + (d || e) + (f || g),
                    r = (a || b) + (c || d) + (e || f) + (g || h);
                int t = l < r ? l : r, keep = phase ? ((a || b || !d) && c)
                                                    : ((e || f || !h) && g);
                if (cross == 1 && t >= 2 && t <= 3 && !keep)
                    p[i] = 2;
            }
            int j = 0;
            for (int k = 0; k < n; k++) {
                int i = live[k];
                if (p[i] == 2)
                    p[i] = 0;
                else
                    live[j++] = i;
            }
            n = j;
        }
        if (old == n)
            return n;
    }
    return -1;
}
static int map(const Grid *g, int x, int y, Anchor *q) {
    double u = (x - g->left + .5) * g->scale, v = (y - g->top + .5) * g->scale;
    *q = (Anchor){(float)u, (float)v};
    return (int)v * g->cols + (int)u;
}
static void connect(Grid *g, int i, int j) {
    if (i == j)
        return;
    int d = i / g->cols == j / g->cols ? (j > i ? 1 : 3) : (j > i ? 2 : 0);
    g->links[i] |= 1 << d;
    g->links[j] |= 1 << ((d + 2) % 4);
}
void edit(Grid *g, int i, int on) {
    if (!g || g->cols <= 0 || g->cols > SIDE || g->rows <= 0 ||
        g->rows > SIDE || i < 0 || i >= g->rows * g->cols ||
        !!on == !!g->ink[i])
        return;
    int c = g->cols,
        j[4] = {i - c, i % c == c - 1 ? -1 : i + 1, i + c, i % c ? i - 1 : -1};
    g->ink[i] = !!on;
    g->links[i] = 0;
    g->point[i] = (Anchor){i % c + .5f, i / c + .5f};
    for (int d = 0; d < 4; d++)
        if (j[d] >= 0 && j[d] < c * g->rows && g->ink[j[d]]) {
            if (on)
                connect(g, i, j[d]);
            else
                g->links[j[d]] &= ~(1 << ((d + 2) % 4));
        }
}
static void project(Grid *g, int a, int b, int len, int detail) {
    g->scale = (double)detail / len;
    g->cols = (a * detail + len - 1) / len;
    g->rows = (b * detail + len - 1) / len;
}
/* Flood within each projected cell. A connected curve can itself double
   back into the same cell; a global component count would miss that.
   Reuse the integral-image buffer after thresholding as a work queue. */
static int extra_fragments(const Grid *g, uint8_t *p, int s, const int *live,
                           int n, uint32_t *queue, int *seen) {
    int offsets[8] = {-s - 1, -s, -s + 1, -1, 1, s - 1, s, s + 1};
    int extra = 0;
    for (int k = 0; k < n; k++) {
        int i = live[k];
        if (p[i] != 1)
            continue;
        Anchor tmp;
        int cell = map(g, i % s - 1, i / s - 1, &tmp);
        if (seen[cell])
            extra++;
        seen[cell] = 1;
        int end = 1;
        queue[0] = i;
        p[i] = 2;
        for (int j = 0; j < end; j++)
            for (int d = 0; d < 8; d++) {
                int v = (int)queue[j] + offsets[d];
                if (p[v] == 1 && map(g, v % s - 1, v / s - 1, &tmp) == cell) {
                    p[v] = 2;
                    queue[end++] = v;
                }
            }
    }
    for (int k = 0; k < n; k++)
        p[live[k]] = 1;
    memset(seen, 0, CELLS * sizeof(*seen));
    return extra;
}
static Result recognize_impl(const uint8_t *gray, int w, int h, int detail,
                             int contrast, Grid *g, CreatorPrecision *report) {
    if (!gray || !g || w < 1 || h < 1 || w > 4096 || h > 4096 ||
        w * h > 8000000 || detail < 8 || detail > SIDE || contrast < 1 ||
        contrast > 80)
        return INVALID;
    int s = w + 2, size = s * (h + 2), n = 0;
    uint8_t *p = calloc(size, 1);
    uint32_t *sum = calloc(size, sizeof(*sum));
    int *live = malloc((size_t)w * h * sizeof(int)),
        *cnt = calloc(CELLS, sizeof(int));
    Result result = MEMORY;
    if (!p || !sum || !live || !cnt)
        goto end;
    for (int y = 1; y <= h; y++) {
        uint32_t row = 0;
        for (int x = 1; x <= w; x++) {
            row += gray[(y - 1) * w + x - 1];
            sum[y * s + x] = sum[(y - 1) * s + x] + row;
        }
    }
    int radius = 16 + (w > h ? w : h) / 64;
    for (int y = 1; y <= h; y++)
        for (int x = 1; x <= w; x++) {
            int l = x > radius ? x - radius - 1 : 0,
                r = x + radius < w ? x + radius : w,
                t = y > radius ? y - radius - 1 : 0,
                b = y + radius < h ? y + radius : h;
            int mean = (int)((sum[b * s + r] - sum[t * s + r] - sum[b * s + l] +
                              sum[t * s + l]) /
                             ((b - t) * (r - l)));
            int v = gray[(y - 1) * w + x - 1];
            if (v < 48 || v + contrast <= mean) {
                p[y * s + x] = 1;
                live[n++] = y * s + x;
            }
        }
    if (n > w * h * .65) {
        result = TOO_DENSE;
        goto end;
    }
    n = thin(p, s, live, n);
    if (n <= 0) {
        result = n ? TOO_DENSE : EMPTY;
        goto end;
    }
    memset(g, 0, sizeof(*g));
    int L = w, T = h, R = 0, B = 0;
    for (int k = 0; k < n; k++) {
        int x = live[k] % s - 1, y = live[k] / s - 1;
        if (x < L)
            L = x;
        if (y < T)
            T = y;
        if (x > R)
            R = x;
        if (y > B)
            B = y;
    }
    int a = R - L + 1, b = B - T + 1, len = a > b ? a : b;
    if (detail > len)
        detail = len;
    g->left = L;
    g->top = T;
    project(g, a, b, len, detail);
    if (report) {
        int loss = extra_fragments(g, p, s, live, n, sum, cnt);
        *report = (CreatorPrecision){loss, loss, detail};
        int cap = len < SIDE ? len : SIDE;
        while (report->remaining_fragments && detail < cap) {
            detail = detail * 2 < cap ? detail * 2 : cap;
            project(g, a, b, len, detail);
            loss = extra_fragments(g, p, s, live, n, sum, cnt);
            if (loss < report->remaining_fragments) {
                report->remaining_fragments = loss;
                report->selected_detail = detail;
            }
        }
        project(g, a, b, len, report->selected_detail);
    }
    for (int k = 0; k < n; k++) {
        Anchor q;
        int i = map(g, live[k] % s - 1, live[k] / s - 1, &q);
        g->ink[i] = 1;
        cnt[i]++;
        g->point[i].x += q.x;
        g->point[i].y += q.y;
    }
    for (int i = 0; i < g->rows * g->cols; i++)
        if (cnt[i]) {
            g->point[i].x /= cnt[i];
            g->point[i].y /= cnt[i];
        }
    /* Only join cells where source pixels actually touch. 4-axis game
       paths need one intermediate cell for diagonal boundary crossings. */
    int off[4] = {1, s, s + 1, s - 1};
    for (int k = 0; k < n; k++)
        for (int d = 0; d < 4; d++) {
            int h0 = live[k], h1 = h0 + off[d];
            if (!p[h1])
                continue;
            if (d >= 2 && (p[h0 + s] || p[h1 - s]))
                continue;
            Anchor u, v;
            int c = g->cols, i = map(g, h0 % s - 1, h0 / s - 1, &u),
                j = map(g, h1 % s - 1, h1 / s - 1, &v);
            if (i % c != j % c && i / c != j / c) {
                int mx = i / c * c + j % c, my = j / c * c + i % c;
                double tx = (fmax(i % c, j % c) - u.x) / (v.x - u.x),
                       ty = (j / c - u.y) / (v.y - u.y);
                int m = tx <= ty ? mx : my;
                if (!g->ink[m]) {
                    float t0 = (float)((tx + ty) / 2);
                    g->point[m] = (Anchor){u.x + t0 * (v.x - u.x),
                                           u.y + t0 * (v.y - u.y)};
                    g->ink[m] = 1;
                }
                connect(g, i, m);
                connect(g, m, j);
            } else
                connect(g, i, j);
        }
    result = OK;
end:
    free(p);
    free(sum);
    free(live);
    free(cnt);
    return result;
}
Result recognize(const uint8_t *gray, int w, int h, int detail, int contrast,
                 Grid *g) {
    return recognize_impl(gray, w, h, detail, contrast, g, NULL);
}
Result creator_recognize_adaptive(const uint8_t *gray, int w, int h, int detail,
                                  int contrast, Grid *g,
                                  CreatorPrecision *report) {
    CreatorPrecision local;
    return recognize_impl(gray, w, h, detail, contrast, g,
                          report ? report : &local);
}
