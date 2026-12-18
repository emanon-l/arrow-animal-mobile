#ifndef ARROW_GAME_API_H
#define ARROW_GAME_API_H
#include <stddef.h>
#include <stdint.h>

#define GAME_MAX_ROWS 512
#define GAME_MAX_COLUMNS 512
#define GAME_MAX_ARROWS 256
#define GAME_MAX_CELLS_PER_ARROW 256
#define GAME_MAX_CELLS 16384
#define GAME_MAX_ROOMS 32
#define GAME_MAX_PLAYERS 2
#define GAME_ACTION_CACHE 128
#define GAME_EVENT_LOG 512
#define GAME_ID_SIZE 40
#define GAME_ANIMAL_SIZE 24

typedef enum { GAME_RACE = 1, GAME_COOP = 2 } GameMode;
typedef enum { ROOM_WAITING, ROOM_COUNTDOWN, ROOM_PLAYING, ROOM_FINISHED } RoomStatus;
typedef enum { MOVE_REMOVED, MOVE_BLOCKED, MOVE_IGNORED, MOVE_DUPLICATE, MOVE_INVALID } MoveResult;

typedef struct { char id[GAME_ID_SIZE], animal[GAME_ANIMAL_SIZE]; int row, col, direction, active; int cell_start, cell_count; } GameTile;
typedef struct { int rows, columns, version, rules_version, count; int cell_count; GameTile tiles[GAME_MAX_ARROWS]; int16_t cell_row[GAME_MAX_CELLS], cell_col[GAME_MAX_CELLS]; } GameBoard;
typedef struct { int score, removed, combos, streak, last_animal, misses, cleared, removed_by[GAME_MAX_PLAYERS]; int64_t cleared_at_ms; } GameProgress;
typedef struct { char action_id[GAME_ID_SIZE]; uint64_t sequence; MoveResult result; int score, blocker; } GameActionReceipt;
typedef struct { uint64_t sequence; int64_t elapsed_ms; int player_index; char action_id[GAME_ID_SIZE], tile_id[GAME_ID_SIZE]; MoveResult result; int score, blocker; } GameEvent;
typedef struct {
    char id[GAME_ID_SIZE], level_id[GAME_ID_SIZE], player[GAME_MAX_PLAYERS][GAME_ID_SIZE];
    int player_count, ready[GAME_MAX_PLAYERS], mode, status, level_version, winner_index;
    uint64_t sequence; int64_t started_at_ms, deadline_at_ms;
    GameBoard board[GAME_MAX_PLAYERS]; GameProgress progress[GAME_MAX_PLAYERS];
    GameActionReceipt receipts[GAME_MAX_PLAYERS][GAME_ACTION_CACHE];
    size_t receipt_count[GAME_MAX_PLAYERS];
    GameEvent events[GAME_EVENT_LOG]; size_t event_count;
    int disconnected[GAME_MAX_PLAYERS]; int64_t disconnected_at_ms[GAME_MAX_PLAYERS];
} GameRoom;
typedef struct { GameRoom rooms[GAME_MAX_ROOMS]; size_t count; } GameService;

void game_service_init(GameService *service);
int game_level_load_file(const char *path, GameBoard *out);
int game_level_load_json(const char *json, GameBoard *out);
int game_room_create(GameService *service, const char *room_id, const char *level_id,
                     const GameBoard *board, const char *host, GameMode mode, GameRoom **out);
int game_room_join(GameRoom *room, const char *player_id, int player_index);
int game_room_ready(GameRoom *room, int player_index, int ready, int64_t now_ms, int countdown_ms, int duration_ms);
int game_room_disconnect(GameRoom *room, int player_index, int64_t now_ms);
int game_room_reconnect(GameRoom *room, int player_index);
int game_room_leave(GameRoom *room, int player_index, int64_t now_ms);
size_t game_room_events_since(const GameRoom *room, uint64_t sequence, GameEvent *out, size_t capacity);
MoveResult game_room_move(GameRoom *room, int player_index, const char *action_id,
                          uint64_t expected_sequence, const char *tile_id, int64_t now_ms,
                          GameActionReceipt *receipt);
void game_room_expire(GameRoom *room, int64_t now_ms);
int game_room_snapshot_json(const GameRoom *room, char *buffer, size_t capacity);
int game_room_result_json(const GameRoom *room, char *buffer, size_t capacity);
/* Versioned, fixed-layout snapshot for trusted local persistence. Restore validates bounds and invariants. */
size_t game_room_snapshot_size(void);
int game_room_save(const GameRoom *room, const char *path);
int game_room_restore(GameRoom *room, const char *path);

#endif
