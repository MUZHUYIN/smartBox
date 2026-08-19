/**
 * @file ui.h
 * @brief 用户界面管理模块头文件
 * 
 * 本文件定义了用户界面相关的数据结构和函数接口。
 * 
 * 功能特性：
 * - 主菜单界面管理
 * - 按钮控件管理
 * - 控制按钮（播放、暂停、停止等）
 * - 触摸事件处理
 */

#ifndef _UI_H_
#define _UI_H_

#include "common.h"
#include "framebuffer.h"
#include "touch.h"

/* ==============================================================================
 * 宏定义
 * ============================================================================== */

/** @brief 最大文本长度 */
#define UI_MAX_TEXT_LEN 32

/* ==============================================================================
 * 主菜单按钮索引枚举
 * ============================================================================== */

/**
 * @brief 主菜单按钮索引枚举
 */
typedef enum {
    UI_BTN_MUSIC = 0,       /* 音乐播放器按钮 */
    UI_BTN_VIDEO,           /* 视频播放器按钮 */
    UI_BTN_ALBUM,           /* 电子相册按钮 */
    UI_BTN_GOMOKU,          /* 五子棋按钮 */
    UI_BTN_AIRPLANE,        /* 飞机大战按钮 */
    UI_BTN_EXIT,            /* 退出按钮 */
    UI_BTN_COUNT            /* 按钮总数 */
} UIMainButtonIndex;

/* ==============================================================================
 * 控制按钮索引枚举
 * ============================================================================== */

/**
 * @brief 控制按钮索引枚举
 */
typedef enum {
    UI_CTRL_PLAY = 0,       /* 播放按钮 */
    UI_CTRL_PAUSE,          /* 暂停按钮 */
    UI_CTRL_STOP,           /* 停止按钮 */
    UI_CTRL_PREV,           /* 上一曲按钮 */
    UI_CTRL_NEXT,           /* 下一曲按钮 */
    UI_CTRL_BACK,           /* 返回按钮 */
    UI_CTRL_BTN_COUNT       /* 按钮总数 */
} UICtrlButtonIndex;

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 按钮结构体
 */
typedef struct {
    char text[UI_MAX_TEXT_LEN];     /* 按钮文本 */
    int x;                          /* 左上角 X 坐标 */
    int y;                          /* 左上角 Y 坐标 */
    int width;                      /* 按钮宽度 */
    int height;                     /* 按钮高度 */
    unsigned int bg_color;          /* 背景颜色 */
    unsigned int border_color;      /* 边框颜色 */
    unsigned int hover_color;       /* 悬停颜色 */
    int is_hover;                   /* 是否悬停 */
    int is_pressed;                 /* 是否按下 */
} UIButton;

/**
 * @brief 用户界面管理器结构体
 */
typedef struct {
    FrameBuffer *fb;                /* 帧缓冲区指针 */
    UIButton main_buttons[UI_BTN_COUNT];    /* 主菜单按钮数组 */
    UIButton ctrl_buttons[UI_CTRL_BTN_COUNT]; /* 控制按钮数组 */
    int touch_fd;                   /* 触摸设备文件描述符 */
    int running;                    /* 运行标志 */
} UIManager;

/* ==============================================================================
 * 初始化和销毁函数
 * ============================================================================== */

int ui_init(UIManager *ui, FrameBuffer *fb);
void ui_destroy(UIManager *ui);

/* ==============================================================================
 * 绘制函数
 * ============================================================================== */

void ui_draw_button(UIManager *ui, UIButton *btn);
void ui_draw_button_highlight(UIManager *ui, UIButton *btn);
void ui_draw_main_menu(UIManager *ui);

/* ==============================================================================
 * 事件处理函数
 * ============================================================================== */

int ui_check_button_click(UIManager *ui, int x, int y);
int ui_check_ctrl_button_click(UIManager *ui, int x, int y);
void* ui_touch_handler(void *arg);
int ui_get_touch_pos(int *x, int *y);

/* ==============================================================================
 * 界面绘制函数
 * ============================================================================== */

void ui_draw_player_interface(UIManager *ui, const char *title, const char *status, int progress);
void ui_draw_album_interface(UIManager *ui, int page, int total, int image_count);
void ui_draw_game_interface(UIManager *ui, const char *game_name, const char *status);
void ui_draw_game_over(UIManager *ui, const char *game_name, int score);
void ui_draw_back_button(UIManager *ui);
void ui_draw_volume_bar(UIManager *ui, int volume);
void ui_draw_info_text(UIManager *ui, const char *text, int y);

#endif /* _UI_H_ */
