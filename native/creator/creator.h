#ifndef ARROW_CREATOR_H
#define ARROW_CREATOR_H
#include <stdio.h>
#include <stdint.h>
#define SIDE 256
#define CELLS (SIDE * SIDE)
typedef struct {
    float x, y;
} Anchor;
/* cell index = row * cols + col. links bits clockwise from up. */
typedef struct {
    int rows, cols, left, top;
    double scale;
    uint8_t ink[CELLS], links[CELLS];
    Anchor point[CELLS];
} Grid;
typedef struct {
    int start, len, dir, animal;
} Arrow;
// Secondary ink is decoration, not collision geometry. Coordinates are in board cells.
#define CREATOR_MIXED_VERSION 5
#define CREATOR_OUTLINE_MAX 4096
#define CREATOR_DETAIL_MAX 8192
typedef struct {
    int outline_count, detail_count, gap, initial_moves, depth, rim_arrows;
    float source_offset, source_scale;
    Anchor outline[CREATOR_OUTLINE_MAX];
    struct { Anchor a, b; } detail[CREATOR_DETAIL_MAX];
} CreatorArt;
typedef struct {
    CreatorArt art;
    Grid grid;
    int count, path[CELLS];
    Arrow arrow[CELLS];
    int owner[CELLS], left, score, streak, last, combos;
} Board;
typedef enum { OK, INVALID, EMPTY, MEMORY, TOO_DENSE, REPLAY } Result;
/* Caller allocates Grid/Board on heap. Input grayscale packed, white=255.
   Use outputs only on OK. Board must not alias input grid. */
Result recognize(const uint8_t *gray, int w, int h, int detail, int contrast,
                 Grid *g);
void edit(Grid *g, int cell, int on);
/* Default layout, automatic spacing. */
Result generate(const Grid *g, Board *b);
typedef struct {
    int initial_fragments, remaining_fragments, selected_detail;
} CreatorPrecision;
/* Optional adaptive projection. Count extra 8-connected fragments sharing
   a cell on the thinned image, before inserting diagonal bridges. Try
   doubling detail up to SIDE. Report may be NULL. */
Result creator_recognize_adaptive(const uint8_t *gray, int w, int h, int detail,
                                  int contrast, Grid *g,
                                  CreatorPrecision *report);
typedef struct {
    int arrows, singletons, initial_moves, chain_length;
} CreatorLayoutStats;
/* Automatic spacing. cap=0 uses the default length limit,
   otherwise 2..64 cells. Stats may be NULL. On failure b and stats are
   unchanged. g must be a separate recognized/edited grid. */
Result creator_generate_layout(const Grid *g, uint32_t seed, unsigned cap,
                               Board *b, CreatorLayoutStats *stats);
#define CREATOR_AUTO_GAP (-1)
typedef struct {
    int target_gap, applied_gap, source_cells, retained_cells;
} CreatorSpacing;
/* gap: -1 automatic, 0 exact previous layout, 1..4 preferred number of
   empty cells between different pieces (including diagonals). Smaller
   gaps may be used to preserve strokes. Both reports are optional.
   All outputs unchanged on failure. Keep the input grid for editing. */
Result creator_generate_spaced(const Grid *g, uint32_t seed, unsigned cap,
                               int gap, Board *b, CreatorLayoutStats *stats,
                               CreatorSpacing *spacing);
/* Build a playable outline and an interior maze. Uses a shared workspace:
   serialize mixed generation calls. EMPTY means the caller should try the
   stroke-only layout. The source and previous output are unchanged on failure. */
Result creator_generate_mixed(const Grid *source, uint32_t layout_seed, Board *out);
void reset(Board *b);
/* -2 inactive/invalid, -1 movable, otherwise blocking arrow index */
int blocker(const Board *b, int id);
int take(Board *b, int id);
int export_draft(FILE *fp, const Board *b);
#endif
