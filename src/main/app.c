/**
 * @file app.c
 * @brief 智能魔方应用盒子主程序入口
 * 
 * 本文件是整个应用的主入口和核心控制模块，包括：
 * - 应用程序初始化和销毁
 * - 主菜单界面管理
 * - 各功能模块的调度和切换
 * - 触摸事件分发
 * - 信号处理（优雅退出）
 * 
 * 应用模块包括：
 * - 音乐播放器（Music Player）
 * - 视频播放器（Video Player）
 * - 电子相册（Photo Album）
 * - 五子棋游戏（Gomoku Game）
 * - 飞机大战游戏（Airplane Game）
 * 
 * 技术要点：
 * - 使用信号处理实现优雅退出
 * - 使用状态机管理应用切换
 * - 支持 SDL2 和 Linux 帧缓冲区两种渲染模式
 */

#include "common.h"    /* 公共头文件，包含通用宏定义和数据类型 */
#include "app.h"       /* 应用程序头文件，包含 AppContext 结构体定义 */
#include "framebuffer.h" /* 帧缓冲区头文件，包含图形绘制函数 */
#include "touch.h"     /* 触摸设备头文件，包含触摸事件处理 */
#include "ui.h"        /* 用户界面头文件，包含界面绘制函数 */
#include "player.h"    /* 媒体播放器头文件 */
#include "album.h"     /* 电子相册头文件 */
#include "gomoku.h"    /* 五子棋游戏头文件 */
#include "airplane.h"  /* 飞机大战游戏头文件 */

#include <signal.h>    /* 信号处理头文件，提供 signal() 函数 */

/* 全局应用上下文指针，用于信号处理函数中访问应用状态 */
static AppContext *g_app_ptr = NULL;

/* 信号接收标志，用于标记是否收到终止信号 */
static volatile sig_atomic_t g_signal_received = 0;

/**
 * @brief 信号处理函数
 * 
 * 处理 SIGINT（Ctrl+C）和 SIGTERM 信号，实现优雅退出。
 * 当收到信号时，设置运行标志为 FALSE，通知主循环退出。
 * 
 * @param sig 收到的信号编号
 */
void signal_handler(int sig)
{
    /* 检查是否为终止信号 */
    if (sig == SIGINT || sig == SIGTERM) {
        /* 设置信号接收标志 */
        g_signal_received = 1;
        
        /* 打印信号接收信息 */
        printf("\nReceived signal %d, shutting down...\n", sig);
        
        /* 如果全局应用指针有效，设置运行标志为 FALSE */
        if (g_app_ptr != NULL) {
            g_app_ptr->running = FALSE;
        }
    }
}

/**
 * @brief 初始化应用程序上下文
 * 
 * 初始化所有子模块，包括帧缓冲区、UI、触摸设备、
 * 媒体播放器、电子相册、五子棋和飞机大战游戏。
 * 
 * @param app 指向 AppContext 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int app_init(AppContext *app)
{
    /* 将整个 AppContext 结构体清零 */
    memset(app, 0, sizeof(AppContext));
    
    /* 初始化帧缓冲区（图形显示设备） */
    if (fb_init(&app->fb) != SUCCESS) {
        printf("Failed to initialize framebuffer\n");
        return FAILURE;
    }
    
    /* 初始化用户界面模块 */
    if (ui_init(&app->ui, &app->fb) != SUCCESS) {
        printf("Failed to initialize UI\n");
        /* 初始化失败，销毁已创建的帧缓冲区 */
        fb_destroy(&app->fb);
        return FAILURE;
    }
    
    /* 初始化触摸设备 */
    if (touch_init(&app->touch) != SUCCESS) {
        printf("Failed to initialize touch device\n");
        /* 初始化失败，销毁已创建的资源 */
        ui_destroy(&app->ui);
        fb_destroy(&app->fb);
        return FAILURE;
    }
    
    /* 初始化媒体播放器 */
    if (player_init(&app->player) != SUCCESS) {
        printf("Failed to initialize player\n");
        /* 初始化失败，销毁已创建的资源 */
        touch_destroy(&app->touch);
        ui_destroy(&app->ui);
        fb_destroy(&app->fb);
        return FAILURE;
    }
    
    /* 设置播放器的帧缓冲区指针 */
    app->player.fb = &app->fb;
    
    /* 初始化电子相册 */
    if (album_init(&app->album, &app->fb) != SUCCESS) {
        printf("Failed to initialize album\n");
        /* 初始化失败，销毁已创建的资源 */
        player_destroy(&app->player);
        touch_destroy(&app->touch);
        ui_destroy(&app->ui);
        fb_destroy(&app->fb);
        return FAILURE;
    }
    
    /* 初始化五子棋游戏 */
    if (gomoku_init(&app->gomoku, &app->fb) != SUCCESS) {
        printf("Failed to initialize gomoku\n");
        /* 初始化失败，销毁已创建的资源 */
        album_destroy(&app->album);
        player_destroy(&app->player);
        touch_destroy(&app->touch);
        ui_destroy(&app->ui);
        fb_destroy(&app->fb);
        return FAILURE;
    }
    
    /* 初始化飞机大战游戏 */
    if (airplane_init(&app->airplane, &app->fb) != SUCCESS) {
        printf("Failed to initialize airplane\n");
        /* 初始化失败，销毁已创建的资源 */
        gomoku_destroy(&app->gomoku);
        album_destroy(&app->album);
        player_destroy(&app->player);
        touch_destroy(&app->touch);
        ui_destroy(&app->ui);
        fb_destroy(&app->fb);
        return FAILURE;
    }
    
    /* 设置运行标志为 TRUE */
    app->running = TRUE;
    
    /* 设置当前应用为主菜单 */
    app->current_app = APP_MAIN_MENU;
    
    /* 打印初始化成功信息 */
    printf("SmartBox initialized successfully\n");
    printf("Screen: %dx%d\n", app->fb.width, app->fb.height);
    
    return SUCCESS;
}

/**
 * @brief 销毁应用程序上下文
 * 
 * 按相反顺序销毁所有子模块，释放资源。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
void app_destroy(AppContext *app)
{
    /* 设置运行标志为 FALSE */
    app->running = FALSE;
    
    /* 销毁飞机大战游戏 */
    airplane_destroy(&app->airplane);
    
    /* 销毁五子棋游戏 */
    gomoku_destroy(&app->gomoku);
    
    /* 销毁电子相册 */
    album_destroy(&app->album);
    
    /* 销毁媒体播放器 */
    player_destroy(&app->player);
    
    /* 销毁触摸设备 */
    touch_destroy(&app->touch);
    
    /* 销毁用户界面 */
    ui_destroy(&app->ui);
    
    /* 销毁帧缓冲区 */
    fb_destroy(&app->fb);
    
    /* 打印销毁完成信息 */
    printf("SmartBox destroyed\n");
}

#ifdef USE_SDL2
/**
 * @brief 重置触摸状态（SDL2 版本）
 * 
 * 清除触摸事件的按下状态和坐标。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
static void app_reset_touch_state(AppContext *app)
{
    /* 清除按下标志 */
    app->touch.event.pressed = FALSE;
    
    /* 重置触摸坐标 */
    app->touch.event.x = 0;
    app->touch.event.y = 0;
}

/**
 * @brief 等待点击事件（SDL2 版本）
 * 
 * 阻塞等待用户点击屏幕，用于显示提示信息后等待用户确认。
 * 
 * @param app 指向 AppContext 结构体的指针
 * @return 成功返回 0，应用退出返回 -1
 */
static int app_wait_for_click(AppContext *app)
{
    /* 循环等待点击 */
    while (app->running) {
        /* 处理 SDL2 事件 */
        if (!fb_process_events(app)) {
            return -1;  /* 窗口关闭 */
        }
        
        /* 检查是否有触摸按下事件 */
        if (app->touch.event.pressed) {
            /* 重置触摸状态 */
            app_reset_touch_state(app);
            return 0;  /* 点击成功 */
        }
        
        /* 休眠 20 毫秒，避免 CPU 占用过高 */
        usleep(20000);
    }
    
    return -1;  /* 应用退出 */
}
#else
/**
 * @brief 等待点击事件（Linux 帧缓冲区版本）
 * 
 * 从触摸设备读取事件，等待用户点击。
 * 
 * @param app 指向 AppContext 结构体的指针
 * @return 成功返回 0，应用退出返回 -1
 */
static int app_wait_for_click(AppContext *app)
{
    /* 触摸事件结构体 */
    TouchEvent event;
    
    /* 循环等待点击 */
    while (app->running) {
        /* 从触摸设备读取事件 */
        if (touch_read(&app->touch, &event) == SUCCESS && event.pressed) {
            return 0;  /* 点击成功 */
        }
        
        /* 休眠 20 毫秒 */
        usleep(20000);
    }
    
    return -1;  /* 应用退出 */
}
#endif

/**
 * @brief 运行主菜单界面
 * 
 * 显示主菜单，处理用户选择，切换到相应的应用模块。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
void app_run_main_menu(AppContext *app)
{
    /* 重置触摸状态 */
    app_reset_touch_state(app);
    
    /* 绘制主菜单界面 */
    ui_draw_main_menu(&app->ui);
    
    /* 更新帧缓冲区显示 */
    fb_update(&app->fb);
    
    /* 主菜单循环 */
    while (app->running && app->current_app == APP_MAIN_MENU) {
#ifdef USE_SDL2
        /* SDL2 版本：处理 SDL 事件 */
        if (!fb_process_events(app)) {
            break;  /* 窗口关闭 */
        }
        
        /* 检查是否有触摸按下事件 */
        if (app->touch.event.pressed) {
            /* 检查点击了哪个按钮 */
            int btn = ui_check_button_click(&app->ui, app->touch.event.x, app->touch.event.y);
            
            /* 重置触摸状态 */
            app_reset_touch_state(app);
            
            /* 根据按钮切换应用 */
            if (btn >= 0) {
                switch (btn) {
                    case UI_BTN_MUSIC:    /* 音乐播放器按钮 */
                        app->current_app = APP_MUSIC_PLAYER;
                        break;
                    case UI_BTN_VIDEO:    /* 视频播放器按钮 */
                        app->current_app = APP_VIDEO_PLAYER;
                        break;
                    case UI_BTN_ALBUM:    /* 电子相册按钮 */
                        app->current_app = APP_ALBUM;
                        break;
                    case UI_BTN_GOMOKU:   /* 五子棋按钮 */
                        app->current_app = APP_GOMOKU;
                        break;
                    case UI_BTN_AIRPLANE: /* 飞机大战按钮 */
                        app->current_app = APP_AIRPLANE;
                        break;
                    case UI_BTN_EXIT:     /* 退出按钮 */
                        app->running = FALSE;
                        break;
                }
            }
        }
#else
        /* Linux 帧缓冲区版本：读取触摸事件 */
        TouchEvent event;
        if (touch_read(&app->touch, &event) == SUCCESS) {
            if (event.pressed) {
                /* 检查点击了哪个按钮 */
                int btn = ui_check_button_click(&app->ui, event.x, event.y);
                
                /* 根据按钮切换应用 */
                if (btn >= 0) {
                    switch (btn) {
                        case UI_BTN_MUSIC:
                            app->current_app = APP_MUSIC_PLAYER;
                            break;
                        case UI_BTN_VIDEO:
                            app->current_app = APP_VIDEO_PLAYER;
                            break;
                        case UI_BTN_ALBUM:
                            app->current_app = APP_ALBUM;
                            break;
                        case UI_BTN_GOMOKU:
                            app->current_app = APP_GOMOKU;
                            break;
                        case UI_BTN_AIRPLANE:
                            app->current_app = APP_AIRPLANE;
                            break;
                        case UI_BTN_EXIT:
                            app->running = FALSE;
                            break;
                    }
                }
            }
        }
#endif
        /* 休眠 20 毫秒 */
        usleep(20000);
    }
}

/**
 * @brief 检查播放器按钮点击
 * 
 * 根据触摸坐标判断点击了哪个播放器控制按钮。
 * 
 * @param x 触摸点 X 坐标
 * @param y 触摸点 Y 坐标
 * @return 按钮索引（0-4），无效返回 -1
 *         0: 上一曲, 1: 播放/暂停, 2: 停止, 3: 下一曲, 4: 返回
 */
static int check_player_button_click(int x, int y)
{
    /* 按钮区域的 Y 坐标范围 */
    int btn_y = SCREEN_HEIGHT - 60;
    
    /* 检查是否在按钮区域内 */
    if (y < btn_y || y > btn_y + 40) {
        return -1;  /* 不在按钮区域 */
    }
    
    /* 检查 X 坐标对应哪个按钮 */
    if (x >= 50 && x <= 130) return 0;   /* 上一曲按钮 */
    if (x >= 140 && x <= 220) return 1;  /* 播放/暂停按钮 */
    if (x >= 230 && x <= 310) return 2;  /* 停止按钮 */
    if (x >= 320 && x <= 400) return 3;  /* 下一曲按钮 */
    if (x >= 570 && x <= 640) return 4;  /* 返回按钮 */
    
    return -1;  /* 未点击任何按钮 */
}

/**
 * @brief 运行音乐播放器界面
 * 
 * 加载音乐播放列表，显示播放器界面，处理用户操作。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
void app_run_music_player(AppContext *app)
{
    /* 从 /mnt/music 目录加载音乐播放列表 */
    int count = player_load_playlist(&app->player, "/mnt/music", MEDIA_TYPE_MUSIC);
    
    /* 如果没有找到音乐文件 */
    if (count <= 0) {
        /* 清屏 */
        fb_clear(&app->fb, 0xFF1A1A2E);
        
        /* 显示提示信息 */
        fb_draw_string_centered(&app->fb, 200, "No music files found", 0xFFFFFFFF);
        fb_draw_string_centered(&app->fb, 230, "Put music in /mnt/music", 0xFFFFFFFF);
        fb_draw_string_centered(&app->fb, 260, "Touch to return", 0xFFFFFFFF);
        
        /* 更新显示 */
        fb_update(&app->fb);
        
        /* 等待用户点击返回 */
        app_wait_for_click(app);
        
        /* 切换回主菜单 */
        app->current_app = APP_MAIN_MENU;
        return;
    }
    
    /* 更新播放器显示 */
    player_update_display(&app->player);
    fb_update(&app->fb);
    
    /* 音乐播放器主循环 */
    while (app->running && app->current_app == APP_MUSIC_PLAYER) {
#ifdef USE_SDL2
        /* SDL2 版本：处理 SDL 事件 */
        if (!fb_process_events(app)) {
            break;
        }
        
        /* 检查触摸事件 */
        if (app->touch.event.pressed) {
            /* 获取点击的按钮 */
            int btn = check_player_button_click(app->touch.event.x, app->touch.event.y);
            
            /* 处理按钮点击 */
            switch (btn) {
                case 0:  /* 上一曲 */
                    player_prev(&app->player);
                    break;
                case 1:  /* 播放/暂停 */
                    if (app->player.state == PLAYER_STATE_PLAYING) {
                        player_pause(&app->player);
                    } else {
                        player_play(&app->player);
                    }
                    break;
                case 2:  /* 停止 */
                    player_stop(&app->player);
                    break;
                case 3:  /* 下一曲 */
                    player_next(&app->player);
                    break;
                case 4:  /* 返回 */
                    player_stop(&app->player);
                    app->current_app = APP_MAIN_MENU;
                    break;
            }
            
            /* 处理进度条点击 */
            if (app->touch.event.y > 190 && app->touch.event.y < 220 && btn < 0) {
                /* 计算进度条位置 */
                int progress_x = app->touch.event.x - 80;
                int max_x = SCREEN_WIDTH - 160;
                
                /* 如果点击在进度条范围内 */
                if (progress_x >= 0 && progress_x <= max_x && app->player.total_time > 0) {
                    /* 计算跳转时间 */
                    int seek_time = app->player.total_time * progress_x / max_x;
                    player_seek(&app->player, seek_time - app->player.current_time);
                }
            }
            
            /* 重置触摸状态 */
            app_reset_touch_state(app);
        }
#else
        /* Linux 帧缓冲区版本 */
        TouchEvent event;
        if (touch_read(&app->touch, &event) == SUCCESS) {
            if (event.pressed) {
                int btn = check_player_button_click(event.x, event.y);
                
                switch (btn) {
                    case 0:
                        player_prev(&app->player);
                        break;
                    case 1:
                        if (app->player.state == PLAYER_STATE_PLAYING) {
                            player_pause(&app->player);
                        } else {
                            player_play(&app->player);
                        }
                        break;
                    case 2:
                        player_stop(&app->player);
                        break;
                    case 3:
                        player_next(&app->player);
                        break;
                    case 4:
                        player_stop(&app->player);
                        app->current_app = APP_MAIN_MENU;
                        break;
                }
            }
        }
#endif
        /* 更新播放器显示 */
        player_update_display(&app->player);
        fb_update(&app->fb);
        
        /* 休眠 50 毫秒 */
        usleep(50000);
    }
    
    /* 停止播放 */
    player_stop(&app->player);
}

/**
 * @brief 运行视频播放器界面
 * 
 * 加载视频播放列表，显示播放器界面，处理用户操作。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
void app_run_video_player(AppContext *app)
{
    /* 重置触摸状态 */
    app_reset_touch_state(app);
    
    /* 从 /mnt/video 目录加载视频播放列表 */
    int count = player_load_playlist(&app->player, "/mnt/video", MEDIA_TYPE_VIDEO);
    
    /* 如果没有找到视频文件 */
    if (count <= 0) {
        /* 清屏并显示提示信息 */
        fb_clear(&app->fb, 0xFF1A1A2E);
        fb_draw_string_centered(&app->fb, 200, "No video files found", 0xFFFFFFFF);
        fb_draw_string_centered(&app->fb, 230, "Put video in /mnt/video", 0xFFFFFFFF);
        fb_draw_string_centered(&app->fb, 260, "Touch to return", 0xFFFFFFFF);
        fb_update(&app->fb);
        
        /* 等待用户点击返回 */
        app_wait_for_click(app);
        app->current_app = APP_MAIN_MENU;
        return;
    }
    
    /* 更新播放器显示 */
    player_update_display(&app->player);
    fb_update(&app->fb);
    
    /* 视频播放器主循环 */
    while (app->running && app->current_app == APP_VIDEO_PLAYER) {
#ifdef USE_SDL2
        /* SDL2 版本 */
        if (!fb_process_events(app)) {
            break;
        }
        
        if (app->touch.event.pressed) {
            int btn = check_player_button_click(app->touch.event.x, app->touch.event.y);
            int is_playing = (app->player.state == PLAYER_STATE_PLAYING);
            
            switch (btn) {
                case 0:  /* 上一曲（仅在未播放时有效） */
                    if (!is_playing) {
                        player_prev(&app->player);
                    }
                    break;
                case 1:  /* 播放/暂停 */
                    if (is_playing) {
                        player_pause(&app->player);
                    } else {
                        player_play(&app->player);
                    }
                    break;
                case 2:  /* 停止 */
                    player_stop(&app->player);
                    break;
                case 3:  /* 下一曲（仅在未播放时有效） */
                    if (!is_playing) {
                        player_next(&app->player);
                    }
                    break;
                case 4:  /* 返回（仅在未播放时有效） */
                    if (!is_playing) {
                        app->current_app = APP_MAIN_MENU;
                    }
                    break;
            }
            
            app_reset_touch_state(app);
        }
#else
        /* Linux 帧缓冲区版本 */
        TouchEvent event;
        if (touch_read(&app->touch, &event) == SUCCESS) {
            if (event.pressed) {
                int btn = check_player_button_click(event.x, event.y);
                int is_playing = (app->player.state == PLAYER_STATE_PLAYING);
                
                switch (btn) {
                    case 0:
                        if (!is_playing) {
                            player_prev(&app->player);
                        }
                        break;
                    case 1:
                        if (is_playing) {
                            player_pause(&app->player);
                        } else {
                            player_play(&app->player);
                        }
                        break;
                    case 2:
                        player_stop(&app->player);
                        break;
                    case 3:
                        if (!is_playing) {
                            player_next(&app->player);
                        }
                        break;
                    case 4:
                        if (!is_playing) {
                            app->current_app = APP_MAIN_MENU;
                        }
                        break;
                }
            }
        }
#endif
        /* 更新播放器显示 */
        player_update_display(&app->player);
        fb_update(&app->fb);
        usleep(50000);
    }
    
    /* 停止播放 */
    player_stop(&app->player);
}

/**
 * @brief 运行电子相册界面
 * 
 * 扫描图片目录，显示缩略图界面，处理用户操作。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
void app_run_album(AppContext *app)
{
    /* 重置触摸状态 */
    app_reset_touch_state(app);
    
    /* 扫描 /mnt/pictures 目录中的图片 */
    int count = album_scan_directory(&app->album, "/mnt/pictures");
    
    /* 如果没有找到图片 */
    if (count <= 0) {
        /* 清屏并显示提示信息 */
        fb_clear(&app->fb, 0xFF1A1A2E);
        fb_draw_string_centered(&app->fb, 200, "No images found", 0xFFFFFFFF);
        fb_draw_string_centered(&app->fb, 230, "Put images in /mnt/pictures", 0xFFFFFFFF);
        fb_draw_string_centered(&app->fb, 260, "Touch to return", 0xFFFFFFFF);
        fb_update(&app->fb);
        
        /* 等待用户点击返回 */
        app_wait_for_click(app);
        app->current_app = APP_MAIN_MENU;
        return;
    }
    
    /* 加载缩略图 */
    album_load_thumbnails(&app->album);
    
    /* 显示第一页 */
    album_show_page(&app->album, 0);
    fb_update(&app->fb);
    
    /* 记录上一帧的按下状态，用于检测释放事件 */
    int last_pressed = 0;
    
    /* 电子相册主循环 */
    while (app->running && app->current_app == APP_ALBUM) {
#ifdef USE_SDL2
        /* SDL2 版本 */
        if (!fb_process_events(app)) {
            break;
        }
        
        /* 获取当前按下状态 */
        int current_pressed = app->touch.event.pressed;
        
        /* 检测释放事件（上一帧按下，当前帧未按下） */
        int released = last_pressed && !current_pressed;
        
        if (released) {
            /* 处理触摸事件 */
            int ret = album_handle_touch(&app->album, app->touch.event.x, app->touch.event.y, 
                                          0, 1);
            /* 返回负值表示返回主菜单 */
            if (ret < 0) {
                app->current_app = APP_MAIN_MENU;
            }
            
            /* 重置状态 */
            app_reset_touch_state(app);
            last_pressed = 0;
        } else if (current_pressed) {
            /* 更新按下状态 */
            last_pressed = 1;
        }
#else
        /* Linux 帧缓冲区版本 */
        TouchEvent event;
        if (touch_read(&app->touch, &event) == SUCCESS) {
            int ret = album_handle_touch(&app->album, event.x, event.y, 
                                          event.pressed, !event.pressed);
            if (ret < 0) {
                app->current_app = APP_MAIN_MENU;
            }
        }
#endif
        /* 更新显示 */
        fb_update(&app->fb);
        usleep(20000);
    }
}

/**
 * @brief 运行五子棋游戏界面
 * 
 * 初始化游戏，启动游戏线程，处理用户操作。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
void app_run_gomoku(AppContext *app)
{
    /* 重置触摸状态 */
    app_reset_touch_state(app);
    
    /* 重置游戏状态 */
    gomoku_reset(&app->gomoku);
    
    /* 启动游戏线程（渲染线程和音乐线程） */
    if (gomoku_start_threads(&app->gomoku) != SUCCESS) {
        printf("Failed to start gomoku threads\n");
        app->current_app = APP_MAIN_MENU;
        return;
    }
    
    /* 记录上一帧的按下状态 */
    int last_pressed = 0;
    
    /* 五子棋游戏主循环 */
    while (app->running && app->current_app == APP_GOMOKU) {
#ifdef USE_SDL2
        /* SDL2 版本 */
        if (!fb_process_events(app)) {
            break;
        }
        
        int current_pressed = app->touch.event.pressed;
        int released = last_pressed && !current_pressed;
        
        if (released) {
            /* 加锁保护共享数据 */
            pthread_mutex_lock(&app->gomoku.mutex);
            
            /* 处理触摸事件 */
            int ret = gomoku_handle_touch(&app->gomoku, app->touch.event.x, app->touch.event.y, 
                                           0, 1);
            
            /* 解锁 */
            pthread_mutex_unlock(&app->gomoku.mutex);
            
            /* 返回负值表示返回主菜单 */
            if (ret < 0) {
                app->current_app = APP_MAIN_MENU;
            }
            
            app_reset_touch_state(app);
            last_pressed = 0;
        } else if (current_pressed) {
            last_pressed = 1;
        }
#else
        /* Linux 帧缓冲区版本 */
        TouchEvent event;
        if (touch_read(&app->touch, &event) == SUCCESS) {
            pthread_mutex_lock(&app->gomoku.mutex);
            int ret = gomoku_handle_touch(&app->gomoku, event.x, event.y, 
                                           event.pressed, !event.pressed);
            pthread_mutex_unlock(&app->gomoku.mutex);
            if (ret < 0) {
                app->current_app = APP_MAIN_MENU;
            }
        }
#endif
        /* 加锁更新显示 */
        pthread_mutex_lock(&app->gomoku.mutex);
        fb_update(&app->fb);
        pthread_mutex_unlock(&app->gomoku.mutex);
        
        usleep(20000);
    }
    
    /* 停止游戏线程 */
    gomoku_stop_threads(&app->gomoku);
}

/**
 * @brief 运行飞机大战游戏界面
 * 
 * 初始化游戏，启动游戏线程，处理用户操作（移动和射击）。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
void app_run_airplane(AppContext *app)
{
    /* 重置触摸状态 */
    app_reset_touch_state(app);
    
    /* 重置游戏状态 */
    airplane_reset(&app->airplane);
    
    /* 启动游戏线程（渲染、逻辑、音乐线程） */
    if (airplane_start_threads(&app->airplane) != SUCCESS) {
        printf("Failed to start airplane threads\n");
        app->current_app = APP_MAIN_MENU;
        return;
    }
    
    /* 记录上一次触摸位置，用于计算移动增量 */
    int last_x = -1, last_y = -1;
    
    /* 记录上一帧的按下状态 */
    int last_pressed = 0;
    
    /* 飞机大战游戏主循环 */
    while (app->running && app->current_app == APP_AIRPLANE) {
#ifdef USE_SDL2
        /* SDL2 版本 */
        if (!fb_process_events(app)) {
            break;
        }
        
        int current_pressed = app->touch.event.pressed;
        
        /* 处理持续按下（拖动移动飞机） */
        if (current_pressed) {
            pthread_mutex_lock(&app->airplane.mutex);
            
            /* 如果有上一次位置，计算移动增量 */
            if (last_x >= 0 && last_y >= 0) {
                int dx = app->touch.event.x - last_x;
                int dy = app->touch.event.y - last_y;
                airplane_player_move(&app->airplane, dx, dy);
            }
            
            /* 更新上一次位置 */
            last_x = app->touch.event.x;
            last_y = app->touch.event.y;
            
            /* 持续按下时自动射击 */
            airplane_player_shoot(&app->airplane);
            
            pthread_mutex_unlock(&app->airplane.mutex);
        } else {
            /* 未按下时重置位置记录 */
            last_x = -1;
            last_y = -1;
        }
        
        /* 检测释放事件 */
        int released = last_pressed && !current_pressed;
        if (released) {
            pthread_mutex_lock(&app->airplane.mutex);
            int ret = airplane_handle_touch(&app->airplane, app->touch.event.x, app->touch.event.y, 
                                             0, 1);
            pthread_mutex_unlock(&app->airplane.mutex);
            if (ret < 0) {
                app->current_app = APP_MAIN_MENU;
            }
            app_reset_touch_state(app);
            last_pressed = 0;
        } else if (current_pressed) {
            last_pressed = 1;
        }
#else
        /* Linux 帧缓冲区版本 */
        TouchEvent event;
        if (touch_read(&app->touch, &event) == SUCCESS) {
            if (event.pressed) {
                pthread_mutex_lock(&app->airplane.mutex);
                
                if (last_x >= 0 && last_y >= 0) {
                    int dx = event.x - last_x;
                    int dy = event.y - last_y;
                    airplane_player_move(&app->airplane, dx, dy);
                }
                last_x = event.x;
                last_y = event.y;
                
                airplane_player_shoot(&app->airplane);
                
                pthread_mutex_unlock(&app->airplane.mutex);
            } else {
                last_x = -1;
                last_y = -1;
            }
            
            pthread_mutex_lock(&app->airplane.mutex);
            int ret = airplane_handle_touch(&app->airplane, event.x, event.y, 
                                             event.pressed, !event.pressed);
            pthread_mutex_unlock(&app->airplane.mutex);
            if (ret < 0) {
                app->current_app = APP_MAIN_MENU;
            }
        }
#endif
        /* 加锁更新显示 */
        pthread_mutex_lock(&app->airplane.mutex);
        fb_update(&app->fb);
        pthread_mutex_unlock(&app->airplane.mutex);
        
        /* 休眠约 30 FPS */
        usleep(33000);
    }
    
    /* 停止游戏线程 */
    airplane_stop_threads(&app->airplane);
}

/**
 * @brief 应用程序主循环
 * 
 * 根据当前应用状态运行相应的界面，实现应用切换。
 * 
 * @param app 指向 AppContext 结构体的指针
 */
void app_run(AppContext *app)
{
    /* 主循环：持续运行直到应用退出 */
    while (app->running) {
        /* 根据当前应用状态切换界面 */
        switch (app->current_app) {
            case APP_MAIN_MENU:    /* 主菜单 */
                app_run_main_menu(app);
                break;
            case APP_MUSIC_PLAYER: /* 音乐播放器 */
                app_run_music_player(app);
                break;
            case APP_VIDEO_PLAYER: /* 视频播放器 */
                app_run_video_player(app);
                break;
            case APP_ALBUM:        /* 电子相册 */
                app_run_album(app);
                break;
            case APP_GOMOKU:       /* 五子棋游戏 */
                app_run_gomoku(app);
                break;
            case APP_AIRPLANE:     /* 飞机大战游戏 */
                app_run_airplane(app);
                break;
            default:               /* 未知状态，返回主菜单 */
                app->current_app = APP_MAIN_MENU;
                break;
        }
    }
}

/**
 * @brief 程序入口函数
 * 
 * 初始化应用程序，运行主循环，清理资源并退出。
 * 
 * @param argc 命令行参数个数
 * @param argv 命令行参数数组
 * @return 成功返回 EXIT_SUCCESS，失败返回 EXIT_FAILURE
 */
int main(int argc, char *argv[])
{
    /* 静态分配应用上下文（避免栈溢出） */
    static AppContext g_app;
    
    /* 打印程序信息 */
    printf("SmartBox - ARM Linux Application\n");
    printf("Version 1.0.0\n");
    printf("================================\n");
    
    /* 设置全局应用指针 */
    g_app_ptr = &g_app;
    
    /* 注册信号处理函数 */
    signal(SIGINT, signal_handler);   /* Ctrl+C 信号 */
    signal(SIGTERM, signal_handler);  /* 终止信号 */
    
    /* 初始化应用程序 */
    if (app_init(&g_app) != SUCCESS) {
        printf("Failed to initialize application\n");
        return EXIT_FAILURE;
    }
    
    /* 运行应用程序主循环 */
    app_run(&g_app);
    
    /* 销毁应用程序，释放资源 */
    app_destroy(&g_app);
    
    /* 打印退出信息 */
    printf("SmartBox exited normally\n");
    
    return EXIT_SUCCESS;
}
