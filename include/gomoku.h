/**
 * @file gomoku.h
 * @brief 五子棋游戏模块头文件
 * 
 * 本文件定义了五子棋游戏的数据结构和函数接口。
 * 
 * 功能特性：
 * - 15x15 标准棋盘
 * - 玩家对战（PvP）和人机对战（PvE）模式
 * - AI 难度选择（简单、中等、困难）
 * - 悔棋功能
 * - 胜负判定
 * - 背景音乐播放
 * - 多线程渲染
 */

#ifndef _GOMOKU_H_
#define _GOMOKU_H_

#include "common.h"
#include "framebuffer.h"

/* ==============================================================================
 * 宏定义
 * ============================================================================== */

/** @brief 棋盘大小（15x15） */
#define GOMOKU_BOARD_SIZE 15

/** @brief 棋盘左上角 X 坐标 */
#define GOMOKU_BOARD_X 50

/** @brief 棋盘左上角 Y 坐标 */
#define GOMOKU_BOARD_Y 30

/** @brief 棋盘格子大小 */
#define GOMOKU_CELL_SIZE 28

/** @brief 音乐文件路径 */
#define GOMOKU_MUSIC_PATH "/mnt/music"

/** @brief 最大音乐文件数 */
#define GOMOKU_MAX_MUSIC_FILES 50

/* ==============================================================================
 * 枚举类型定义
 * ============================================================================== */

/**
 * @brief 游戏状态枚举
 */
typedef enum {
    GOMOKU_GAME_IDLE = 0,       /* 空闲状态 */
    GOMOKU_GAME_PLAYING,        /* 游戏进行中 */
    GOMOKU_GAME_OVER,           /* 游戏结束 */
    GOMOKU_GAME_PAUSED          /* 游戏暂停 */
} GomokuGameState;

/**
 * @brief 棋子类型枚举
 */
typedef enum {
    GOMOKU_EMPTY = 0,           /* 空位 */
    GOMOKU_BLACK,               /* 黑棋 */
    GOMOKU_WHITE                /* 白棋 */
} GomokuPiece;

/**
 * @brief 游戏模式枚举
 */
typedef enum {
    GOMOKU_MODE_PVP = 0,        /* 玩家对战 */
    GOMOKU_MODE_PVE             /* 人机对战 */
} GomokuMode;

/**
 * @brief AI 难度枚举
 */
typedef enum {
    GOMOKU_AI_EASY = 0,         /* 简单 */
    GOMOKU_AI_MEDIUM,           /* 中等 */
    GOMOKU_AI_HARD              /* 困难 */
} GomokuAILevel;

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 落子历史记录结构体
 */
typedef struct {
    int row;                    /* 行坐标 */
    int col;                    /* 列坐标 */
    GomokuPiece piece;          /* 棋子类型 */
} GomokuMove;

/**
 * @brief 五子棋游戏结构体
 */
typedef struct {
    GomokuPiece board[GOMOKU_BOARD_SIZE][GOMOKU_BOARD_SIZE]; /* 棋盘 */
    GomokuPiece current_player; /* 当前玩家 */
    GomokuGameState state;      /* 游戏状态 */
    GomokuPiece winner;         /* 获胜者 */
    GomokuMode mode;            /* 游戏模式 */
    GomokuAILevel ai_level;     /* AI 难度 */
    GomokuMove history[225];    /* 落子历史 */
    int history_count;          /* 历史记录数 */
    int undo_requested;         /* 悔棋请求 */
    int draw_requested;         /* 求和请求 */
    int last_move_row;          /* 最后落子行 */
    int last_move_col;          /* 最后落子列 */
    FrameBuffer *fb;            /* 帧缓冲区指针 */
    pthread_t render_thread;    /* 渲染线程 */
    pthread_t music_thread;     /* 音乐线程 */
    pthread_mutex_t mutex;      /* 互斥锁 */
    int running;                /* 运行标志 */
    int fps;                    /* 帧率 */
    char music_files[GOMOKU_MAX_MUSIC_FILES][MAX_PATH_LEN]; /* 音乐文件列表 */
    int music_count;            /* 音乐文件数 */
    int music_index;            /* 当前音乐索引 */
    pid_t music_pid;            /* 音乐进程 ID */
    int music_pipe[2];          /* 音乐管道 */
    int music_playing;          /* 音乐播放状态 */
} GomokuGame;

/* ==============================================================================
 * 初始化和销毁函数
 * ============================================================================== */

int gomoku_init(GomokuGame *game, FrameBuffer *fb);
void gomoku_destroy(GomokuGame *game);
void gomoku_reset(GomokuGame *game);

/* ==============================================================================
 * 游戏逻辑函数
 * ============================================================================== */

int gomoku_place_piece(GomokuGame *game, int row, int col);
int gomoku_check_win(GomokuGame *game, int row, int col);
int gomoku_check_draw(GomokuGame *game);
int gomoku_undo(GomokuGame *game);

/* ==============================================================================
 * 绘制函数
 * ============================================================================== */

void gomoku_draw_board(GomokuGame *game);
void gomoku_draw_piece(GomokuGame *game, int row, int col, GomokuPiece piece);

/* ==============================================================================
 * 线程函数
 * ============================================================================== */

void* gomoku_render_thread(void *arg);
void* gomoku_music_thread(void *arg);
int gomoku_start_threads(GomokuGame *game);
void gomoku_stop_threads(GomokuGame *game);

/* ==============================================================================
 * AI 函数
 * ============================================================================== */

int gomoku_ai_move(GomokuGame *game, int *row, int *col);
int gomoku_set_mode(GomokuGame *game, GomokuMode mode);
int gomoku_set_ai_level(GomokuGame *game, GomokuAILevel level);

/* ==============================================================================
 * 事件处理函数
 * ============================================================================== */

int gomoku_handle_touch(GomokuGame *game, int x, int y, int pressed, int released);
int gomoku_is_valid_move(GomokuGame *game, int row, int col);

#endif /* _GOMOKU_H_ */
