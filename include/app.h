/**
 * @file app.h
 * @brief 应用程序主模块头文件
 * 
 * 本文件定义了应用程序上下文和状态管理相关的数据结构。
 * 
 * 功能特性：
 * - 应用程序生命周期管理
 * - 多模块集成（播放器、相册、游戏）
 * - 应用状态切换
 * - 触摸事件分发
 */

#ifndef _APP_H_
#define _APP_H_

#include "common.h"
#include "framebuffer.h"
#include "touch.h"
#include "ui.h"
#include "player.h"
#include "album.h"
#include "gomoku.h"
#include "airplane.h"

/* ==============================================================================
 * 枚举类型定义
 * ============================================================================== */

/**
 * @brief 当前应用状态枚举
 */
typedef enum {
    APP_MAIN_MENU = 0,      /* 主菜单 */
    APP_MUSIC_PLAYER,       /* 音乐播放器 */
    APP_VIDEO_PLAYER,       /* 视频播放器 */
    APP_ALBUM,              /* 电子相册 */
    APP_GOMOKU,             /* 五子棋游戏 */
    APP_AIRPLANE            /* 飞机大战游戏 */
} AppCurrent;

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 应用程序上下文结构体
 * 
 * 封装了应用程序的所有状态和子模块。
 */
typedef struct AppContext {
    FrameBuffer fb;             /* 帧缓冲区 */
    TouchDevice touch;          /* 触摸设备 */
    UIManager ui;               /* 用户界面管理器 */
    MediaPlayer player;         /* 媒体播放器 */
    AlbumManager album;         /* 电子相册 */
    GomokuGame gomoku;          /* 五子棋游戏 */
    AirplaneGame airplane;      /* 飞机大战游戏 */
    AppCurrent current_app;     /* 当前应用 */
    int running;                /* 运行标志 */
} AppContext;

/* ==============================================================================
 * 初始化和销毁函数
 * ============================================================================== */

int app_init(AppContext *app);
void app_destroy(AppContext *app);

/* ==============================================================================
 * 主循环函数
 * ============================================================================== */

void app_run(AppContext *app);

/* ==============================================================================
 * 各应用运行函数
 * ============================================================================== */

void app_run_main_menu(AppContext *app);
void app_run_music_player(AppContext *app);
void app_run_video_player(AppContext *app);
void app_run_album(AppContext *app);
void app_run_gomoku(AppContext *app);
void app_run_airplane(AppContext *app);

#endif /* _APP_H_ */
