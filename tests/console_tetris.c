// Build from the repository root with cc -std=gnu11 -IInclude/Linux tests/console_tetris.c
#define main tetris_main
#include "../Game/Console/俄罗斯方块/俄罗斯方块-QAIU-v1.5.5.c"
#undef main
#include <assert.h>

static TETRIS piece(int type)
{
	TETRIS p;
	do { p = GetTetris(); } while (p.type != type);
	return p;
}

static void setup(void)
{
	memset(board, 0, sizeof(board));
	memset(t_sum, 0, sizeof(t_sum));
	memset(line_sum, 0, sizeof(line_sum));
	for (int i = 0; i < 8; ++i)
		tet[i] = piece(2);
	score = lv = lv0 = 0;
	t = T0;
	filename = "/dev/null";
}

static void preview_must_not_ground_current_piece(void)
{
	setup();
	translate(&tet[0], 0, 18); // O at the bottom
	tet[1] = piece(4);         // S spawns next
	tet[2] = piece(1);         // I extends farther right
	for (int y = 3; y < H; ++y)
		board[y][12] = 4;
	assert(lock_and_spawn());
	assert(tet[0].type == 4 && fits(&tet[0], 0, 1));
	assert(!fits(&tet[1], 0, 1));
	assert(step_delay() == t && t_sum[7] == 1);
	initmap();
	assert(board[2][9] == 0);
}

static void hard_drop_leaves_one_locked_piece(void)
{
	setup();
	translate(&tet[0], 0, 18);
	tet[1] = piece(4);
	settle();
	assert(t_sum[7] == 1 && t_sum[2] == 1);
	assert(tet[0].type == 4 && fits(&tet[0], 0, 1));
	int occupied = 0;
	for (int y = 1; y < H; ++y)
		for (int x = W0 + 1; x < W; ++x)
			occupied += board[y][x] != 0;
	assert(occupied == 4);
}

static void clear_before_spawn(void)
{
	setup();
	tet[0] = piece(1);
	for (int x = W0 + 1; x < W; ++x)
		if (x < 9 || x > 12) board[2][x] = 4;
	board[3][11] = 4;
	assert(lock_and_spawn());
	assert(line_sum[4] == 1 && board[2][11] == 0);
	assert(step_delay() == LOCK_DELAY);
}

static void occupied_spawn_cell_ends_game(void)
{
	setup();
	translate(&tet[0], 0, 18);
	board[1][11] = 4;
	assert(!lock_and_spawn());
	assert(board[2][8] == 0 && board[2][9] == 0);
}

int main(void)
{
	srand(1);
	preview_must_not_ground_current_piece();
	hard_drop_leaves_one_locked_piece();
	clear_before_spawn();
	occupied_spawn_cell_ends_game();
	return 0;
}
