// Open strokes cannot always contain a maze. Try a different split or
// reverse a free tail before accepting them as a two-choice starter.
static Result strokes(const Grid *src, unsigned seed, Board *b, CreatorSpacing *spacing) {
    static const unsigned caps[] = {0, 32, 16, 8, 4, 2};
    for (int attempt = 0; attempt < 6; attempt++) {
        CreatorLayoutStats stats;
        Result r = creator_generate_spaced(src, seed + attempt, caps[attempt], CREATOR_AUTO_GAP, b,
                                           &stats, spacing);
        if (r != OK)
            return r;
        if (stats.initial_moves >= 2)
            return OK;
        if (b->count > GAME_MAX_ARROWS)
            return TOO_DENSE;
        for (int id = b->count - 1; id > 0; id--) {
            Arrow *a = &b->arrow[id];
            int *path = b->path + a->start;
            int old = a->dir;
            if (a->len == 1) {
                for (int d = 0; d < 4; d++) {
                    a->dir = d;
                    if (blocker(b, id) == -1)
                        return OK;
                }
            } else {
                for (int flip = 0; flip < 2; flip++) {
                    for (int i = 0, j = a->len - 1; i < j; i++, j--) {
                        int t = path[i];
                        path[i] = path[j];
                        path[j] = t;
                    }
                    int d = path[0] - path[1];
                    a->dir = d == -src->cols ? 0 : d == src->cols ? 2 : d == 1 ? 1 : 3;
                    if (!flip && blocker(b, id) == -1)
                        return OK;
                }
            }
            a->dir = old;
        }
    }
    return EMPTY;
}
