/**
 * @file ui.c
 * @brief 用户界面管理模块实现
 * 
 * 本文件实现了应用程序的用户界面功能，包括：
 * - 主菜单界面绘制
 * - 按钮控件管理
 * - 播放器控制界面
 * - 相册界面
 * - 游戏界面
 * - 触摸事件处理
 * 
 * 界面元素：
 * - 主菜单按钮（音乐播放器、视频播放器、相册、五子棋、飞机大战、退出）
 * - 控制按钮（播放、暂停、停止、上一曲、下一曲、返回）
 * - 进度条、音量条等控件
 */

#include "ui.h"      /* 用户界面头文件，包含数据结构定义和函数声明 */
#include "touch.h"   /* 触摸设备头文件，包含触摸事件处理 */

/* 颜色宏定义 */
#define COLOR_BG            0xFF1A1A2E    /* 背景颜色：深蓝色 */
#define COLOR_BTN           0xFF16213E    /* 按钮背景颜色：深蓝灰色 */
#define COLOR_BTN_HOVER     0xFF0F3460    /* 按钮悬停颜色：蓝色 */
#define COLOR_BTN_PRESSED   0xFF0A2647    /* 按钮按下颜色：深蓝色 */
#define COLOR_TEXT          0xFFFFFFFF    /* 文字颜色：白色 */
#define COLOR_ACCENT        0xFFE94560    /* 强调颜色：粉红色 */
#define COLOR_PROGRESS_BG   0xFF333333    /* 进度条背景颜色：深灰色 */
#define COLOR_PROGRESS_FG   0xFFE94560    /* 进度条前景颜色：粉红色 */
#define COLOR_VOLUME_BG     0xFF2D2D44    /* 音量条背景颜色：深紫色 */
#define COLOR_VOLUME_FG     0xFF4ECDC4    /* 音量条前景颜色：青色 */

/**
 * @brief 初始化主菜单按钮
 * 
 * 创建并配置主菜单中的所有按钮，包括位置、大小、颜色和文本。
 * 按钮包括：音乐播放器、视频播放器、相册、五子棋、飞机大战、退出。
 * 
 * @param ui 指向 UIManager 结构体的指针
 */
static void init_main_buttons(UIManager *ui)
{
    /* 按钮宽度 */
    int btn_width = 200;
    
    /* 按钮高度 */
    int btn_height = 50;
    
    /* 计算按钮起始 X 坐标（水平居中） */
    int start_x = (SCREEN_WIDTH - btn_width) / 2;
    
    /* 按钮起始 Y 坐标 */
    int start_y = 80;
    
    /* 按钮之间的垂直间距 */
    int gap = 60;
    
    /* === 音乐播放器按钮 === */
    strncpy(ui->main_buttons[UI_BTN_MUSIC].text, "Music Player", UI_MAX_TEXT_LEN - 1);
    ui->main_buttons[UI_BTN_MUSIC].x = start_x;
    ui->main_buttons[UI_BTN_MUSIC].y = start_y;
    ui->main_buttons[UI_BTN_MUSIC].width = btn_width;
    ui->main_buttons[UI_BTN_MUSIC].height = btn_height;
    ui->main_buttons[UI_BTN_MUSIC].bg_color = COLOR_BTN;
    ui->main_buttons[UI_BTN_MUSIC].border_color = COLOR_ACCENT;
    ui->main_buttons[UI_BTN_MUSIC].hover_color = COLOR_BTN_HOVER;
    ui->main_buttons[UI_BTN_MUSIC].is_hover = 0;
    ui->main_buttons[UI_BTN_MUSIC].is_pressed = 0;
    
    /* === 视频播放器按钮 === */
    strncpy(ui->main_buttons[UI_BTN_VIDEO].text, "Video Player", UI_MAX_TEXT_LEN - 1);
    ui->main_buttons[UI_BTN_VIDEO].x = start_x;
    ui->main_buttons[UI_BTN_VIDEO].y = start_y + gap;
    ui->main_buttons[UI_BTN_VIDEO].width = btn_width;
    ui->main_buttons[UI_BTN_VIDEO].height = btn_height;
    ui->main_buttons[UI_BTN_VIDEO].bg_color = COLOR_BTN;
    ui->main_buttons[UI_BTN_VIDEO].border_color = COLOR_ACCENT;
    ui->main_buttons[UI_BTN_VIDEO].hover_color = COLOR_BTN_HOVER;
    ui->main_buttons[UI_BTN_VIDEO].is_hover = 0;
    ui->main_buttons[UI_BTN_VIDEO].is_pressed = 0;
    
    /* === 电子相册按钮 === */
    strncpy(ui->main_buttons[UI_BTN_ALBUM].text, "Photo Album", UI_MAX_TEXT_LEN - 1);
    ui->main_buttons[UI_BTN_ALBUM].x = start_x;
    ui->main_buttons[UI_BTN_ALBUM].y = start_y + gap * 2;
    ui->main_buttons[UI_BTN_ALBUM].width = btn_width;
    ui->main_buttons[UI_BTN_ALBUM].height = btn_height;
    ui->main_buttons[UI_BTN_ALBUM].bg_color = COLOR_BTN;
    ui->main_buttons[UI_BTN_ALBUM].border_color = COLOR_ACCENT;
    ui->main_buttons[UI_BTN_ALBUM].hover_color = COLOR_BTN_HOVER;
    ui->main_buttons[UI_BTN_ALBUM].is_hover = 0;
    ui->main_buttons[UI_BTN_ALBUM].is_pressed = 0;
    
    /* === 五子棋游戏按钮 === */
    strncpy(ui->main_buttons[UI_BTN_GOMOKU].text, "Gomoku Game", UI_MAX_TEXT_LEN - 1);
    ui->main_buttons[UI_BTN_GOMOKU].x = start_x;
    ui->main_buttons[UI_BTN_GOMOKU].y = start_y + gap * 3;
    ui->main_buttons[UI_BTN_GOMOKU].width = btn_width;
    ui->main_buttons[UI_BTN_GOMOKU].height = btn_height;
    ui->main_buttons[UI_BTN_GOMOKU].bg_color = COLOR_BTN;
    ui->main_buttons[UI_BTN_GOMOKU].border_color = COLOR_ACCENT;
    ui->main_buttons[UI_BTN_GOMOKU].hover_color = COLOR_BTN_HOVER;
    ui->main_buttons[UI_BTN_GOMOKU].is_hover = 0;
    ui->main_buttons[UI_BTN_GOMOKU].is_pressed = 0;
    
    /* === 飞机大战游戏按钮 === */
    strncpy(ui->main_buttons[UI_BTN_AIRPLANE].text, "Airplane Game", UI_MAX_TEXT_LEN - 1);
    ui->main_buttons[UI_BTN_AIRPLANE].x = start_x;
    ui->main_buttons[UI_BTN_AIRPLANE].y = start_y + gap * 4;
    ui->main_buttons[UI_BTN_AIRPLANE].width = btn_width;
    ui->main_buttons[UI_BTN_AIRPLANE].height = btn_height;
    ui->main_buttons[UI_BTN_AIRPLANE].bg_color = COLOR_BTN;
    ui->main_buttons[UI_BTN_AIRPLANE].border_color = COLOR_ACCENT;
    ui->main_buttons[UI_BTN_AIRPLANE].hover_color = COLOR_BTN_HOVER;
    ui->main_buttons[UI_BTN_AIRPLANE].is_hover = 0;
    ui->main_buttons[UI_BTN_AIRPLANE].is_pressed = 0;
    
    /* === 退出按钮 === */
    strncpy(ui->main_buttons[UI_BTN_EXIT].text, "Exit", UI_MAX_TEXT_LEN - 1);
    ui->main_buttons[UI_BTN_EXIT].x = start_x;
    ui->main_buttons[UI_BTN_EXIT].y = start_y + gap * 5;
    ui->main_buttons[UI_BTN_EXIT].width = btn_width;
    ui->main_buttons[UI_BTN_EXIT].height = btn_height;
    /* 退出按钮使用不同的颜色方案（红色系） */
    ui->main_buttons[UI_BTN_EXIT].bg_color = COLOR_ACCENT;
    ui->main_buttons[UI_BTN_EXIT].border_color = 0xFFFF6B6B;
    ui->main_buttons[UI_BTN_EXIT].hover_color = 0xFFFF6B6B;
    ui->main_buttons[UI_BTN_EXIT].is_hover = 0;
    ui->main_buttons[UI_BTN_EXIT].is_pressed = 0;
}

/**
 * @brief 初始化控制按钮
 * 
 * 创建并配置播放器控制按钮，包括播放、暂停、停止、上一曲、下一曲、返回。
 * 
 * @param ui 指向 UIManager 结构体的指针
 */
static void init_ctrl_buttons(UIManager *ui)
{
    /* 按钮宽度 */
    int btn_width = 70;
    
    /* 按钮高度 */
    int btn_height = 40;
    
    /* 按钮起始 X 坐标 */
    int start_x = 50;
    
    /* 按钮 Y 坐标（屏幕底部） */
    int y = SCREEN_HEIGHT - 60;
    
    /* 按钮之间的水平间距 */
    int gap = 80;
    
    /* === 播放按钮 === */
    strncpy(ui->ctrl_buttons[UI_CTRL_PLAY].text, "Play", UI_MAX_TEXT_LEN - 1);
    ui->ctrl_buttons[UI_CTRL_PLAY].x = start_x;
    ui->ctrl_buttons[UI_CTRL_PLAY].y = y;
    ui->ctrl_buttons[UI_CTRL_PLAY].width = btn_width;
    ui->ctrl_buttons[UI_CTRL_PLAY].height = btn_height;
    ui->ctrl_buttons[UI_CTRL_PLAY].bg_color = COLOR_BTN;
    ui->ctrl_buttons[UI_CTRL_PLAY].border_color = COLOR_ACCENT;
    ui->ctrl_buttons[UI_CTRL_PLAY].hover_color = COLOR_BTN_HOVER;
    
    /* === 暂停按钮 === */
    strncpy(ui->ctrl_buttons[UI_CTRL_PAUSE].text, "Pause", UI_MAX_TEXT_LEN - 1);
    ui->ctrl_buttons[UI_CTRL_PAUSE].x = start_x + gap;
    ui->ctrl_buttons[UI_CTRL_PAUSE].y = y;
    ui->ctrl_buttons[UI_CTRL_PAUSE].width = btn_width;
    ui->ctrl_buttons[UI_CTRL_PAUSE].height = btn_height;
    ui->ctrl_buttons[UI_CTRL_PAUSE].bg_color = COLOR_BTN;
    ui->ctrl_buttons[UI_CTRL_PAUSE].border_color = COLOR_ACCENT;
    ui->ctrl_buttons[UI_CTRL_PAUSE].hover_color = COLOR_BTN_HOVER;
    
    /* === 停止按钮 === */
    strncpy(ui->ctrl_buttons[UI_CTRL_STOP].text, "Stop", UI_MAX_TEXT_LEN - 1);
    ui->ctrl_buttons[UI_CTRL_STOP].x = start_x + gap * 2;
    ui->ctrl_buttons[UI_CTRL_STOP].y = y;
    ui->ctrl_buttons[UI_CTRL_STOP].width = btn_width;
    ui->ctrl_buttons[UI_CTRL_STOP].height = btn_height;
    ui->ctrl_buttons[UI_CTRL_STOP].bg_color = COLOR_BTN;
    ui->ctrl_buttons[UI_CTRL_STOP].border_color = COLOR_ACCENT;
    ui->ctrl_buttons[UI_CTRL_STOP].hover_color = COLOR_BTN_HOVER;
    
    /* === 上一曲按钮 === */
    strncpy(ui->ctrl_buttons[UI_CTRL_PREV].text, "Prev", UI_MAX_TEXT_LEN - 1);
    ui->ctrl_buttons[UI_CTRL_PREV].x = start_x + gap * 3;
    ui->ctrl_buttons[UI_CTRL_PREV].y = y;
    ui->ctrl_buttons[UI_CTRL_PREV].width = btn_width;
    ui->ctrl_buttons[UI_CTRL_PREV].height = btn_height;
    ui->ctrl_buttons[UI_CTRL_PREV].bg_color = COLOR_BTN;
    ui->ctrl_buttons[UI_CTRL_PREV].border_color = COLOR_ACCENT;
    ui->ctrl_buttons[UI_CTRL_PREV].hover_color = COLOR_BTN_HOVER;
    
    /* === 下一曲按钮 === */
    strncpy(ui->ctrl_buttons[UI_CTRL_NEXT].text, "Next", UI_MAX_TEXT_LEN - 1);
    ui->ctrl_buttons[UI_CTRL_NEXT].x = start_x + gap * 4;
    ui->ctrl_buttons[UI_CTRL_NEXT].y = y;
    ui->ctrl_buttons[UI_CTRL_NEXT].width = btn_width;
    ui->ctrl_buttons[UI_CTRL_NEXT].height = btn_height;
    ui->ctrl_buttons[UI_CTRL_NEXT].bg_color = COLOR_BTN;
    ui->ctrl_buttons[UI_CTRL_NEXT].border_color = COLOR_ACCENT;
    ui->ctrl_buttons[UI_CTRL_NEXT].hover_color = COLOR_BTN_HOVER;
    
    /* === 返回按钮 === */
    strncpy(ui->ctrl_buttons[UI_CTRL_BACK].text, "Back", UI_MAX_TEXT_LEN - 1);
    ui->ctrl_buttons[UI_CTRL_BACK].x = start_x + gap * 5;
    ui->ctrl_buttons[UI_CTRL_BACK].y = y;
    ui->ctrl_buttons[UI_CTRL_BACK].width = btn_width;
    ui->ctrl_buttons[UI_CTRL_BACK].height = btn_height;
    /* 返回按钮使用红色系 */
    ui->ctrl_buttons[UI_CTRL_BACK].bg_color = COLOR_ACCENT;
    ui->ctrl_buttons[UI_CTRL_BACK].border_color = 0xFFFF6B6B;
    ui->ctrl_buttons[UI_CTRL_BACK].hover_color = 0xFFFF6B6B;
}

/**
 * @brief 初始化用户界面管理器
 * 
 * 初始化 UI 管理器结构体，创建按钮，打开触摸设备。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param fb 指向 FrameBuffer 结构体的指针
 * @return 成功返回 SUCCESS
 */
int ui_init(UIManager *ui, FrameBuffer *fb)
{
    /* 将整个结构体清零 */
    memset(ui, 0, sizeof(UIManager));
    
    /* 设置帧缓冲区指针 */
    ui->fb = fb;
    
    /* 设置运行标志 */
    ui->running = TRUE;
    
    /* 初始化主菜单按钮 */
    init_main_buttons(ui);
    
    /* 初始化控制按钮 */
    init_ctrl_buttons(ui);
    
    /* 打开触摸设备（非阻塞模式） */
    ui->touch_fd = open(TOUCH_DEVICE, O_RDONLY | O_NONBLOCK);
    
    /* 如果打开失败，打印错误信息 */
    if (ui->touch_fd < 0) {
        perror("open touch device");
    }
    
    return SUCCESS;
}

/**
 * @brief 销毁用户界面管理器
 * 
 * 停止 UI 运行，关闭触摸设备。
 * 
 * @param ui 指向 UIManager 结构体的指针
 */
void ui_destroy(UIManager *ui)
{
    /* 设置运行标志为 FALSE */
    ui->running = FALSE;
    
    /* 如果触摸设备已打开，关闭它 */
    if (ui->touch_fd >= 0) {
        close(ui->touch_fd);
    }
}

/**
 * @brief 绘制按钮
 * 
 * 根据按钮状态（正常、悬停、按下）绘制按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param btn 指向 UIButton 结构体的指针
 */
void ui_draw_button(UIManager *ui, UIButton *btn)
{
    /* 默认使用背景颜色 */
    unsigned int color = btn->bg_color;
    
    /* 根据按钮状态选择颜色 */
    if (btn->is_pressed) {
        /* 按下状态：使用按下颜色 */
        color = COLOR_BTN_PRESSED;
    } else if (btn->is_hover) {
        /* 悬停状态：使用悬停颜色 */
        color = btn->hover_color;
    }
    
    /* 绘制按钮背景 */
    fb_draw_rect_fill(ui->fb, btn->x, btn->y, btn->width, btn->height, color);
    
    /* 绘制按钮边框 */
    fb_draw_rect(ui->fb, btn->x, btn->y, btn->width, btn->height, btn->border_color);
    
    /* 计算文本位置（居中） */
    int text_len = strlen(btn->text);
    int text_x = btn->x + (btn->width - text_len * FONT_WIDTH) / 2;
    int text_y = btn->y + (btn->height - FONT_HEIGHT) / 2;
    
    /* 绘制按钮文本 */
    fb_draw_string(ui->fb, text_x, text_y, btn->text, COLOR_TEXT);
}

/**
 * @brief 绘制高亮按钮
 * 
 * 绘制带有高亮边框的按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param btn 指向 UIButton 结构体的指针
 */
void ui_draw_button_highlight(UIManager *ui, UIButton *btn)
{
    /* 绘制高亮背景（比按钮大 2 像素） */
    fb_draw_rect_fill(ui->fb, btn->x - 2, btn->y - 2, btn->width + 4, btn->height + 4, COLOR_ACCENT);
    
    /* 绘制按钮本身 */
    ui_draw_button(ui, btn);
}

/**
 * @brief 绘制主菜单界面
 * 
 * 清屏，绘制标题和所有主菜单按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 */
void ui_draw_main_menu(UIManager *ui)
{
    /* 清屏，使用背景色 */
    fb_clear(ui->fb, COLOR_BG);
    
    /* 绘制应用标题 */
    fb_draw_string_centered(ui->fb, 20, "SmartBox", COLOR_ACCENT);
    
    /* 绘制副标题 */
    fb_draw_string_centered(ui->fb, 40, "ARM Linux Application", COLOR_TEXT);
    
    /* 循环变量 */
    int i;
    
    /* 绘制所有主菜单按钮 */
    for (i = 0; i < UI_BTN_COUNT; i++) {
        ui_draw_button(ui, &ui->main_buttons[i]);
    }
}

/**
 * @brief 检查主菜单按钮点击
 * 
 * 根据触摸坐标判断点击了哪个主菜单按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param x 触摸点 X 坐标
 * @param y 触摸点 Y 坐标
 * @return 按钮索引，无效返回 -1
 */
int ui_check_button_click(UIManager *ui, int x, int y)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有主菜单按钮 */
    for (i = 0; i < UI_BTN_COUNT; i++) {
        /* 获取按钮指针 */
        UIButton *btn = &ui->main_buttons[i];
        
        /* 检查触摸点是否在按钮区域内 */
        if (x >= btn->x && x < btn->x + btn->width &&
            y >= btn->y && y < btn->y + btn->height) {
            return i;  /* 返回按钮索引 */
        }
    }
    
    return -1;  /* 未点击任何按钮 */
}

/**
 * @brief 检查控制按钮点击
 * 
 * 根据触摸坐标判断点击了哪个控制按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param x 触摸点 X 坐标
 * @param y 触摸点 Y 坐标
 * @return 按钮索引，无效返回 -1
 */
int ui_check_ctrl_button_click(UIManager *ui, int x, int y)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有控制按钮 */
    for (i = 0; i < UI_CTRL_BTN_COUNT; i++) {
        /* 获取按钮指针 */
        UIButton *btn = &ui->ctrl_buttons[i];
        
        /* 检查触摸点是否在按钮区域内 */
        if (x >= btn->x && x < btn->x + btn->width &&
            y >= btn->y && y < btn->y + btn->height) {
            return i;  /* 返回按钮索引 */
        }
    }
    
    return -1;  /* 未点击任何按钮 */
}

/**
 * @brief 触摸处理线程
 * 
 * 持续读取触摸事件，更新按钮的悬停状态。
 * 
 * @param arg 指向 UIManager 结构体的指针（void* 类型）
 * @return 线程返回值（NULL）
 */
void* ui_touch_handler(void *arg)
{
    /* 将参数转换为 UIManager 指针 */
    UIManager *ui = (UIManager*)arg;
    
    /* 触摸设备结构体 */
    TouchDevice touch;
    
    /* 触摸事件结构体 */
    TouchEvent event;
    
    /* 初始化触摸设备 */
    if (touch_init(&touch) != SUCCESS) {
        return NULL;
    }
    
    /* 主循环 */
    while (ui->running) {
        /* 读取触摸事件 */
        if (touch_read(&touch, &event) == SUCCESS) {
            /* 循环变量 */
            int i;
            
            /* 遍历所有按钮，更新悬停状态 */
            for (i = 0; i < UI_BTN_COUNT; i++) {
                /* 获取按钮指针 */
                UIButton *btn = &ui->main_buttons[i];
                
                /* 检查触摸点是否在按钮区域内 */
                if (event.x >= btn->x && event.x < btn->x + btn->width &&
                    event.y >= btn->y && event.y < btn->y + btn->height) {
                    /* 在按钮区域内，设置悬停状态 */
                    btn->is_hover = 1;
                } else {
                    /* 不在按钮区域内，清除悬停状态 */
                    btn->is_hover = 0;
                }
            }
        }
        
        /* 休眠 10 毫秒 */
        usleep(10000);
    }
    
    /* 销毁触摸设备 */
    touch_destroy(&touch);
    
    return NULL;
}

/**
 * @brief 获取触摸位置
 * 
 * 初始化触摸设备，读取当前触摸位置。
 * 
 * @param x 输出参数，触摸点 X 坐标
 * @param y 输出参数，触摸点 Y 坐标
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int ui_get_touch_pos(int *x, int *y)
{
    /* 触摸设备结构体 */
    TouchDevice touch;
    
    /* 初始化触摸设备 */
    if (touch_init(&touch) != SUCCESS) {
        return FAILURE;
    }
    
    /* 获取触摸位置 */
    int ret = touch_get_pos(&touch, x, y);
    
    /* 销毁触摸设备 */
    touch_destroy(&touch);
    
    return ret;
}

/**
 * @brief 绘制播放器界面
 * 
 * 绘制媒体播放器的完整界面，包括标题、状态、进度条和控制按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param title 当前播放媒体的标题
 * @param status 播放状态文本
 * @param progress 播放进度（0-100）
 */
void ui_draw_player_interface(UIManager *ui, const char *title, const char *status, int progress)
{
    /* 清屏 */
    fb_clear(ui->fb, COLOR_BG);
    
    /* 绘制标题 */
    fb_draw_string_centered(ui->fb, 20, "Media Player", COLOR_ACCENT);
    
    /* 绘制内容区域背景 */
    fb_draw_rect_fill(ui->fb, 50, 60, SCREEN_WIDTH - 100, 200, COLOR_BTN);
    fb_draw_rect(ui->fb, 50, 60, SCREEN_WIDTH - 100, 200, COLOR_ACCENT);
    
    /* 如果有标题，绘制标题 */
    if (title != NULL) {
        int title_len = strlen(title);
        
        /* 如果标题过长，截断并添加省略号 */
        if (title_len > 30) {
            char short_title[32];
            strncpy(short_title, title, 28);
            short_title[28] = '.';
            short_title[29] = '.';
            short_title[30] = '.';
            short_title[31] = '\0';
            fb_draw_string_centered(ui->fb, 100, short_title, COLOR_TEXT);
        } else {
            fb_draw_string_centered(ui->fb, 100, title, COLOR_TEXT);
        }
    }
    
    /* 如果有状态文本，绘制状态 */
    if (status != NULL) {
        fb_draw_string_centered(ui->fb, 140, status, COLOR_TEXT);
    }
    
    /* 绘制进度条 */
    fb_draw_progress_bar(ui->fb, 80, 200, SCREEN_WIDTH - 160, 20, progress, 
                         COLOR_PROGRESS_BG, COLOR_PROGRESS_FG);
    
    /* 循环变量 */
    int i;
    
    /* 绘制所有控制按钮 */
    for (i = 0; i < UI_CTRL_BTN_COUNT; i++) {
        ui_draw_button(ui, &ui->ctrl_buttons[i]);
    }
}

/**
 * @brief 绘制相册界面
 * 
 * 绘制电子相册的界面，包括标题、页码信息和控制按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param page 当前页码
 * @param total 总页数
 * @param image_count 图片总数
 */
void ui_draw_album_interface(UIManager *ui, int page, int total, int image_count)
{
    /* 清屏 */
    fb_clear(ui->fb, COLOR_BG);
    
    /* 绘制标题 */
    fb_draw_string_centered(ui->fb, 10, "Photo Album", COLOR_ACCENT);
    
    /* 构建并绘制页码信息 */
    char info[64];
    snprintf(info, sizeof(info), "Page %d/%d - %d images", page + 1, total > 0 ? total : 1, image_count);
    fb_draw_string_centered(ui->fb, 30, info, COLOR_TEXT);
    
    /* 绘制控制按钮 */
    ui_draw_button(ui, &ui->ctrl_buttons[UI_CTRL_PREV]);
    ui_draw_button(ui, &ui->ctrl_buttons[UI_CTRL_NEXT]);
    ui_draw_button(ui, &ui->ctrl_buttons[UI_CTRL_BACK]);
}

/**
 * @brief 绘制游戏界面
 * 
 * 绘制游戏的通用界面元素，包括游戏名称、状态和返回按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param game_name 游戏名称
 * @param status 状态文本
 */
void ui_draw_game_interface(UIManager *ui, const char *game_name, const char *status)
{
    /* 如果有游戏名称，绘制它 */
    if (game_name != NULL) {
        fb_draw_string(ui->fb, 10, 10, game_name, COLOR_ACCENT);
    }
    
    /* 如果有状态文本，绘制它 */
    if (status != NULL) {
        fb_draw_string(ui->fb, 10, 30, status, COLOR_TEXT);
    }
    
    /* 绘制返回按钮 */
    ui_draw_button(ui, &ui->ctrl_buttons[UI_CTRL_BACK]);
}

/**
 * @brief 绘制游戏结束界面
 * 
 * 绘制游戏结束时的界面，包括游戏名称、最终得分和提示信息。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param game_name 游戏名称
 * @param score 最终得分
 */
void ui_draw_game_over(UIManager *ui, const char *game_name, int score)
{
    /* 清屏 */
    fb_clear(ui->fb, COLOR_BG);
    
    /* 构建并绘制游戏结束标题 */
    char text[64];
    snprintf(text, sizeof(text), "%s - Game Over", game_name ? game_name : "Game");
    fb_draw_string_centered(ui->fb, 100, text, COLOR_ACCENT);
    
    /* 构建并绘制最终得分 */
    snprintf(text, sizeof(text), "Final Score: %d", score);
    fb_draw_string_centered(ui->fb, 150, text, COLOR_TEXT);
    
    /* 绘制提示信息 */
    fb_draw_string_centered(ui->fb, 200, "Touch to return", COLOR_TEXT);
    
    /* 绘制返回按钮 */
    ui_draw_button(ui, &ui->ctrl_buttons[UI_CTRL_BACK]);
}

/**
 * @brief 绘制返回按钮
 * 
 * 单独绘制返回按钮。
 * 
 * @param ui 指向 UIManager 结构体的指针
 */
void ui_draw_back_button(UIManager *ui)
{
    ui_draw_button(ui, &ui->ctrl_buttons[UI_CTRL_BACK]);
}

/**
 * @brief 绘制音量条
 * 
 * 绘制音量指示条，显示当前音量百分比。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param volume 音量值（0-100）
 */
void ui_draw_volume_bar(UIManager *ui, int volume)
{
    /* 音量条位置和尺寸 */
    int bar_x = SCREEN_WIDTH - 150;
    int bar_y = 20;
    int bar_w = 130;
    int bar_h = 20;
    
    /* 绘制音量条背景 */
    fb_draw_rect_fill(ui->fb, bar_x, bar_y, bar_w, bar_h, COLOR_VOLUME_BG);
    
    /* 计算并绘制填充部分 */
    int fill_w = bar_w * volume / 100;
    fb_draw_rect_fill(ui->fb, bar_x, bar_y, fill_w, bar_h, COLOR_VOLUME_FG);
    
    /* 绘制音量条边框 */
    fb_draw_rect(ui->fb, bar_x, bar_y, bar_w, bar_h, COLOR_TEXT);
    
    /* 构建并绘制音量文本 */
    char vol_text[16];
    snprintf(vol_text, sizeof(vol_text), "Vol:%d%%", volume);
    fb_draw_string(ui->fb, bar_x + 5, bar_y + 2, vol_text, COLOR_TEXT);
}

/**
 * @brief 绘制信息文本
 * 
 * 在指定 Y 坐标居中绘制文本。
 * 
 * @param ui 指向 UIManager 结构体的指针
 * @param text 要绘制的文本
 * @param y Y 坐标
 */
void ui_draw_info_text(UIManager *ui, const char *text, int y)
{
    /* 如果文本不为空，绘制它 */
    if (text != NULL) {
        fb_draw_string_centered(ui->fb, y, text, COLOR_TEXT);
    }
}
