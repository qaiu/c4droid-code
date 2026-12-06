/*
 * 命令行经典俄罗斯方块v1.5.5.fixed
 * author: QAIU
 * date: 20170501
 * update: 20230907
 * 改进输出缓冲机制，解决闪屏问题，多线程优化
 */

#include <string.h>
#include <fcntl.h>
#include <conio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>

#define H 21
#define W 16
#define W0 5
#define T_SIZE 4
#define T0 800000
#define LOCK_DELAY 500000

typedef struct
{
	int x[4][4];
	int y[4][4];
	int type;
} TETRIS;
TETRIS tet[8] = { };			// 方块结构体

TETRIS GetTetris(void);
void initmap(void);
void drawmap(void);
static void refresh_map(void);
static void play(void);
void loading(void);
void gameover(void);
void game_exit(void);
TETRIS rotate(TETRIS piece, bool clockwise);

const char str0[3][7][16] = 
{ "经", "典", "俄", "罗", "斯", "方", "块", "##", "##", "##", "##", "##", "##", "##" };
char str[7][16] = { };

static int tetris_coord_x[7][2][4] = 
{	  						  // 方块横坐标
	{0, 2, 0, 0, 1, 2, 3, 0},	// T型方块
	{0, 0, 0, 0, 1, 2, 3, 4},	// I
	{0, 2, 3, 0, 0, 2, 3, 0},	// O
	{1, 2, 0, 0, 0, 2, 3, 0},	// Z
	{0, 2, 3, 0, 1, 2, 0, 0},	// S
	{1, 0, 0, 0, 1, 2, 3, 0},	// J
	{0, 0, 3, 0, 1, 2, 3, 0}	 // L

}, tetris_coord_y[7][4][4] = 
{				  		  	// 方块纵坐标
	{0, 1, 0, 0, 2, 2, 2, 0},	// T型方块
	{0, 0, 0, 0, 2, 2, 2, 2},	// I
	{0, 1, 1, 0, 0, 2, 2, 0},	// O
	{1, 1, 0, 0, 0, 2, 2, 0},	// Z
	{0, 1, 1, 0, 2, 2, 0, 0},	// S
	{1, 0, 0, 0, 2, 2, 2, 0},	// J
	{0, 0, 1, 0, 2, 2, 2, 0} 	// L
};

enum	// DIRECTION
{
	UP = '2',
	DOWN = '5',
	LEFT = '4',
	RIGHT = '6',
	PAUSE = '0',
	DIRECT = ' ',
};

int t_sum[8];			// 方块数统计
int line_sum[5] = { };	// 消行数统计

int score_top = 0;			// 最高分
int score = 0;			// 分数
static int board[H + 1][W + 1];  // 只保存已锁定的格子
static int map[H + 1][W + 1];    // 当前显示帧
int t = T0;			// 步时 (下落速度)
int lv = 0, lv0 = 0;	// 等级
int history[4] = { };	// 历史方块记录

const char *filename = "sample.dat";	// 分值记录文件
int main(void)
{
	setbuf(stdin, NULL);
	loading();
	play();
	return 0;
}

/* 设置级别 */
void setlv()
{
	printf("\e[5;20H\e[37m'5'键开始游戏\n");
	printf("\e[6;20H\e[37m'1'键设置级别\n");
	printf("\e[7;20H\e[37m'2'键设置样式\n");
	printf("\e[8;20H\e[37m'0'退出游戏\n");

	int k = getch();
	while (true)
	{
		if (k == '1')
		{
			clrscr();
			do
			{
				printf("请输入初始级别(0-16)\n ");
				scanf("%d", &lv0);
			}
			while (lv0 > 16 || lv0 < 0);
			break;
		}
		else if (k == '2')
		{
			int k;
			do
			{
				clrscr();
				printf
					("请选择方块填充字符:\n1.使用汉字 \e[37;40;5m经\e[0;41;37m典\e[42;37m俄\e[43;37m罗\e[43;34m斯\e[45;37m方\e[46;37m块\e[40;37m经\e[0;31m典\e[32m俄\e[33m罗\e[34m斯\e[35m方\e[36m块\n\e[0m2.只使用符号'#' 同时低帧降低闪屏");

				k = getch();
			}
			while (k > '2' || k < '1');
			memcpy(str, str0[k - '1'], sizeof(str));
			initmap();
			clrscr();
			drawmap();
			setlv();
			return;
		}
		else if (k == '5')
			break;
		else if (k == '0')
			game_exit();
		k = getch();
	}
	lv = lv0;
	t = lv > 15 ? T0 / (lv * 1.2) : T0 - lv * 50000;
	while (kbhit())
		getch();
}

/* 暂停帮助 */
void help()
{
	printf("\e[9;20H\e[43;30m+------------+\n");
	printf("\e[18;20H\e[43;30m+------------+\n");
	printf("\e[10;20H\e[43;30m|\e[47;31m'4'或'a'左移\e[0;43;30m|\e[0m\n");
	printf("\e[11;20H\e[43;30m|\e[47;31m'6'或'd'右移\e[0;43;30m|\e[0m\n");
	printf("\e[12;20H\e[43;30m|\e[47;31m'2'或'w'旋转\e[0;43;30m|\e[0m\n");
	printf("\e[13;20H\e[43;30m|\e[47;31m'5'或's'下移\e[0;43;30m|\e[0m\n");
	printf("\e[14;20H\e[43;30m|\e[47;31m空格回车硬降\e[0;43;30m|\e[0m\n");
	printf("\e[15;20H\e[43;30m|\e[47;31m'0'或'p'暂停\e[0;43;30m|\e[0m\n");
	printf
		("\e[16;20H\e[43;30m|\e[47;30m使用\e[47;31m← \e[47;35m→ \e[31m↓ \e[35m↑ \e[0;43;30m|\e[0m\n");
	printf("\e[17;20H\e[0;43;30m|\e[0m\e[47;30m可以连续移动\e[0;43;30m|\e[0m\n");
}

// 加载界面,初始化
void loading()
{
	FILE *fp;
	char readline[256] = { '\0' };
	if ((fp = fopen(filename, "r")) != NULL)
	{
		fgets(readline, 64, fp);
		score_top = atoi(readline);
		fclose(fp);
	}
	printf("\e[?25l");
	srand(time(NULL));			// 初始化伪随机数生成器 
	for (int i = 0; i < 8; i++)
		tet[i] = GetTetris();
	memcpy(str, str0[0], sizeof(str));
	refresh_map();
	help();
	setlv();
	refresh_map();
}

static void refresh_map(void)
{
	initmap();
	drawmap();
}

// 所有碰撞检测先验证边界，空槽由 x == 0 标记。
static bool cell_free(int x, int y)
{
	return x > W0 && x < W && y > 0 && y < H && board[y][x] == 0;
}

static bool fits(const TETRIS *piece, int dx, int dy)
{
	for (int i = 0; i < T_SIZE; ++i)
		for (int j = 0; j < T_SIZE; ++j)
			if (piece->x[i][j] && !cell_free(piece->x[i][j] + dx, piece->y[i][j] + dy))
				return false;
	return true;
}

static void translate(TETRIS *piece, int dx, int dy)
{
	for (int i = 0; i < T_SIZE; ++i)
		for (int j = 0; j < T_SIZE; ++j)
			if (piece->x[i][j]) {
				piece->x[i][j] += dx;
				piece->y[i][j] += dy;
			}
}

// 初始化地图
void initmap(void)
{
	memcpy(map, board, sizeof(map));
	for (int i = 0;i <= H; ++i)	// 定义地图
	{
		for (int j = 0; j <= W; ++j)
		{
			if ((i == H || i == 0) && j >= W0)
				map[i][j] = 3;
			else if ((i == H || i == 0) && j < 4)
				map[i][j] = -6;
			else if (j == W0 || j == W)
				map[i][j] = 2;
			else if (j == W0 - 1)
				map[i][j] = -7;
		}
	}
	map[H][4] = map[0][W0 - 1] = -8;
	map[0][W] = map[H][W] = map[0][W0] = map[H][W0] = -2;
	int ghost_drop = 0;
	while (fits(&tet[0], 0, ghost_drop + 1))
		++ghost_drop;
	
	for (int i = 0; i < T_SIZE; i++)
	{
		for (int j = 0; j < T_SIZE; j++)
		{
			if (tet[0].y[i][j] != 0 && tet[0].x[i][j] != 0)
			{
				int x = tet[0].x[i][j], y = tet[0].y[i][j];
				if (map[y + ghost_drop][x] == 0)
					map[y + ghost_drop][x] = -1;
				if (board[y][x] == 0)
					map[y][x] = 1;
				map[H][tet[0].x[i][j]] = 11;
			}
			for (int k = 1; k < 5; k++)
			{
				if (tet[k].y[i][j] != 0 && tet[k].x[i][j] != 0)
				{
					map[tet[k].y[i][j] + (k - 1) * 3][tet[k].x[i][j] - 9] = -9 - k;
				}
			}
		}
	}
}

// 获取随机方块
TETRIS GetTetris()
{
	TETRIS a={};
	int k = rand() % 7;
	for (int i = 0; i < 4; i++)
	{
		if (k != history[0] && k != history[1] && k != history[2] && k != history[3])
			break;
		k = rand() % 7;
	}
	history[0] = history[1];
	history[1] = history[2];
	history[2] = history[3];
	history[3] = k;
//	k=1; //单个调试
	a.type = k;
	for (int i = 0; i < 2; i++)
	{
		for (int j = 0; j < T_SIZE; j++)
		{
			a.x[i][j] = tetris_coord_x[k][i][j];
			a.y[i][j] = tetris_coord_y[k][i][j];
			if (a.y[i][j] != 0 && a.x[i][j] != 0) a.x[i][j] += 8;
		}
	}
	return a;
}

/* 判定消除和得分 */
void judge(int high)
{
	bool line[4] = { };
	int sum = 0;
	/* 判断消行 */
	for (int i = high, k = 0; i > high - 4 && i >= 1; i--)
	{
		line[k++] = true;
		for (int j = W0 + 1; j < W; j++)
		{
			if (board[i][j] == 0)
			{
				line[k - 1] = false;
				break;
			}
		}
	}
	/* 实现动态消行 */
	if (line[0] || line[1] || line[2] || line[3])
	{
		initmap();
		for (int j = 0; j < 5; j++)
		{
			for (int i = 0; i < 4; i++)
			{
				if (line[i])
				{
					map[high - i][11 + j] = 0;
					map[high - i][10 - j] = 0;
				}
			}
			drawmap();
			usleep(50000);
		}
	}
	
	for (int i = high > 3 ? high - 3 : 1; i <= high; ++i)
	{
		if (line[high - i])
		{
			for (int j = i; j > 1; --j)
			{
				for (int i = W0 + 1; i < W; ++i)
				{
					board[j][i] = board[j - 1][i];
				}
			}
			memset(board[1], 0, sizeof(board[1]));
			sum++;
		}
	}

	/* 得分 */
	switch (sum)
	{
	case 1:
		score += (40 * (lv + 1));
		line_sum[0]++;
		break;
	case 2:
		score += (100 * (lv + 1));
		line_sum[1]++;
		break;
	case 3:
		score += (300 * (lv + 1));
		line_sum[2]++;
		break;
	case 4:
		score += (1200 * (lv + 1));
		line_sum[3]++;
		break;
	}
	line_sum[4] = 0;
	for (int i = 0; i < 4; i++)
		line_sum[4] += line_sum[i] * (i + 1);
	lv = line_sum[4] / 10 + lv0;
	t = lv > 15 ? T0 / (lv + 1) : T0 - lv * 50000;
	if (score > score_top) //新纪录
	{
		score_top = score;
		FILE *fp;
		char str[256];
		sprintf(str, "%d", score_top);
		if ((fp = fopen(filename, "w")) != NULL)	// 打开文件
		{
			fputs(str, fp);
			fclose(fp);
		}
	}
}

// 一次锁定只结算当前块。消行后再判断新块的出生位置。
static bool lock_and_spawn(void)
{
	int high = 0;
	for (int i = 0; i < T_SIZE; ++i)
		for (int j = 0; j < T_SIZE; ++j) {
			int x = tet[0].x[i][j], y = tet[0].y[i][j];
			if (x) {
				board[y][x] = tet[0].type + 4;
				if (y > high) high = y;
			}
		}
	score += high / 2;
	judge(high);
	t_sum[tet[0].type]++;
	t_sum[7]++;
	memmove(tet, tet + 1, sizeof(tet) - sizeof(tet[0]));
	tet[7] = GetTetris();
	return fits(&tet[0], 0, 0);
}

static int64_t now_us(void)
{
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return (int64_t)now.tv_sec * 1000000 + now.tv_nsec / 1000;
}

static int step_delay(void)
{
	return fits(&tet[0], 0, 1) ? t : LOCK_DELAY;
}

static void settle(void)
{
	if (!lock_and_spawn())
		gameover();
}

static void play(void)
{
	int64_t deadline = now_us() + step_delay();
	for (;;) {
		int64_t remaining = deadline - now_us();
		if (remaining <= 0) {
			if (fits(&tet[0], 0, 1))
				translate(&tet[0], 0, 1);
			else
				settle();
			deadline = now_us() + step_delay();
		} else if (kbhit()) {
			int key = getch();
			bool airborne = fits(&tet[0], 0, 1);
			switch (key) {
			case 'D': case 'a': case LEFT:
				if (fits(&tet[0], -1, 0)) translate(&tet[0], -1, 0);
				break;
			case 'C': case 'd': case RIGHT:
				if (fits(&tet[0], 1, 0)) translate(&tet[0], 1, 0);
				break;
			case 'A': case 'w': case UP: case '1':
				tet[0] = rotate(tet[0], key == '1');
				break;
			case 'B': case 's': case DOWN:
				if (airborne) translate(&tet[0], 0, 1);
				break;
			case DIRECT: case '\n':
				while (fits(&tet[0], 0, 1)) translate(&tet[0], 0, 1);
				settle();
				deadline = now_us() + step_delay();
				break;
			case PAUSE: case 'p':
				puts("\e[5;23H休息一下!");
				puts("\e[6;22H'0'继续游戏");
				help();
				do { key = getch(); } while (key != PAUSE && key != 'p');
				deadline = now_us() + remaining;
				break;
			default:
				continue;
			}
			if (airborne != fits(&tet[0], 0, 1))
				deadline = now_us() + step_delay();
		} else {
			usleep(remaining < 10000 ? remaining : 10000);
			continue;
		}
		refresh_map();
	}
}

// 绘制游戏图像并刷新
void drawmap()
{
	static char temp[2000];
	static char printStr[20000];
	strcpy(printStr, "\e[1;1f   \e[31m+");
	for (int i = 0; i <= H; i++)	// 画地图
	{
		for (int j = 0; j <= W; j++)
		{
			switch (map[i][j])
			{
			case 0:
				if(j>4)
				strcat(printStr, "\e[38;5;240m. \e[0m");
				else 
				strcat(printStr, "\e[40;37m  \e[0m");
				break;
			case -2:
				strcat(printStr, "\e[1;33m＊\e[0m");
				break;
			case -6:
				strcat(printStr, "\e[31m--\e[0m");
				break;
			case -7:
				strcat(printStr, "\e[31m│ \e[0m");
				break;
			case -8:
				strcat(printStr, "\e[31m+ \e[0m");
				break;
			case 2:
				strcat(printStr, "\e[1;33m│ \e[0m");
				break;
			case 3:
				strcat(printStr, "\e[33;1m--\e[0m");
				break;
			case 11:
				sprintf(temp, "\e[3%d;1m==\e[0m", tet[0].type);
				strcat(printStr, temp);
				break;
			case 1:
				sprintf(temp, "\e[47;3%dm%s\e[0m", tet[0].type, str[tet[0].type]);
				strcat(printStr, temp);
				break;
			case -1:
				sprintf(temp, "\e[38;5;244m[]\e[0m");
				strcat(printStr, temp);
				break;
			default:
				if (map[i][j]>=-16&&map[i][j]<=-10)
				{
					sprintf(temp, "\e[47;3%dm%s\e[0m", tet[-map[i][j]-9].type, str[tet[-map[i][j]-9].type]);
					strcat(printStr, temp);		
				}
				else
				{
					sprintf(temp, "\e[4%d;37;%dm%s\e[0m", map[i][j] - 4, map[i][j] == 4 ? 5 : 2,str[map[i][j] - 4]);
					strcat(printStr, temp);
				}
				break;
			}
		}
		sprintf(temp, "%s",i <= 20 ? (i == 20 ? "\n   \e[31m+\e[0m" : "\n   \e[31m|\e[0m") : "\n    ");
		strcat(printStr, temp);
	}
	if (score >= score_top)
	{
		sprintf(temp, "\e[9;41H\e[36;1m新记录!\n");
		strcat(printStr, temp);
	}
	sprintf(temp,
			"\e[11;41H\e[34m| \e[37mT %03d\e[34m        |\n\e[12;41H\e[34m| \e[31mI %03d\e[34m        |\n\e[13;41H\e[34m| \e[32mO %03d\e[34m        |\n\e[14;41H\e[34m| \e[33mZ %03d \e[38;5;245m消1 %03d\e[34m|\n\e[15;41H\e[34m| \e[34;1mS %03d \e[38;5;247m消2 %03d\e[0;34m|\n\e[16;41H\e[34m| \e[35mJ %03d \e[38;5;248m消3 %03d\e[34m|\n\e[17;41H\e[34m| \e[36mL %03d \e[38;5;251m消4 %03d\e[34m|\n\e[19;41H\e[34m|  \e[33;1m%04d    \e[38;5;253m%04d\e[0;34m|\n\e[5;41H\e[32m| \e[33;1m 得分  %06d\e[0m\e[32m|\n\e[4;41H\e[32m| \e[32;1m 最佳  %06d\e[0m\e[32m|\n\e[6;41H\e[32m| \e[36;1m 级别  %02d    \e[0m\e[32m|\n\e[10;41H\e[34m+--------------+\n\e[18;41H\e[34m+\e[32m------\e[34;1msum\e[0;32m-----\e[34m+\n\e[20;41H\e[34m+--------------+\n\e[1;41H\e[32m+--------------+\n\e[3;41H\e[32m+--------------+\n\e[7;41H\e[32m+--------------+\n\e[2;41H\e[32m| \e[38;5;248mTETRIS v1.5.5\e[32m|\n\e[22;41H \e[36m ©千百度 2017\e[0m\n",
			t_sum[0], t_sum[1], t_sum[2], t_sum[3], line_sum[0], t_sum[4], line_sum[1], t_sum[5],
			line_sum[2], t_sum[6], line_sum[3], t_sum[7], line_sum[4], score, score_top, lv);
	strcat(printStr, temp);
	puts(printStr);
}


// 游戏结束
void gameover()
{
	refresh_map();
	printf("\e[2;18H\e[47;30m游戏结束,回车继续\e[40;37m \n");
	while (getch() != '\n') {}
	memset(board, 0, sizeof(board));
	memset(t_sum, 0, sizeof(t_sum));
	memset(line_sum, 0, sizeof(line_sum));
	score = lv0 = 0;
	for (int i = 0; i < 8; ++i)
		tet[i] = GetTetris();
	refresh_map();
	setlv();
}

void game_exit()
{
	clrscr();
	puts("感谢使用\nQAIU作品\nQQ736226400");
	usleep(1000*3000);
	exit(0);	
}
	/* 方块的旋转 */
bool do_rotate(int arr_x[4][4], int arr_y[4][4], int size, bool k)
{
	int flag=0, temp_x[4][4] = { }, temp_y[4][4] = { };
	for (int i = 0; i < size; i++)
	{
		for (int j = 0; j < size; j++)
		{
			if (k ? arr_x[j][size - 1 - i] : arr_x[size - 1 - j][i])
			{
				temp_y[i][j] = k ? arr_y[j][size - 1 - i] - j + i : arr_y[size - 1 - j][i] - size + j + i + 1;
				temp_x[i][j] = k ? arr_x[j][size - 1 - i] + 1 + i + j - size : arr_x[size - 1 - j][i] - i + j;
				if (!cell_free(temp_x[i][j], temp_y[i][j])) flag=1;
			}
		}
	}
	if (!flag)
	{
		memcpy(arr_x, temp_x, sizeof(temp_x));
		memcpy(arr_y, temp_y, sizeof(temp_y));
		return true;
	}
	return false;
}

TETRIS rotate(TETRIS t,bool clockwise)
{
	if (t.type==2)
		return t;
	do_rotate(t.x,t.y,t.type==1?4:3,clockwise);
	return t;
}
