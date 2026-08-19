/**
 * @file gomoku.c
 * @brief 五子棋游戏模块实现
 * 
 * 本文件实现了五子棋游戏的完整功能，包括：
 * - 棋盘绘制和棋子显示
 * - 胜负判定算法
 * - AI 对战逻辑
 * - 悔棋功能
 * - 背景音乐播放（多线程）
 * - 渲染线程（多线程）
 * 
 * 技术要点：
 * - 使用 pthread 实现多线程并发
 * - 使用 mutex 保护共享数据
 * - 使用 fork/exec 调用 mplayer 播放音乐
 * - 使用 pipe 进行进程间通信
 */

#include "gomoku.h"   /* 五子棋头文件，包含数据结构定义和函数声明 */
#include "ui.h"       /* 用户界面头文件，包含界面绘制相关定义 */
#include <dirent.h>   /* 目录操作头文件，用于扫描音乐文件 */
#include <sys/wait.h> /* 进程等待头文件，提供 waitpid() 函数 */
#include <signal.h>   /* 信号处理头文件，提供 kill() 函数 */

/* 颜色宏定义 */
#define COLOR_BOARD      0xFFDEB887    /* 棋盘颜色：木色 */
#define COLOR_LINE       0xFF000000    /* 线条颜色：黑色 */
#define COLOR_BLACK      0xFF000000    /* 黑棋颜色：黑色 */
#define COLOR_WHITE      0xFFFFFFFF    /* 白棋颜色：白色 */
#define COLOR_BG         0xFF1A1A2E    /* 背景颜色：深蓝色 */
#define COLOR_TEXT       0xFFFFFFFF    /* 文字颜色：白色 */
#define COLOR_ACCENT     0xFFE94560    /* 强调颜色：粉红色 */
#define COLOR_LAST_MOVE  0xFFFF0000    /* 最后落子标记颜色：红色 */

/* 函数声明（内部使用） */
static int evaluate_position(GomokuGame *game, int row, int col, GomokuPiece piece);
static int count_consecutive(GomokuGame *game, int row, int col, int dx, int dy, GomokuPiece piece);

/**
 * @brief 判断文件是否为音乐文件
 * 
 * 通过检查文件扩展名来判断文件是否为支持的音乐格式。
 * 
 * @param filename 文件名（包含扩展名）
 * @return 1 表示是音乐文件，0 表示不是音乐文件
 */
static int is_music_file(const char *filename)
{
    /* 获取文件名长度 */
    int len = strlen(filename);
    
    /* 如果文件名长度小于4，不可能包含有效的扩展名 */
    if (len < 4) return 0;
    
    /* 计算扩展名起始位置 */
    const char *ext = filename + len - 4;
    
    /* 检查扩展名是否为支持的音乐格式 */
    return (strcmp(ext, ".mp3") == 0 || strcmp(ext, ".MP3") == 0 ||
            strcmp(ext, ".wav") == 0 || strcmp(ext, ".WAV") == 0 ||
            strcmp(ext, ".ogg") == 0 || strcmp(ext, ".OGG") == 0);
}

/**
 * @brief 加载音乐文件列表
 * 
 * 扫描指定目录，加载所有音乐文件的路径到游戏结构体中。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @return 加载的音乐文件数量
 */
static int load_music_files(GomokuGame *game)
{
    /* 目录流指针 */
    DIR *dp;
    
    /* 目录项结构体指针 */
    struct dirent *entry;
    
    /* 音乐文件计数器 */
    int count = 0;
    
    /* 打开音乐目录 */
    dp = opendir(GOMOKU_MUSIC_PATH);
    
    /* 如果打开目录失败，打印提示信息并返回 0 */
    if (dp == NULL) {
        printf("Gomoku: Music directory not found: %s\n", GOMOKU_MUSIC_PATH);
        return 0;
    }
    
    /* 遍历目录中的每个条目 */
    while ((entry = readdir(dp)) != NULL && count < GOMOKU_MAX_MUSIC_FILES) {
        /* 如果是音乐文件 */
        if (is_music_file(entry->d_name)) {
            /* 构建完整文件路径并保存 */
            snprintf(game->music_files[count], MAX_PATH_LEN, "%s/%s", 
                     GOMOKU_MUSIC_PATH, entry->d_name);
            count++;
        }
    }
    
    /* 关闭目录流 */
    closedir(dp);
    
    /* 返回加载的音乐文件数量 */
    return count;
}

/**
 * @brief 停止背景音乐播放
 * 
 * 停止当前正在播放的音乐，终止 mplayer 进程并关闭管道。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 */
static void stop_music(GomokuGame *game)
{
    /* 如果有正在运行的 mplayer 进程 */
    if (game->music_pid > 0) {
        /* 如果管道写端有效，发送 quit 命令 */
        if (game->music_pipe[1] >= 0) {
            write(game->music_pipe[1], "quit\n", 5);
            usleep(100000);  /* 等待 100 毫秒 */
        }
        
        /* 发送 SIGTERM 信号终止进程 */
        kill(game->music_pid, SIGTERM);
        usleep(50000);  /* 等待 50 毫秒 */
        
        /* 非阻塞等待进程结束 */
        int status;
        waitpid(game->music_pid, &status, WNOHANG);
        
        /* 重置进程 ID */
        game->music_pid = -1;
    }
    
    /* 关闭管道读端 */
    if (game->music_pipe[0] >= 0) {
        close(game->music_pipe[0]);
        game->music_pipe[0] = -1;
    }
    
    /* 关闭管道写端 */
    if (game->music_pipe[1] >= 0) {
        close(game->music_pipe[1]);
        game->music_pipe[1] = -1;
    }
    
    /* 设置音乐播放状态为停止 */
    game->music_playing = 0;
}

/**
 * @brief 播放背景音乐
 * 
 * 使用 fork/exec 启动 mplayer 进程播放指定的音乐文件。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param filepath 音乐文件的完整路径
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
static int play_music(GomokuGame *game, const char *filepath)
{
    /* 管道文件描述符数组 */
    int pipefd[2];
    
    /* 创建管道 */
    if (pipe(pipefd) < 0) {
        perror("pipe");
        return FAILURE;
    }
    
    /* 创建子进程 */
    game->music_pid = fork();
    
    /* fork 失败处理 */
    if (game->music_pid < 0) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return FAILURE;
    }
    
    /* 子进程代码块 */
    if (game->music_pid == 0) {
        /* 关闭管道写端（子进程只需要读取） */
        close(pipefd[1]);
        
        /* 将管道读端重定向到标准输入 */
        dup2(pipefd[0], STDIN_FILENO);
        
        /* 关闭原始管道读端 */
        close(pipefd[0]);
        
        /* 执行 mplayer 播放音乐 */
        /* -quiet: 安静模式 */
        /* -slave: 从模式，接受命令输入 */
        /* -ao alsa: 使用 ALSA 音频输出 */
        /* -softvol: 使用软件音量控制 */
        /* -volume 50: 设置初始音量为 50% */
        execlp("mplayer", "mplayer", "-quiet", "-slave", "-ao", "alsa",
               "-softvol", "-volume", "50", filepath, NULL);
        
        /* 如果 execlp 返回，说明执行失败 */
        perror("execlp mplayer");
        exit(EXIT_FAILURE);
    }
    
    /* 父进程代码块 */
    
    /* 关闭管道读端（父进程只需要写入） */
    close(pipefd[0]);
    
    /* 保存管道文件描述符 */
    game->music_pipe[0] = pipefd[0];
    game->music_pipe[1] = pipefd[1];
    
    /* 设置音乐播放状态 */
    game->music_playing = 1;
    
    /* 打印调试信息 */
    printf("Gomoku: Playing music: %s\n", filepath);
    
    return SUCCESS;
}

/**
 * @brief 初始化五子棋游戏
 * 
 * 初始化游戏结构体的所有成员变量，加载音乐文件列表。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param fb 指向 FrameBuffer 结构体的指针
 * @return 成功返回 SUCCESS
 */
int gomoku_init(GomokuGame *game, FrameBuffer *fb)
{
    /* 将整个结构体清零 */
    memset(game, 0, sizeof(GomokuGame));
    
    /* 设置帧缓冲区指针 */
    game->fb = fb;
    
    /* 设置当前玩家为黑棋（黑棋先行） */
    game->current_player = GOMOKU_BLACK;
    
    /* 设置游戏状态为空闲 */
    game->state = GOMOKU_GAME_IDLE;
    
    /* 初始化获胜者为空 */
    game->winner = GOMOKU_EMPTY;
    
    /* 初始化历史记录计数为 0 */
    game->history_count = 0;
    
    /* 设置运行标志为 FALSE */
    game->running = FALSE;
    
    /* 设置帧率为 30 FPS */
    game->fps = 30;
    
    /* 设置游戏模式为玩家对战 */
    game->mode = GOMOKU_MODE_PVP;
    
    /* 设置 AI 难度为中等 */
    game->ai_level = GOMOKU_AI_MEDIUM;
    
    /* 初始化悔棋请求标志 */
    game->undo_requested = 0;
    
    /* 初始化求和请求标志 */
    game->draw_requested = 0;
    
    /* 初始化最后落子位置为无效 */
    game->last_move_row = -1;
    game->last_move_col = -1;
    
    /* 加载音乐文件列表 */
    game->music_count = load_music_files(game);
    
    /* 初始化音乐索引 */
    game->music_index = 0;
    
    /* 初始化音乐进程 ID */
    game->music_pid = -1;
    
    /* 初始化管道文件描述符 */
    game->music_pipe[0] = -1;
    game->music_pipe[1] = -1;
    
    /* 初始化音乐播放状态 */
    game->music_playing = 0;
    
    /* 初始化互斥锁 */
    pthread_mutex_init(&game->mutex, NULL);
    
    /* 打印加载结果 */
    printf("Gomoku: Loaded %d music files\n", game->music_count);
    
    return SUCCESS;
}

/**
 * @brief 销毁五子棋游戏
 * 
 * 停止所有线程，销毁互斥锁。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 */
void gomoku_destroy(GomokuGame *game)
{
    /* 停止所有游戏线程 */
    gomoku_stop_threads(game);
    
    /* 销毁互斥锁 */
    pthread_mutex_destroy(&game->mutex);
}

/**
 * @brief 重置游戏状态
 * 
 * 清空棋盘，重置游戏状态为开始新游戏。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 */
void gomoku_reset(GomokuGame *game)
{
    /* 循环变量 */
    int i, j;
    
    /* 清空棋盘上所有位置 */
    for (i = 0; i < GOMOKU_BOARD_SIZE; i++) {
        for (j = 0; j < GOMOKU_BOARD_SIZE; j++) {
            game->board[i][j] = GOMOKU_EMPTY;
        }
    }
    
    /* 重置当前玩家为黑棋 */
    game->current_player = GOMOKU_BLACK;
    
    /* 设置游戏状态为进行中 */
    game->state = GOMOKU_GAME_PLAYING;
    
    /* 重置获胜者为空 */
    game->winner = GOMOKU_EMPTY;
    
    /* 重置历史记录计数 */
    game->history_count = 0;
    
    /* 重置悔棋请求 */
    game->undo_requested = 0;
    
    /* 重置求和请求 */
    game->draw_requested = 0;
    
    /* 重置最后落子位置 */
    game->last_move_row = -1;
    game->last_move_col = -1;
}

/**
 * @brief 在指定位置落子
 * 
 * 在棋盘指定位置放置当前玩家的棋子，检查胜负并切换玩家。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param row 行坐标（0-14）
 * @param col 列坐标（0-14）
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int gomoku_place_piece(GomokuGame *game, int row, int col)
{
    /* 检查游戏是否正在进行 */
    if (game->state != GOMOKU_GAME_PLAYING) {
        return FAILURE;
    }
    
    /* 检查坐标是否在有效范围内 */
    if (row < 0 || row >= GOMOKU_BOARD_SIZE || 
        col < 0 || col >= GOMOKU_BOARD_SIZE) {
        return FAILURE;
    }
    
    /* 检查该位置是否为空 */
    if (game->board[row][col] != GOMOKU_EMPTY) {
        return FAILURE;
    }
    
    /* 在指定位置放置当前玩家的棋子 */
    game->board[row][col] = game->current_player;
    
    /* 记录落子历史 */
    game->history[game->history_count].row = row;
    game->history[game->history_count].col = col;
    game->history[game->history_count].piece = game->current_player;
    game->history_count++;
    
    /* 更新最后落子位置 */
    game->last_move_row = row;
    game->last_move_col = col;
    
    /* 检查当前玩家是否获胜 */
    if (gomoku_check_win(game, row, col)) {
        /* 设置游戏状态为结束 */
        game->state = GOMOKU_GAME_OVER;
        
        /* 设置获胜者 */
        game->winner = game->current_player;
        
        /* 打印获胜信息 */
        printf("Player %s wins!\n", 
               game->winner == GOMOKU_BLACK ? "Black" : "White");
        
        return SUCCESS;
    }
    
    /* 检查是否平局 */
    if (gomoku_check_draw(game)) {
        /* 设置游戏状态为结束 */
        game->state = GOMOKU_GAME_OVER;
        
        /* 获胜者为空表示平局 */
        game->winner = GOMOKU_EMPTY;
        
        /* 打印平局信息 */
        printf("Game is a draw!\n");
        
        return SUCCESS;
    }
    
    /* 切换当前玩家 */
    game->current_player = (game->current_player == GOMOKU_BLACK) ? 
                           GOMOKU_WHITE : GOMOKU_BLACK;
    
    /* 如果是人机对战模式且轮到 AI */
    if (game->mode == GOMOKU_MODE_PVE && game->current_player == GOMOKU_WHITE) {
        /* AI 计算最佳落子位置 */
        int ai_row, ai_col;
        if (gomoku_ai_move(game, &ai_row, &ai_col) == SUCCESS) {
            /* 递归调用，让 AI 落子 */
            gomoku_place_piece(game, ai_row, ai_col);
        }
    }
    
    return SUCCESS;
}

/**
 * @brief 检查是否获胜
 * 
 * 检查指定位置的棋子是否形成五子连珠。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param row 行坐标
 * @param col 列坐标
 * @return 获胜返回 1，否则返回 0
 */
int gomoku_check_win(GomokuGame *game, int row, int col)
{
    /* 获取该位置的棋子类型 */
    GomokuPiece piece = game->board[row][col];
    
    /* 如果该位置为空，不可能获胜 */
    if (piece == GOMOKU_EMPTY) return 0;
    
    /* 定义四个检查方向：水平、垂直、两条对角线 */
    int directions[4][2] = {
        {1, 0},   /* 水平方向 */
        {0, 1},   /* 垂直方向 */
        {1, 1},   /* 主对角线方向 */
        {1, -1}   /* 副对角线方向 */
    };
    
    /* 循环变量 */
    int d;
    
    /* 遍历四个方向 */
    for (d = 0; d < 4; d++) {
        /* 获取方向增量 */
        int dx = directions[d][0];
        int dy = directions[d][1];
        
        /* 连续相同棋子计数，初始为 1（当前位置） */
        int count = 1;
        
        /* 向正方向检查 */
        int i = 1;
        while (1) {
            /* 计算检查位置 */
            int r = row + dy * i;
            int c = col + dx * i;
            
            /* 检查是否越界或棋子不同 */
            if (r < 0 || r >= GOMOKU_BOARD_SIZE || 
                c < 0 || c >= GOMOKU_BOARD_SIZE ||
                game->board[r][c] != piece) {
                break;
            }
            
            /* 增加计数 */
            count++;
            i++;
        }
        
        /* 向反方向检查 */
        i = 1;
        while (1) {
            /* 计算检查位置 */
            int r = row - dy * i;
            int c = col - dx * i;
            
            /* 检查是否越界或棋子不同 */
            if (r < 0 || r >= GOMOKU_BOARD_SIZE || 
                c < 0 || c >= GOMOKU_BOARD_SIZE ||
                game->board[r][c] != piece) {
                break;
            }
            
            /* 增加计数 */
            count++;
            i++;
        }
        
        /* 如果连续棋子数 >= 5，获胜 */
        if (count >= 5) {
            return 1;
        }
    }
    
    /* 没有获胜 */
    return 0;
}

/**
 * @brief 检查是否平局
 * 
 * 检查棋盘是否已满，棋盘满则为平局。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @return 平局返回 1，否则返回 0
 */
int gomoku_check_draw(GomokuGame *game)
{
    /* 循环变量 */
    int i, j;
    
    /* 遍历整个棋盘 */
    for (i = 0; i < GOMOKU_BOARD_SIZE; i++) {
        for (j = 0; j < GOMOKU_BOARD_SIZE; j++) {
            /* 如果有空位，不是平局 */
            if (game->board[i][j] == GOMOKU_EMPTY) {
                return 0;
            }
        }
    }
    
    /* 棋盘已满，平局 */
    return 1;
}

/**
 * @brief 悔棋
 * 
 * 撤销上一步落子，恢复棋盘状态。
 * 人机模式下撤销两步（玩家和 AI 各一步）。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int gomoku_undo(GomokuGame *game)
{
    /* 如果没有历史记录，无法悔棋 */
    if (game->history_count == 0) {
        return FAILURE;
    }
    
    /* 人机对战模式：撤销两步（玩家和 AI 各一步） */
    if (game->mode == GOMOKU_MODE_PVE && game->history_count >= 2) {
        /* 撤销 AI 的落子 */
        game->history_count--;
        int row = game->history[game->history_count].row;
        int col = game->history[game->history_count].col;
        game->board[row][col] = GOMOKU_EMPTY;
        
        /* 撤销玩家的落子 */
        game->history_count--;
        row = game->history[game->history_count].row;
        col = game->history[game->history_count].col;
        game->board[row][col] = GOMOKU_EMPTY;
        
        /* 恢复当前玩家为黑棋（玩家） */
        game->current_player = GOMOKU_BLACK;
    } else {
        /* 玩家对战模式：撤销一步 */
        game->history_count--;
        int row = game->history[game->history_count].row;
        int col = game->history[game->history_count].col;
        game->board[row][col] = GOMOKU_EMPTY;
        
        /* 切换当前玩家 */
        game->current_player = (game->current_player == GOMOKU_BLACK) ? 
                               GOMOKU_WHITE : GOMOKU_BLACK;
    }
    
    /* 更新最后落子位置 */
    if (game->history_count > 0) {
        game->last_move_row = game->history[game->history_count - 1].row;
        game->last_move_col = game->history[game->history_count - 1].col;
    } else {
        game->last_move_row = -1;
        game->last_move_col = -1;
    }
    
    /* 如果游戏已结束，恢复为进行中状态 */
    if (game->state == GOMOKU_GAME_OVER) {
        game->state = GOMOKU_GAME_PLAYING;
        game->winner = GOMOKU_EMPTY;
    }
    
    return SUCCESS;
}

/**
 * @brief 绘制棋盘
 * 
 * 绘制完整的五子棋棋盘界面，包括棋盘网格、棋子、状态信息和控制按钮。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 */
void gomoku_draw_board(GomokuGame *game)
{
    /* 清屏，使用背景色 */
    fb_clear(game->fb, COLOR_BG);
    
    /* 计算棋盘尺寸 */
    int board_width = (GOMOKU_BOARD_SIZE - 1) * GOMOKU_CELL_SIZE;
    int board_height = (GOMOKU_BOARD_SIZE - 1) * GOMOKU_CELL_SIZE;
    
    /* 计算棋盘左上角位置（考虑棋子半径） */
    int board_x = GOMOKU_BOARD_X - GOMOKU_CELL_SIZE / 2;
    int board_y = GOMOKU_BOARD_Y - GOMOKU_CELL_SIZE / 2;
    
    /* 绘制棋盘背景（木色） */
    fb_draw_rect_fill(game->fb, board_x, board_y, board_width + GOMOKU_CELL_SIZE, 
                      board_height + GOMOKU_CELL_SIZE, COLOR_BOARD);
    
    /* 循环变量 */
    int i;
    
    /* 绘制棋盘网格线 */
    for (i = 0; i < GOMOKU_BOARD_SIZE; i++) {
        /* 绘制水平线 */
        fb_draw_line(game->fb, 
                     GOMOKU_BOARD_X, 
                     GOMOKU_BOARD_Y + i * GOMOKU_CELL_SIZE,
                     GOMOKU_BOARD_X + (GOMOKU_BOARD_SIZE - 1) * GOMOKU_CELL_SIZE,
                     GOMOKU_BOARD_Y + i * GOMOKU_CELL_SIZE,
                     COLOR_LINE);
        
        /* 绘制垂直线 */
        fb_draw_line(game->fb,
                     GOMOKU_BOARD_X + i * GOMOKU_CELL_SIZE,
                     GOMOKU_BOARD_Y,
                     GOMOKU_BOARD_X + i * GOMOKU_CELL_SIZE,
                     GOMOKU_BOARD_Y + (GOMOKU_BOARD_SIZE - 1) * GOMOKU_CELL_SIZE,
                     COLOR_LINE);
    }
    
    /* 绘制星位点（天元和四个角星） */
    /* 星位点坐标数组 */
    int star_points[5][2] = {
        {3, 3}, {3, 11}, {7, 7}, {11, 3}, {11, 11}
    };
    
    /* 绘制五个星位点 */
    for (i = 0; i < 5; i++) {
        int x = GOMOKU_BOARD_X + star_points[i][0] * GOMOKU_CELL_SIZE;
        int y = GOMOKU_BOARD_Y + star_points[i][1] * GOMOKU_CELL_SIZE;
        fb_draw_circle_fill(game->fb, x, y, 4, COLOR_LINE);
    }
    
    /* 绘制所有已落棋子 */
    for (i = 0; i < game->history_count; i++) {
        int row = game->history[i].row;
        int col = game->history[i].col;
        GomokuPiece piece = game->history[i].piece;
        gomoku_draw_piece(game, row, col, piece);
    }
    
    /* 绘制最后落子标记（红色圆圈） */
    if (game->last_move_row >= 0 && game->last_move_col >= 0) {
        int x = GOMOKU_BOARD_X + game->last_move_col * GOMOKU_CELL_SIZE;
        int y = GOMOKU_BOARD_Y + game->last_move_row * GOMOKU_CELL_SIZE;
        fb_draw_circle(game->fb, x, y, 4, COLOR_LAST_MOVE);
    }
    
    /* 构建并绘制游戏状态文本 */
    char status[64];
    if (game->state == GOMOKU_GAME_OVER) {
        /* 游戏结束状态 */
        if (game->winner == GOMOKU_EMPTY) {
            snprintf(status, sizeof(status), "Game Over - Draw!");
        } else {
            snprintf(status, sizeof(status), "Winner: %s", 
                     game->winner == GOMOKU_BLACK ? "Black" : "White");
        }
    } else {
        /* 游戏进行中状态 */
        snprintf(status, sizeof(status), "Turn: %s", 
                 game->current_player == GOMOKU_BLACK ? "Black" : "White");
    }
    fb_draw_string(game->fb, 460, 20, status, COLOR_TEXT);
    
    /* 绘制游戏模式信息 */
    char mode_str[32];
    snprintf(mode_str, sizeof(mode_str), "Mode: %s", 
             game->mode == GOMOKU_MODE_PVP ? "PvP" : "PvE");
    fb_draw_string(game->fb, 460, 45, mode_str, COLOR_TEXT);
    
    /* 绘制控制按钮 */
    /* 悔棋按钮 */
    fb_draw_button(game->fb, SCREEN_WIDTH - 180, 10, 80, 30, "Undo", COLOR_BG, COLOR_ACCENT);
    
    /* 返回按钮 */
    fb_draw_button(game->fb, SCREEN_WIDTH - 90, 10, 80, 30, "Back", COLOR_ACCENT, 0xFFFF6B6B);
}

/**
 * @brief 绘制单个棋子
 * 
 * 在棋盘指定位置绘制指定颜色的棋子。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param row 行坐标
 * @param col 列坐标
 * @param piece 棋子类型（黑棋或白棋）
 */
void gomoku_draw_piece(GomokuGame *game, int row, int col, GomokuPiece piece)
{
    /* 计算棋子的屏幕坐标 */
    int x = GOMOKU_BOARD_X + col * GOMOKU_CELL_SIZE;
    int y = GOMOKU_BOARD_Y + row * GOMOKU_CELL_SIZE;
    
    /* 根据棋子类型绘制 */
    if (piece == GOMOKU_BLACK) {
        /* 绘制黑棋：实心黑色圆 */
        fb_draw_circle_fill(game->fb, x, y, GOMOKU_CELL_SIZE / 2 - 2, COLOR_BLACK);
    } else if (piece == GOMOKU_WHITE) {
        /* 绘制白棋：实心白色圆 + 黑色边框 */
        fb_draw_circle_fill(game->fb, x, y, GOMOKU_CELL_SIZE / 2 - 2, COLOR_WHITE);
        fb_draw_circle(game->fb, x, y, GOMOKU_CELL_SIZE / 2 - 2, COLOR_BLACK);
    }
}

/**
 * @brief 渲染线程
 * 
 * 持续绘制游戏界面的线程函数，按指定帧率刷新屏幕。
 * 
 * @param arg 指向 GomokuGame 结构体的指针（void* 类型）
 * @return 线程返回值（NULL）
 */
void* gomoku_render_thread(void *arg)
{
    /* 将参数转换为 GomokuGame 指针 */
    GomokuGame *game = (GomokuGame*)arg;
    
    /* 计算每帧时间（微秒） */
    int frame_time = 1000000 / game->fps;
    
    /* 主循环：持续渲染直到游戏停止 */
    while (game->running) {
        /* 加锁保护共享数据 */
        pthread_mutex_lock(&game->mutex);
        
        /* 绘制棋盘 */
        gomoku_draw_board(game);
        
        /* 解锁 */
        pthread_mutex_unlock(&game->mutex);
        
        /* 休眠一帧时间 */
        usleep(frame_time);
    }
    
    return NULL;
}

/**
 * @brief 音乐播放线程
 * 
 * 管理背景音乐播放的线程函数，自动播放下一首歌曲。
 * 
 * @param arg 指向 GomokuGame 结构体的指针（void* 类型）
 * @return 线程返回值（NULL）
 */
void* gomoku_music_thread(void *arg)
{
    /* 将参数转换为 GomokuGame 指针 */
    GomokuGame *game = (GomokuGame*)arg;
    
    /* 如果没有音乐文件，直接退出 */
    if (game->music_count <= 0) {
        printf("Gomoku: No music files found, music thread exiting\n");
        return NULL;
    }
    
    /* 打印线程启动信息 */
    printf("Gomoku: Music thread started with %d files\n", game->music_count);
    
    /* 主循环：持续播放音乐直到游戏停止 */
    while (game->running) {
        /* 确保音乐索引在有效范围内 */
        if (game->music_index < 0 || game->music_index >= game->music_count) {
            game->music_index = 0;
        }
        
        /* 如果当前没有播放音乐，开始播放 */
        if (!game->music_playing && game->music_count > 0) {
            play_music(game, game->music_files[game->music_index]);
        }
        
        /* 检查 mplayer 进程状态 */
        if (game->music_pid > 0) {
            int status;
            pid_t result = waitpid(game->music_pid, &status, WNOHANG);
            
            /* 如果进程已退出 */
            if (result == game->music_pid) {
                printf("Gomoku: Music playback finished\n");
                
                /* 重置进程 ID 和播放状态 */
                game->music_pid = -1;
                game->music_playing = 0;
                
                /* 切换到下一首 */
                game->music_index++;
                
                /* 循环播放 */
                if (game->music_index >= game->music_count) {
                    game->music_index = 0;
                }
            }
        }
        
        /* 休眠 500 毫秒 */
        usleep(500000);
    }
    
    /* 停止音乐 */
    stop_music(game);
    
    printf("Gomoku: Music thread stopped\n");
    
    return NULL;
}

/**
 * @brief 启动游戏线程
 * 
 * 创建渲染线程和音乐播放线程。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int gomoku_start_threads(GomokuGame *game)
{
    /* 设置运行标志 */
    game->running = TRUE;
    
    /* 创建渲染线程 */
    if (pthread_create(&game->render_thread, NULL, gomoku_render_thread, game) != 0) {
        printf("Failed to create gomoku render thread\n");
        game->running = FALSE;
        return FAILURE;
    }
    
    /* 创建音乐播放线程 */
    if (pthread_create(&game->music_thread, NULL, gomoku_music_thread, game) != 0) {
        printf("Failed to create gomoku music thread\n");
        game->running = FALSE;
        pthread_join(game->render_thread, NULL);
        return FAILURE;
    }
    
    printf("Gomoku threads started\n");
    return SUCCESS;
}

/**
 * @brief 停止游戏线程
 * 
 * 等待渲染线程和音乐播放线程结束。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 */
void gomoku_stop_threads(GomokuGame *game)
{
    /* 如果游戏正在运行 */
    if (game->running) {
        /* 设置运行标志为 FALSE，通知线程退出 */
        game->running = FALSE;
        
        /* 等待渲染线程结束 */
        pthread_join(game->render_thread, NULL);
        
        /* 等待音乐线程结束 */
        pthread_join(game->music_thread, NULL);
        
        printf("Gomoku threads stopped\n");
    }
}

/**
 * @brief 计算指定方向上的连续棋子数
 * 
 * 从指定位置向指定方向计算连续相同棋子的数量。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param row 起始行坐标
 * @param col 起始列坐标
 * @param dx X 方向增量
 * @param dy Y 方向增量
 * @param piece 棋子类型
 * @return 连续棋子数量
 */
static int count_consecutive(GomokuGame *game, int row, int col, int dx, int dy, GomokuPiece piece)
{
    /* 连续计数器 */
    int count = 0;
    
    /* 从起始位置的下一个位置开始检查 */
    int r = row + dy;
    int c = col + dx;
    
    /* 沿指定方向检查 */
    while (r >= 0 && r < GOMOKU_BOARD_SIZE && 
           c >= 0 && c < GOMOKU_BOARD_SIZE &&
           game->board[r][c] == piece) {
        count++;
        r += dy;
        c += dx;
    }
    
    return count;
}

/**
 * @brief 评估位置得分
 * 
 * 评估在指定位置落子的价值得分，用于 AI 决策。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param row 行坐标
 * @param col 列坐标
 * @param piece 棋子类型
 * @return 位置得分
 */
static int evaluate_position(GomokuGame *game, int row, int col, GomokuPiece piece)
{
    /* 总得分 */
    int score = 0;
    
    /* 四个检查方向 */
    int directions[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    
    /* 循环变量 */
    int d;
    
    /* 遍历四个方向 */
    for (d = 0; d < 4; d++) {
        int dx = directions[d][0];
        int dy = directions[d][1];
        
        /* 计算该方向上的连续棋子数 */
        /* 总数 = 1（当前位置）+ 正方向连续数 + 反方向连续数 */
        int count = 1 + count_consecutive(game, row, col, dx, dy, piece) +
                    count_consecutive(game, row, col, -dx, -dy, piece);
        
        /* 根据连续数计算得分 */
        if (count >= 5) score += 100000;   /* 五连：必胜 */
        else if (count == 4) score += 10000;  /* 四连：威胁很大 */
        else if (count == 3) score += 1000;   /* 三连：有威胁 */
        else if (count == 2) score += 100;    /* 二连：一般 */
        else if (count == 1) score += 10;     /* 单子：基本分 */
    }
    
    return score;
}

/**
 * @brief AI 计算最佳落子位置
 * 
 * 使用评估函数计算每个空位的得分，选择得分最高的位置落子。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param row 输出参数，最佳落子行坐标
 * @param col 输出参数，最佳落子列坐标
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int gomoku_ai_move(GomokuGame *game, int *row, int *col)
{
    /* 最佳得分 */
    int best_score = -1;
    
    /* 最佳位置 */
    int best_row = -1;
    int best_col = -1;
    
    /* 循环变量 */
    int i, j;
    
    /* 遍历棋盘上所有位置 */
    for (i = 0; i < GOMOKU_BOARD_SIZE; i++) {
        for (j = 0; j < GOMOKU_BOARD_SIZE; j++) {
            /* 只考虑空位 */
            if (game->board[i][j] == GOMOKU_EMPTY) {
                /* 检查周围是否有棋子（优化：跳过远离已有棋子的位置） */
                int has_neighbor = 0;
                int di, dj;
                
                /* 检查 5x5 范围内是否有棋子 */
                for (di = -2; di <= 2 && !has_neighbor; di++) {
                    for (dj = -2; dj <= 2; dj++) {
                        int ni = i + di;
                        int nj = j + dj;
                        
                        /* 如果邻居位置有棋子 */
                        if (ni >= 0 && ni < GOMOKU_BOARD_SIZE &&
                            nj >= 0 && nj < GOMOKU_BOARD_SIZE &&
                            game->board[ni][nj] != GOMOKU_EMPTY) {
                            has_neighbor = 1;
                            break;
                        }
                    }
                }
                
                /* 如果周围没有棋子且棋盘上已有棋子，跳过此位置 */
                if (!has_neighbor && game->history_count > 0) {
                    continue;
                }
                
                /* 计算进攻得分（AI 落子的价值） */
                game->board[i][j] = GOMOKU_WHITE;
                int attack_score = evaluate_position(game, i, j, GOMOKU_WHITE);
                game->board[i][j] = GOMOKU_EMPTY;
                
                /* 计算防守得分（阻止玩家落子的价值） */
                game->board[i][j] = GOMOKU_BLACK;
                int defense_score = evaluate_position(game, i, j, GOMOKU_BLACK);
                game->board[i][j] = GOMOKU_EMPTY;
                
                /* 总得分 = 进攻得分 + 防守得分 */
                int total_score = attack_score + defense_score;
                
                /* 根据难度添加随机因素 */
                if (game->ai_level == GOMOKU_AI_EASY) {
                    /* 简单难度：添加较大随机因素 */
                    total_score += (rand() % 100);
                } else if (game->ai_level == GOMOKU_AI_MEDIUM) {
                    /* 中等难度：添加较小随机因素 */
                    total_score += (rand() % 20);
                }
                /* 困难难度：不添加随机因素 */
                
                /* 更新最佳位置 */
                if (total_score > best_score) {
                    best_score = total_score;
                    best_row = i;
                    best_col = j;
                }
            }
        }
    }
    
    /* 如果找到了有效位置 */
    if (best_row >= 0 && best_col >= 0) {
        *row = best_row;
        *col = best_col;
        return SUCCESS;
    }
    
    /* 如果没有找到合适位置，选择第一个空位 */
    for (i = 0; i < GOMOKU_BOARD_SIZE; i++) {
        for (j = 0; j < GOMOKU_BOARD_SIZE; j++) {
            if (game->board[i][j] == GOMOKU_EMPTY) {
                *row = i;
                *col = j;
                return SUCCESS;
            }
        }
    }
    
    return FAILURE;
}

/**
 * @brief 设置游戏模式
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param mode 游戏模式（PvP 或 PvE）
 * @return 成功返回 SUCCESS
 */
int gomoku_set_mode(GomokuGame *game, GomokuMode mode)
{
    game->mode = mode;
    return SUCCESS;
}

/**
 * @brief 设置 AI 难度
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param level AI 难度等级
 * @return 成功返回 SUCCESS
 */
int gomoku_set_ai_level(GomokuGame *game, GomokuAILevel level)
{
    game->ai_level = level;
    return SUCCESS;
}

/**
 * @brief 处理触摸事件
 * 
 * 根据触摸位置处理相应的游戏操作。
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param x 触摸点 X 坐标
 * @param y 触摸点 Y 坐标
 * @param pressed 是否按下
 * @param released 是否释放
 * @return 返回 1 表示事件已处理，-1 表示返回主菜单，0 表示未处理
 */
int gomoku_handle_touch(GomokuGame *game, int x, int y, int pressed, int released)
{
    /* 只在释放时处理触摸事件 */
    if (!released) {
        return 0;
    }
    
    /* 检查是否点击了顶部按钮区域 */
    if (y >= 10 && y <= 40) {
        /* 检查是否点击了悔棋按钮 */
        if (x >= SCREEN_WIDTH - 180 && x <= SCREEN_WIDTH - 100) {
            gomoku_undo(game);
            return 1;
        }
        
        /* 检查是否点击了返回按钮 */
        if (x >= SCREEN_WIDTH - 90 && x <= SCREEN_WIDTH - 10) {
            return -1;  /* 返回主菜单 */
        }
    }
    
    /* 如果游戏正在进行中 */
    if (game->state == GOMOKU_GAME_PLAYING) {
        /* 计算点击的棋盘坐标 */
        int col = (x - GOMOKU_BOARD_X + GOMOKU_CELL_SIZE / 2) / GOMOKU_CELL_SIZE;
        int row = (y - GOMOKU_BOARD_Y + GOMOKU_CELL_SIZE / 2) / GOMOKU_CELL_SIZE;
        
        /* 检查坐标是否在有效范围内 */
        if (row >= 0 && row < GOMOKU_BOARD_SIZE && 
            col >= 0 && col < GOMOKU_BOARD_SIZE) {
            /* 根据游戏模式处理落子 */
            if (game->mode == GOMOKU_MODE_PVP || game->current_player == GOMOKU_BLACK) {
                /* 玩家对战模式或人机模式中玩家回合 */
                gomoku_place_piece(game, row, col);
            }
            return 1;
        }
    } else if (game->state == GOMOKU_GAME_OVER) {
        /* 游戏结束时点击任意位置重新开始 */
        gomoku_reset(game);
        return 1;
    }
    
    return 0;
}

/**
 * @brief 检查落子是否有效
 * 
 * @param game 指向 GomokuGame 结构体的指针
 * @param row 行坐标
 * @param col 列坐标
 * @return 有效返回 1，无效返回 0
 */
int gomoku_is_valid_move(GomokuGame *game, int row, int col)
{
    /* 检查坐标是否在有效范围内 */
    if (row < 0 || row >= GOMOKU_BOARD_SIZE || 
        col < 0 || col >= GOMOKU_BOARD_SIZE) {
        return 0;
    }
    
    /* 检查该位置是否为空 */
    return game->board[row][col] == GOMOKU_EMPTY;
}
