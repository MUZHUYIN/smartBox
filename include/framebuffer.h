/**
 * @file framebuffer.h
 * @brief 帧缓冲区图形绘制模块头文件
 * 
 * 本文件定义了帧缓冲区（FrameBuffer）相关的数据结构和函数接口，
 * 提供跨平台的图形绘制功能。
 * 
 * 功能特性：
 * - 支持 SDL2 和 Linux 帧缓冲区两种显示模式
 * - 提供基本图形绘制（点、线、矩形、圆）
 * - 支持 BMP 图片显示和缩放
 * - 内置 8x16 点阵字体，支持字符串绘制
 * - 提供按钮、进度条等 UI 控件
 * 
 * 使用方法：
 * 1. 调用 fb_init() 初始化帧缓冲区
 * 2. 使用各种绘制函数进行图形绘制
 * 3. 调用 fb_update() 更新显示（SDL2 模式）
 * 4. 调用 fb_destroy() 销毁帧缓冲区
 */

#ifndef _FRAMEBUFFER_H_
#define _FRAMEBUFFER_H_

#include "common.h"

/* ==============================================================================
 * 字体尺寸宏定义
 * ============================================================================== */

/**
 * @brief 字体宽度（像素）
 * 
 * 使用 8x16 点阵字体，每个字符宽度为 8 像素。
 */
#define FONT_WIDTH 8

/**
 * @brief 字体高度（像素）
 * 
 * 使用 8x16 点阵字体，每个字符高度为 16 像素。
 */
#define FONT_HEIGHT 16

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 帧缓冲区结构体
 * 
 * 封装了帧缓冲区的所有相关信息，包括文件描述符、
 * 内存映射地址、屏幕尺寸和颜色深度等。
 */
typedef struct {
    int fd;                 /* 帧缓冲区设备文件描述符 */
                            /* Linux 模式下为 /dev/fb0 的文件描述符 */
                            /* SDL2 模式下为 -1（不使用） */
    
    unsigned int *fb_mem;   /* 帧缓冲区内存映射地址 */
                            /* 通过 mmap() 映射，可直接读写像素数据 */
                            /* SDL2 模式下指向 SDL_Surface 的像素缓冲区 */
    
    unsigned int width;     /* 屏幕宽度（像素） */
                            /* 通常为 800 */
    
    unsigned int height;    /* 屏幕高度（像素） */
                            /* 通常为 480 */
    
    unsigned int bpp;       /* 每像素位数（Bits Per Pixel） */
                            /* 通常为 32 位（ARGB8888 格式） */
    
    unsigned int screensize;/* 屏幕总大小（字节） */
                            /* 计算公式：width * height * (bpp / 8) */
} FrameBuffer;

/**
 * @brief 字体字符结构体
 * 
 * 存储单个字符的点阵数据。
 * 每个字符使用 16 字节，对应 8x16 的点阵。
 */
typedef struct {
    unsigned char data[16]; /* 字符点阵数据 */
                            /* 每个字节对应一行 8 个像素 */
                            /* 位为 1 表示绘制，位为 0 表示不绘制 */
} FontChar;

/* ==============================================================================
 * 初始化和销毁函数
 * ============================================================================== */

/**
 * @brief 初始化帧缓冲区
 * 
 * 打开帧缓冲区设备，获取屏幕信息，进行内存映射。
 * SDL2 模式下会创建窗口和渲染器。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int fb_init(FrameBuffer *fb);

/**
 * @brief 销毁帧缓冲区
 * 
 * 释放帧缓冲区资源，解除内存映射，关闭设备文件。
 * SDL2 模式下会销毁窗口和渲染器。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 */
void fb_destroy(FrameBuffer *fb);

/* ==============================================================================
 * 基本图形绘制函数
 * ============================================================================== */

/**
 * @brief 绘制单个像素点
 * 
 * 在指定坐标绘制一个像素点。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param x X 坐标（0 ~ width-1）
 * @param y Y 坐标（0 ~ height-1）
 * @param color 像素颜色（ARGB8888 格式）
 */
void fb_draw_point(FrameBuffer *fb, int x, int y, unsigned int color);

/**
 * @brief 绘制矩形边框
 * 
 * 在指定位置绘制一个空心矩形。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @param w 矩形宽度
 * @param h 矩形高度
 * @param color 边框颜色（ARGB8888 格式）
 */
void fb_draw_rect(FrameBuffer *fb, int x, int y, int w, int h, unsigned int color);

/**
 * @brief 绘制填充矩形
 * 
 * 在指定位置绘制一个实心矩形。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @param w 矩形宽度
 * @param h 矩形高度
 * @param color 填充颜色（ARGB8888 格式）
 */
void fb_draw_rect_fill(FrameBuffer *fb, int x, int y, int w, int h, unsigned int color);

/**
 * @brief 绘制直线
 * 
 * 使用 Bresenham 算法绘制直线。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param x1 起点X 坐标
 * @param y1 起点 Y 坐标
 * @param x2 终点 X 坐标
 * @param y2 终点 Y 坐标
 * @param color 线条颜色（ARGB8888 格式）
 */
void fb_draw_line(FrameBuffer *fb, int x1, int y1, int x2, int y2, unsigned int color);

/**
 * @brief 绘制空心圆
 * 
 * 使用中点圆算法绘制圆形边框。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param cx 圆心 X 坐标
 * @param cy 圆心 Y 坐标
 * @param r 圆的半径
 * @param color 边框颜色（ARGB8888 格式）
 */
void fb_draw_circle(FrameBuffer *fb, int cx, int cy, int r, unsigned int color);

/**
 * @brief 绘制填充圆
 * 
 * 绘制实心圆形。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param cx 圆心 X 坐标
 * @param cy 圆心 Y 坐标
 * @param r 圆的半径
 * @param color 填充颜色（ARGB8888 格式）
 */
void fb_draw_circle_fill(FrameBuffer *fb, int cx, int cy, int r, unsigned int color);

/**
 * @brief 清屏
 * 
 * 用指定颜色填充整个屏幕。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param color 填充颜色（ARGB8888 格式）
 */
void fb_clear(FrameBuffer *fb, unsigned int color);

/* ==============================================================================
 * 图片显示函数
 * ============================================================================== */

/**
 * @brief 显示 BMP 图片
 * 
 * 在指定位置显示 BMP 图片（原始尺寸）。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param bmp_path BMP 图片文件路径
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 */
void fb_draw_bmp(FrameBuffer *fb, const char *bmp_path, int x, int y);

/**
 * @brief 显示缩放后的 BMP 图片
 * 
 * 在指定位置显示按比例缩放的 BMP 图片。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param bmp_path BMP 图片文件路径
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @param scale 缩放比例（1.0 为原始大小）
 */
void fb_draw_bmp_scaled(FrameBuffer *fb, const char *bmp_path, int x, int y, float scale);

/**
 * @brief 显示 BMP 图片到指定区域
 * 
 * 将图片缩放显示到指定的矩形区域内。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param bmp_path BMP 图片文件路径
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @param max_w 最大宽度
 * @param max_h 最大高度
 */
void fb_draw_bmp_region(FrameBuffer *fb, const char *bmp_path, int x, int y, int max_w, int max_h);

/**
 * @brief 显示图片（自动检测格式）
 * 
 * 显示图片，支持 BMP、PNG、JPG 等格式（需要 SDL2_image）。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param image_path 图片文件路径
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int fb_show_image(FrameBuffer *fb, const char *image_path, int x, int y);

/**
 * @brief 居中显示图片
 * 
 * 将图片居中显示在屏幕上。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param image_path 图片文件路径
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int fb_show_image_centered(FrameBuffer *fb, const char *image_path);

/* ==============================================================================
 * 文字绘制函数
 * ============================================================================== */

/**
 * @brief 绘制单个字符
 * 
 * 使用内置 8x16 点阵字体绘制单个 ASCII 字符。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @param c 要绘制的字符
 * @param color 字符颜色（ARGB8888 格式）
 */
void fb_draw_char(FrameBuffer *fb, int x, int y, char c, unsigned int color);

/**
 * @brief 绘制字符串
 * 
 * 使用内置点阵字体绘制 ASCII 字符串。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @param str 要绘制的字符串
 * @param color 字符串颜色（ARGB8888 格式）
 */
void fb_draw_string(FrameBuffer *fb, int x, int y, const char *str, unsigned int color);

/**
 * @brief 居中绘制字符串
 * 
 * 将字符串水平居中显示在指定 Y 坐标处。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param y Y 坐标
 * @param str 要绘制的字符串
 * @param color 字符串颜色（ARGB8888 格式）
 */
void fb_draw_string_centered(FrameBuffer *fb, int y, const char *str, unsigned int color);

/* ==============================================================================
 * UI 控件绘制函数
 * ============================================================================== */

/**
 * @brief 绘制按钮
 * 
 * 绘制一个带边框和文字的按钮控件。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @param w 按钮宽度
 * @param h 按钮高度
 * @param text 按钮文字
 * @param bg_color 背景颜色
 * @param border_color 边框颜色
 */
void fb_draw_button(FrameBuffer *fb, int x, int y, int w, int h, const char *text, 
                    unsigned int bg_color, unsigned int border_color);

/**
 * @brief 复制屏幕区域
 * 
 * 将屏幕上一个区域复制到另一个位置。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param src_x 源区域左上角 X 坐标
 * @param src_y 源区域左上角 Y 坐标
 * @param dst_x 目标位置左上角 X 坐标
 * @param dst_y 目标位置左上角 Y 坐标
 * @param w 区域宽度
 * @param h 区域高度
 */
void fb_copy_region(FrameBuffer *fb, int src_x, int src_y, int dst_x, int dst_y, int w, int h);

/**
 * @brief 绘制进度条
 * 
 * 绘制一个水平进度条控件。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 * @param x 左上角 X 坐标
 * @param y 左上角 Y 坐标
 * @param w 进度条宽度
 * @param h 进度条高度
 * @param progress 当前进度（0-100）
 * @param bg_color 背景颜色
 * @param fg_color 前景颜色
 */
void fb_draw_progress_bar(FrameBuffer *fb, int x, int y, int w, int h, int progress, 
                          unsigned int bg_color, unsigned int fg_color);

/* ==============================================================================
 * SDL2 特有函数
 * ============================================================================== */

#ifdef USE_SDL2

/* 前向声明 */
struct AppContext;

/**
 * @brief 更新显示（SDL2 模式）
 * 
 * 将后台缓冲区内容呈现到屏幕上。
 * 仅在 SDL2 模式下有效。
 * 
 * @param fb 指向 FrameBuffer 结构体的指针
 */
void fb_update(FrameBuffer *fb);

/**
 * @brief 处理 SDL2 事件
 * 
 * 处理窗口事件、键盘事件、鼠标事件等。
 * 仅在 SDL2 模式下有效。
 * 
 * @param app 指向 AppContext 结构体的指针
 * @return 应用继续运行返回 TRUE，退出返回 FALSE
 */
int fb_process_events(struct AppContext *app);

/**
 * @brief 呈现渲染内容
 * 
 * 将渲染器内容呈现到窗口。
 * 仅在 SDL2 模式下有效。
 */
void fb_present(void);

/**
 * @brief 轮询 SDL2 事件
 * 
 * 非阻塞方式获取 SDL2 事件。
 * 仅在 SDL2 模式下有效。
 * 
 * @param event 事件结构体指针
 * @return 有事件返回 1，无事件返回 0
 */
int fb_poll_event(void *event);

/**
 * @brief 获取鼠标位置
 * 
 * 获取当前鼠标/触摸位置。
 * 仅在 SDL2 模式下有效。
 * 
 * @param x 输出参数，X 坐标
 * @param y 输出参数，Y 坐标
 * @return 成功返回 0
 */
int fb_get_mouse_pos(int *x, int *y);

#else

/* 帧缓冲区模式：这些函数定义为空操作 */
#define fb_update(fb)
#define fb_process_events(app) TRUE

#endif /* USE_SDL2 */

#endif /* _FRAMEBUFFER_H_ */
