/**
 * @file framebuffer.c
 * @brief 帧缓冲区图形绘制实现文件
 * 
 * 本文件实现了跨平台的图形绘制功能，支持两种渲染模式：
 * 1. SDL2模式：使用SDL2库进行硬件加速渲染，支持多种图片格式
 * 2. Linux Framebuffer模式：直接操作/dev/fb0设备进行渲染
 * 
 * 主要功能：
 * - 基本图形绘制（点、线、矩形、圆形）
 * - 文字渲染（使用内置点阵字体）
 * - 图片加载和显示（BMP、PNG、JPG等）
 * - 按钮和进度条等UI组件
 */

#include "framebuffer.h"  /* 帧缓冲区头文件 */
#include <fcntl.h>        /* 文件控制选项 */

/* 如果定义了USE_SDL2，则使用SDL2库进行渲染 */
#ifdef USE_SDL2
#include <SDL2/SDL.h>       /* SDL2核心库 */
#include <SDL2/SDL_image.h> /* SDL2图片加载扩展库 */
#include "app.h"            /* 应用上下文结构体 */

/* SDL2相关全局变量 */
static SDL_Window *sdl_window = NULL;     /* SDL窗口指针 */
static SDL_Renderer *sdl_renderer = NULL; /* SDL渲染器指针 */
static SDL_Texture *sdl_texture = NULL;   /* SDL纹理指针 */
static SDL_Surface *sdl_surface = NULL;   /* SDL表面指针 */
#endif

/* 默认帧缓冲区设备路径 */
#define FB_DEVICE "/dev/fb0"

/* 可用的帧缓冲区设备列表，按优先级排序 */
static const char *fb_devices[] = {
    "/dev/fb0",           /* 树莓派默认帧缓冲区 */
    "/dev/fb1",           /* 备用帧缓冲区 */
    "/dev/graphics/fb0",  /* Android系统帧缓冲区 */
    NULL                  /* 列表结束标记 */
};

/**
 * @brief 8x16点阵字体数据
 * 
 * 每个字符由16个字节组成，每个字节代表一行，
 * 每位代表一个像素点（1=前景色，0=背景色）
 * 支持ASCII码32-126的可打印字符
 */
static const unsigned char font_data[128][16] = {
    [' '] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},  /* 空格 */
    ['!'] = {0x00,0x00,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,0x18,0x18,0x00,0x00},  /* 感叹号 */
    ['"'] = {0x00,0x00,0x6C,0x6C,0x6C,0x24,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},  /* 双引号 */
    ['#'] = {0x00,0x00,0x6C,0x6C,0x6C,0xFE,0x6C,0x6C,0x6C,0xFE,0x6C,0x6C,0x6C,0x6C,0x00,0x00},  /* 井号 */
    ['$'] = {0x00,0x18,0x18,0x7E,0xC0,0xC0,0xC0,0x7C,0x06,0x06,0x06,0xFC,0x18,0x18,0x00,0x00},  /* 美元符号 */
    ['%'] = {0x00,0x00,0x00,0xC2,0xC6,0x0C,0x18,0x18,0x30,0x30,0x60,0xC6,0x86,0x00,0x00,0x00},  /* 百分号 */
    ['&'] = {0x00,0x00,0x38,0x6C,0x6C,0x38,0x76,0xDC,0xCC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00},  /* &符号 */
    ['\''] = {0x00,0x00,0x18,0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* 单引号 */
    ['('] = {0x00,0x00,0x0C,0x18,0x30,0x30,0x30,0x30,0x30,0x30,0x18,0x0C,0x00,0x00,0x00,0x00},  /* 左括号 */
    [')'] = {0x00,0x00,0x30,0x18,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x18,0x30,0x00,0x00,0x00,0x00},  /* 右括号 */
    ['*'] = {0x00,0x00,0x00,0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00,0x00,0x00,0x00,0x00,0x00},  /* 星号 */
    ['+'] = {0x00,0x00,0x00,0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00},  /* 加号 */
    [','] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x18,0x30,0x00,0x00},  /* 逗号 */
    ['-'] = {0x00,0x00,0x00,0x00,0x00,0x00,0xFE,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},  /* 减号 */
    ['.'] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00},  /* 句号 */
    ['/'] = {0x00,0x00,0x02,0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00,0x00,0x00,0x00,0x00,0x00},  /* 斜杠 */
    /* 数字0-9 */
    ['0'] = {0x00,0x00,0x7C,0xC6,0xCE,0xD6,0xD6,0xE6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['1'] = {0x00,0x00,0x18,0x38,0x78,0x18,0x18,0x18,0x18,0x18,0x18,0x7E,0x00,0x00,0x00,0x00},
    ['2'] = {0x00,0x00,0x7C,0xC6,0x06,0x06,0x1C,0x30,0x60,0xC0,0xC6,0xFE,0x00,0x00,0x00,0x00},
    ['3'] = {0x00,0x00,0x7C,0xC6,0x06,0x06,0x3C,0x06,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['4'] = {0x00,0x00,0x04,0x0C,0x1C,0x3C,0x6C,0xCC,0xFE,0x0C,0x0C,0x1E,0x00,0x00,0x00,0x00},
    ['5'] = {0x00,0x00,0xFE,0xC0,0xC0,0xC0,0xFC,0x06,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['6'] = {0x00,0x00,0x38,0x60,0xC0,0xC0,0xFC,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['7'] = {0x00,0x00,0xFE,0xC6,0x06,0x06,0x0C,0x18,0x30,0x30,0x30,0x30,0x00,0x00,0x00,0x00},
    ['8'] = {0x00,0x00,0x7C,0xC6,0xC6,0xC6,0x7C,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['9'] = {0x00,0x00,0x7C,0xC6,0xC6,0xC6,0x7E,0x06,0x06,0x06,0x0C,0x78,0x00,0x00,0x00,0x00},
    [':'] = {0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00},  /* 冒号 */
    [';'] = {0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x18,0x18,0x30,0x00,0x00,0x00},  /* 分号 */
    ['<'] = {0x00,0x00,0x06,0x0C,0x18,0x30,0x60,0x60,0x30,0x18,0x0C,0x06,0x00,0x00,0x00,0x00},  /* 小于号 */
    ['='] = {0x00,0x00,0x00,0x00,0x00,0x7E,0x00,0x00,0x7E,0x00,0x00,0x00,0x00,0x00,0x00,0x00},  /* 等号 */
    ['>'] = {0x00,0x00,0x60,0x30,0x18,0x0C,0x06,0x06,0x0C,0x18,0x30,0x60,0x00,0x00,0x00,0x00},  /* 大于号 */
    ['?'] = {0x00,0x00,0x7C,0xC6,0x06,0x06,0x0C,0x18,0x18,0x00,0x18,0x18,0x00,0x00,0x00,0x00},  /* 问号 */
    ['@'] = {0x00,0x00,0x7C,0xC6,0xC6,0xDE,0xDE,0xDE,0xDC,0xC0,0xC0,0x7C,0x00,0x00,0x00,0x00},  /* @符号 */
    /* 大写字母A-Z */
    ['A'] = {0x00,0x00,0x10,0x38,0x6C,0xC6,0xC6,0xFE,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00},
    ['B'] = {0x00,0x00,0xFC,0x66,0x66,0x66,0x7C,0x66,0x66,0x66,0x66,0xFC,0x00,0x00,0x00,0x00},
    ['C'] = {0x00,0x00,0x3C,0x66,0xC2,0xC0,0xC0,0xC0,0xC0,0xC2,0x66,0x3C,0x00,0x00,0x00,0x00},
    ['D'] = {0x00,0x00,0xF8,0x6C,0x66,0x66,0x66,0x66,0x66,0x66,0x6C,0xF8,0x00,0x00,0x00,0x00},
    ['E'] = {0x00,0x00,0xFE,0x66,0x62,0x68,0x78,0x68,0x60,0x62,0x66,0xFE,0x00,0x00,0x00,0x00},
    ['F'] = {0x00,0x00,0xFE,0x66,0x62,0x68,0x78,0x68,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00},
    ['G'] = {0x00,0x00,0x3C,0x66,0xC2,0xC0,0xC0,0xDE,0xC6,0xC6,0x66,0x3A,0x00,0x00,0x00,0x00},
    ['H'] = {0x00,0x00,0xC6,0xC6,0xC6,0xC6,0xFE,0xC6,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00},
    ['I'] = {0x00,0x00,0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    ['J'] = {0x00,0x00,0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0xCC,0xCC,0xCC,0x78,0x00,0x00,0x00,0x00},
    ['K'] = {0x00,0x00,0xE6,0x66,0x66,0x6C,0x78,0x78,0x6C,0x66,0x66,0xE6,0x00,0x00,0x00,0x00},
    ['L'] = {0x00,0x00,0xF0,0x60,0x60,0x60,0x60,0x60,0x60,0x62,0x66,0xFE,0x00,0x00,0x00,0x00},
    ['M'] = {0x00,0x00,0xC6,0xEE,0xFE,0xFE,0xD6,0xC6,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00},
    ['N'] = {0x00,0x00,0xC6,0xE6,0xF6,0xFE,0xDE,0xCE,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00},
    ['O'] = {0x00,0x00,0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['P'] = {0x00,0x00,0xFC,0x66,0x66,0x66,0x7C,0x60,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00},
    ['Q'] = {0x00,0x00,0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xD6,0xDE,0x7C,0x06,0x06,0x00,0x00},
    ['R'] = {0x00,0x00,0xFC,0x66,0x66,0x66,0x7C,0x6C,0x66,0x66,0x66,0xE6,0x00,0x00,0x00,0x00},
    ['S'] = {0x00,0x00,0x7C,0xC6,0xC6,0x60,0x38,0x0C,0x06,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['T'] = {0x00,0x00,0xFF,0xDB,0x99,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    ['U'] = {0x00,0x00,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['V'] = {0x00,0x00,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x6C,0x38,0x10,0x00,0x00,0x00,0x00},
    ['W'] = {0x00,0x00,0xC6,0xC6,0xC6,0xC6,0xD6,0xD6,0xD6,0xFE,0xEE,0x6C,0x00,0x00,0x00,0x00},
    ['X'] = {0x00,0x00,0xC6,0xC6,0x6C,0x6C,0x38,0x38,0x6C,0x6C,0xC6,0xC6,0x00,0x00,0x00,0x00},
    ['Y'] = {0x00,0x00,0xC3,0xC3,0x66,0x66,0x3C,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    ['Z'] = {0x00,0x00,0xFE,0xC6,0x86,0x0C,0x18,0x30,0x60,0xC2,0xC6,0xFE,0x00,0x00,0x00,0x00},
    /* 其他符号 */
    ['['] = {0x00,0x00,0x3C,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x30,0x3C,0x00,0x00,0x00,0x00},
    ['\\'] = {0x00,0x00,0xC0,0x60,0x30,0x18,0x0C,0x06,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    [']'] = {0x00,0x00,0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00,0x00,0x00,0x00},
    ['^'] = {0x00,0x00,0x10,0x38,0x6C,0xC6,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    ['_'] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0x00},
    ['`'] = {0x00,0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 小写字母a-z */
    ['a'] = {0x00,0x00,0x00,0x00,0x00,0x78,0x0C,0x7C,0xCC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00},
    ['b'] = {0x00,0x00,0xE0,0x60,0x60,0x78,0x6C,0x66,0x66,0x66,0x66,0x7C,0x00,0x00,0x00,0x00},
    ['c'] = {0x00,0x00,0x00,0x00,0x00,0x7C,0xC6,0xC0,0xC0,0xC0,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['d'] = {0x00,0x00,0x1C,0x0C,0x0C,0x3C,0x6C,0xCC,0xCC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00},
    ['e'] = {0x00,0x00,0x00,0x00,0x00,0x7C,0xC6,0xFE,0xC0,0xC0,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['f'] = {0x00,0x00,0x38,0x6C,0x64,0x60,0xF0,0x60,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00},
    ['g'] = {0x00,0x00,0x00,0x00,0x00,0x76,0xCC,0xCC,0xCC,0xCC,0xCC,0x7C,0x0C,0xCC,0x78,0x00},
    ['h'] = {0x00,0x00,0xE0,0x60,0x60,0x6C,0x76,0x66,0x66,0x66,0x66,0xE6,0x00,0x00,0x00,0x00},
    ['i'] = {0x00,0x00,0x18,0x18,0x00,0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    ['j'] = {0x00,0x00,0x06,0x06,0x00,0x0E,0x06,0x06,0x06,0x06,0x06,0x06,0x66,0x66,0x3C,0x00},
    ['k'] = {0x00,0x00,0xE0,0x60,0x60,0x66,0x6C,0x78,0x78,0x6C,0x66,0xE6,0x00,0x00,0x00,0x00},
    ['l'] = {0x00,0x00,0x38,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x3C,0x00,0x00,0x00,0x00},
    ['m'] = {0x00,0x00,0x00,0x00,0x00,0xEC,0xFE,0xD6,0xD6,0xD6,0xD6,0xC6,0x00,0x00,0x00,0x00},
    ['n'] = {0x00,0x00,0x00,0x00,0x00,0xDC,0x66,0x66,0x66,0x66,0x66,0x66,0x00,0x00,0x00,0x00},
    ['o'] = {0x00,0x00,0x00,0x00,0x00,0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['p'] = {0x00,0x00,0x00,0x00,0x00,0xDC,0x66,0x66,0x66,0x66,0x66,0x7C,0x60,0x60,0xF0,0x00},
    ['q'] = {0x00,0x00,0x00,0x00,0x00,0x76,0xCC,0xCC,0xCC,0xCC,0xCC,0x7C,0x0C,0x0C,0x1E,0x00},
    ['r'] = {0x00,0x00,0x00,0x00,0x00,0xDC,0x76,0x66,0x60,0x60,0x60,0xF0,0x00,0x00,0x00,0x00},
    ['s'] = {0x00,0x00,0x00,0x00,0x00,0x7C,0xC6,0x60,0x38,0x0C,0xC6,0x7C,0x00,0x00,0x00,0x00},
    ['t'] = {0x00,0x00,0x10,0x30,0x30,0xFC,0x30,0x30,0x30,0x30,0x36,0x1C,0x00,0x00,0x00,0x00},
    ['u'] = {0x00,0x00,0x00,0x00,0x00,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00},
    ['v'] = {0x00,0x00,0x00,0x00,0x00,0xC6,0xC6,0xC6,0xC6,0xC6,0x6C,0x38,0x00,0x00,0x00,0x00},
    ['w'] = {0x00,0x00,0x00,0x00,0x00,0xC6,0xC6,0xD6,0xD6,0xD6,0xFE,0x6C,0x00,0x00,0x00,0x00},
    ['x'] = {0x00,0x00,0x00,0x00,0x00,0xC6,0x6C,0x38,0x38,0x38,0x6C,0xC6,0x00,0x00,0x00,0x00},
    ['y'] = {0x00,0x00,0x00,0x00,0x00,0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x7E,0x06,0x0C,0xF8,0x00},
    ['z'] = {0x00,0x00,0x00,0x00,0x00,0xFE,0xCC,0x18,0x30,0x60,0xC6,0xFE,0x00,0x00,0x00,0x00},
    ['{'] = {0x00,0x00,0x0E,0x18,0x18,0x18,0x70,0x18,0x18,0x18,0x18,0x0E,0x00,0x00,0x00,0x00},
    ['|'] = {0x00,0x00,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00,0x00,0x00,0x00},
    ['}'] = {0x00,0x00,0x70,0x18,0x18,0x18,0x0E,0x18,0x18,0x18,0x18,0x70,0x00,0x00,0x00,0x00},
    ['~'] = {0x00,0x00,0x76,0xDC,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
};

/**
 * @brief 将RGBA颜色分量组合成32位颜色值
 * 
 * 将红、绿、蓝、透明度四个分量组合成一个32位的ARGB颜色值
 * 
 * @param r 红色分量 (0-255)
 * @param g 绿色分量 (0-255)
 * @param b 蓝色分量 (0-255)
 * @param a 透明度分量 (0-255, 255表示完全不透明)
 * @return unsigned int 组合后的32位颜色值 (ARGB格式)
 */
static unsigned int make_color(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    /* 按ARGB顺序组合颜色分量：高字节到低字节依次为A、R、G、B */
    return (a << 24) | (r << 16) | (g << 8) | b;
}

/* ==================== SDL2渲染模式实现 ==================== */
#ifdef USE_SDL2

/* 全局帧缓冲区指针，用于SDL2渲染回调 */
static FrameBuffer *g_fb_ptr = NULL;

/**
 * @brief 使用SDL2初始化帧缓冲区
 * 
 * 创建SDL2窗口、渲染器和纹理，用于硬件加速渲染
 * 
 * @param fb 帧缓冲区结构体指针
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
static int fb_init_sdl2(FrameBuffer *fb)
{
    /* 初始化SDL视频子系统 */
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL_Init failed: %s\n", SDL_GetError());  /* 打印错误信息 */
        return FAILURE;  /* 初始化失败 */
    }
    
    /* 初始化SDL_image库，支持PNG和JPG格式 */
    if (IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) == 0) {
        printf("IMG_Init warning: %s\n", IMG_GetError());  /* 警告但不致命 */
    }
    
    /* 创建SDL窗口 */
    sdl_window = SDL_CreateWindow("SmartBox",           /* 窗口标题 */
                                   SDL_WINDOWPOS_CENTERED, /* 窗口X位置：居中 */
                                   SDL_WINDOWPOS_CENTERED, /* 窗口Y位置：居中 */
                                   SCREEN_WIDTH, SCREEN_HEIGHT, /* 窗口尺寸 */
                                   SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE); /* 窗口标志 */
    /* 检查窗口创建是否成功 */
    if (sdl_window == NULL) {
        printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();  /* 清理SDL */
        return FAILURE;
    }
    
    /* 创建硬件加速渲染器 */
    sdl_renderer = SDL_CreateRenderer(sdl_window, -1, 
                                       SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    /* 如果硬件加速失败，尝试软件渲染 */
    if (sdl_renderer == NULL) {
        sdl_renderer = SDL_CreateRenderer(sdl_window, -1, SDL_RENDERER_SOFTWARE);
    }
    /* 检查渲染器创建是否成功 */
    if (sdl_renderer == NULL) {
        printf("SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(sdl_window);  /* 销毁窗口 */
        SDL_Quit();  /* 清理SDL */
        return FAILURE;
    }
    
    /* 创建纹理用于存储帧缓冲区数据 */
    sdl_texture = SDL_CreateTexture(sdl_renderer,
                                     SDL_PIXELFORMAT_ARGB8888,  /* 像素格式：32位ARGB */
                                     SDL_TEXTUREACCESS_STREAMING, /* 访问模式：流式 */
                                     SCREEN_WIDTH, SCREEN_HEIGHT); /* 纹理尺寸 */
    /* 检查纹理创建是否成功 */
    if (sdl_texture == NULL) {
        printf("SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(sdl_renderer);  /* 销毁渲染器 */
        SDL_DestroyWindow(sdl_window);      /* 销毁窗口 */
        SDL_Quit();  /* 清理SDL */
        return FAILURE;
    }
    
    /* 初始化帧缓冲区属性 */
    fb->fd = -1;  /* SDL2模式不使用文件描述符 */
    fb->width = SCREEN_WIDTH;   /* 设置宽度 */
    fb->height = SCREEN_HEIGHT; /* 设置高度 */
    fb->bpp = 32;  /* 每像素32位（ARGB格式） */
    fb->screensize = fb->width * fb->height * fb->bpp / 8;  /* 计算屏幕大小（字节） */
    
    /* 分配帧缓冲区内存 */
    fb->fb_mem = (unsigned int*)malloc(fb->screensize);
    if (fb->fb_mem == NULL) {
        perror("malloc framebuffer");  /* 打印错误信息 */
        SDL_DestroyTexture(sdl_texture);   /* 销毁纹理 */
        SDL_DestroyRenderer(sdl_renderer); /* 销毁渲染器 */
        SDL_DestroyWindow(sdl_window);     /* 销毁窗口 */
        SDL_Quit();  /* 清理SDL */
        return FAILURE;
    }
    
    /* 将帧缓冲区内存清零 */
    memset(fb->fb_mem, 0, fb->screensize);
    
    /* 打印初始化成功信息 */
    printf("SDL2 initialized: %dx%d\n", fb->width, fb->height);
    
    return SUCCESS;  /* 初始化成功 */
}

/**
 * @brief 将帧缓冲区内容呈现到屏幕（SDL2模式）
 * 
 * 将内存中的帧缓冲区数据更新到SDL纹理并渲染到窗口
 */
void fb_present(void)
{
    /* 检查纹理和渲染器是否有效，且没有活动的SDL表面 */
    if (sdl_texture && sdl_renderer && sdl_surface == NULL) {
        /* 更新纹理数据 */
        SDL_UpdateTexture(sdl_texture, NULL, g_fb_ptr ? g_fb_ptr->fb_mem : NULL, SCREEN_WIDTH * 4);
        /* 清除渲染器 */
        SDL_RenderClear(sdl_renderer);
        /* 将纹理复制到渲染器 */
        SDL_RenderCopy(sdl_renderer, sdl_texture, NULL, NULL);
        /* 呈现渲染结果 */
        SDL_RenderPresent(sdl_renderer);
    }
}

/**
 * @brief 轮询SDL事件
 * 
 * 检查是否有待处理的SDL事件
 * 
 * @param event 事件结构体指针
 * @return int 有事件返回1，无事件返回0
 */
int fb_poll_event(void *event)
{
    SDL_Event *sdl_event = (SDL_Event*)event;  /* 类型转换 */
    return SDL_PollEvent(sdl_event);  /* 轮询事件 */
}

/**
 * @brief 获取鼠标当前位置
 * 
 * @param x 存储鼠标X坐标的指针
 * @param y 存储鼠标Y坐标的指针
 * @return int 返回鼠标按钮状态
 */
int fb_get_mouse_pos(int *x, int *y)
{
    return SDL_GetMouseState(x, y);  /* 获取鼠标状态 */
}

#endif /* USE_SDL2 */

/* ==================== Linux Framebuffer渲染模式实现 ==================== */

/**
 * @brief 使用Linux Framebuffer初始化帧缓冲区
 * 
 * 打开/dev/fb0设备并映射到内存，用于直接硬件渲染
 * 
 * @param fb 帧缓冲区结构体指针
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
static int fb_init_legacy(FrameBuffer *fb)
{
    struct fb_var_screeninfo vinfo;  /* 可变屏幕信息 */
    struct fb_fix_screeninfo finfo;  /* 固定屏幕信息 */
    int i;  /* 循环计数器 */
    
    /* 尝试打开可用的帧缓冲区设备 */
    for (i = 0; fb_devices[i] != NULL; i++) {
        fb->fd = open(fb_devices[i], O_RDWR);  /* 以读写方式打开设备 */
        if (fb->fd >= 0) {
            printf("Found framebuffer device: %s\n", fb_devices[i]);  /* 找到设备 */
            break;  /* 成功打开，退出循环 */
        }
    }
    
    /* 检查是否成功打开设备 */
    if (fb->fd < 0) {
        return FAILURE;  /* 没有找到可用设备 */
    }
    
    /* 获取可变屏幕信息（分辨率、颜色深度等） */
    if (ioctl(fb->fd, FBIOGET_VSCREENINFO, &vinfo)) {
        perror("get variable screen info");  /* 打印错误信息 */
        close(fb->fd);  /* 关闭设备 */
        return FAILURE;
    }
    
    /* 获取固定屏幕信息（显存大小、行长度等） */
    if (ioctl(fb->fd, FBIOGET_FSCREENINFO, &finfo)) {
        perror("get fixed screen info");  /* 打印错误信息 */
        close(fb->fd);  /* 关闭设备 */
        return FAILURE;
    }
    
    /* 从屏幕信息中提取参数 */
    fb->width = vinfo.xres;   /* 水平分辨率 */
    fb->height = vinfo.yres;  /* 垂直分辨率 */
    fb->bpp = vinfo.bits_per_pixel;  /* 每像素位数 */
    fb->screensize = fb->width * fb->height * fb->bpp / 8;  /* 屏幕大小（字节） */
    
    /* 将帧缓冲区映射到进程内存空间 */
    fb->fb_mem = (unsigned int*)mmap(NULL,              /* 让内核选择映射地址 */
                                      fb->screensize,    /* 映射大小 */
                                      PROT_READ | PROT_WRITE, /* 读写权限 */
                                      MAP_SHARED,        /* 共享映射 */
                                      fb->fd,            /* 文件描述符 */
                                      0);                /* 偏移量 */
    /* 检查映射是否成功 */
    if (fb->fb_mem == MAP_FAILED) {
        perror("mmap framebuffer");  /* 打印错误信息 */
        close(fb->fd);  /* 关闭设备 */
        return FAILURE;
    }
    
    /* 打印帧缓冲区信息 */
    printf("Framebuffer: %dx%d %dbpp\n", fb->width, fb->height, fb->bpp);
    
    return SUCCESS;  /* 初始化成功 */
}

/**
 * @brief 使用软件模拟初始化帧缓冲区
 * 
 * 当没有硬件帧缓冲区时，使用内存模拟
 * 
 * @param fb 帧缓冲区结构体指针
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
static int fb_init_software(FrameBuffer *fb)
{
    /* 设置帧缓冲区属性 */
    fb->fd = -1;  /* 不使用文件描述符 */
    fb->width = SCREEN_WIDTH;   /* 设置宽度 */
    fb->height = SCREEN_HEIGHT; /* 设置高度 */
    fb->bpp = 32;  /* 每像素32位 */
    fb->screensize = fb->width * fb->height * fb->bpp / 8;  /* 计算屏幕大小 */
    
    /* 分配帧缓冲区内存 */
    fb->fb_mem = (unsigned int*)malloc(fb->screensize);
    if (fb->fb_mem == NULL) {
        perror("malloc framebuffer");  /* 打印错误信息 */
        return FAILURE;
    }
    
    /* 将帧缓冲区内存清零 */
    memset(fb->fb_mem, 0, fb->screensize);
    
    /* 打印软件模拟信息 */
    printf("Software framebuffer: %dx%d %dbpp (no hardware acceleration)\n", 
           fb->width, fb->height, fb->bpp);
    
    return SUCCESS;  /* 初始化成功 */
}

/**
 * @brief 初始化帧缓冲区
 * 
 * 根据编译选项选择合适的渲染后端进行初始化
 * 
 * @param fb 帧缓冲区结构体指针
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
int fb_init(FrameBuffer *fb)
{
    /* 清零帧缓冲区结构体 */
    memset(fb, 0, sizeof(FrameBuffer));
    
#ifdef USE_SDL2
    /* SDL2模式：尝试初始化SDL2 */
    if (fb_init_sdl2(fb) == SUCCESS) {
        g_fb_ptr = fb;  /* 保存全局指针 */
        return SUCCESS;
    }
#else
    /* Framebuffer模式：尝试初始化Linux Framebuffer */
    if (fb_init_legacy(fb) == SUCCESS) {
        return SUCCESS;
    }
#endif
    
    /* 如果硬件初始化失败，使用软件模拟 */
    printf("No display available, using software fallback\n");
    return fb_init_software(fb);
}

/**
 * @brief 销毁帧缓冲区并释放资源
 * 
 * 释放所有分配的资源，关闭设备，清理SDL2
 * 
 * @param fb 帧缓冲区结构体指针
 */
void fb_destroy(FrameBuffer *fb)
{
#ifdef USE_SDL2
    /* 销毁SDL纹理 */
    if (sdl_texture) {
        SDL_DestroyTexture(sdl_texture);
        sdl_texture = NULL;
    }
    /* 销毁SDL渲染器 */
    if (sdl_renderer) {
        SDL_DestroyRenderer(sdl_renderer);
        sdl_renderer = NULL;
    }
    /* 销毁SDL窗口 */
    if (sdl_window) {
        SDL_DestroyWindow(sdl_window);
        sdl_window = NULL;
    }
    /* 清理SDL_image库 */
    IMG_Quit();
    /* 清理SDL库 */
    SDL_Quit();
#endif
    
    /* 释放帧缓冲区资源 */
    if (fb->fd >= 0) {
        /* 如果使用了mmap映射，需要解除映射 */
        if (fb->fb_mem != NULL && fb->fb_mem != MAP_FAILED) {
            munmap(fb->fb_mem, fb->screensize);  /* 解除内存映射 */
        }
        close(fb->fd);  /* 关闭设备文件 */
    } else if (fb->fb_mem != NULL) {
        /* 如果是malloc分配的内存，直接释放 */
        free(fb->fb_mem);
    }
    
    /* 重置指针 */
    fb->fb_mem = NULL;
    fb->fd = -1;
    g_fb_ptr = NULL;
}

/* ==================== 基本图形绘制函数 ==================== */

/**
 * @brief 在指定位置绘制一个像素点
 * 
 * @param fb 帧缓冲区指针
 * @param x X坐标
 * @param y Y坐标
 * @param color 像素颜色（ARGB格式）
 */
void fb_draw_point(FrameBuffer *fb, int x, int y, unsigned int color)
{
    /* 边界检查：确保坐标在屏幕范围内 */
    if (x < 0 || x >= (int)fb->width || y < 0 || y >= (int)fb->height) {
        return;  /* 坐标超出范围，不绘制 */
    }
    /* 在帧缓冲区中设置像素颜色 */
    fb->fb_mem[y * fb->width + x] = color;
}

/**
 * @brief 绘制矩形边框
 * 
 * @param fb 帧缓冲区指针
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param w 矩形宽度
 * @param h 矩形高度
 * @param color 边框颜色
 */
void fb_draw_rect(FrameBuffer *fb, int x, int y, int w, int h, unsigned int color)
{
    int i;  /* 循环计数器 */
    
    /* 绘制上边和下边 */
    for (i = 0; i < w; i++) {
        fb_draw_point(fb, x + i, y, color);         /* 上边 */
        fb_draw_point(fb, x + i, y + h - 1, color); /* 下边 */
    }
    
    /* 绘制左边和右边 */
    for (i = 0; i < h; i++) {
        fb_draw_point(fb, x, y + i, color);         /* 左边 */
        fb_draw_point(fb, x + w - 1, y + i, color); /* 右边 */
    }
}

/**
 * @brief 绘制填充矩形
 * 
 * @param fb 帧缓冲区指针
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param w 矩形宽度
 * @param h 矩形高度
 * @param color 填充颜色
 */
void fb_draw_rect_fill(FrameBuffer *fb, int x, int y, int w, int h, unsigned int color)
{
    int i, j;  /* 循环计数器 */
    
    /* 遍历矩形区域内的每个像素 */
    for (i = 0; i < h; i++) {
        for (j = 0; j < w; j++) {
            fb_draw_point(fb, x + j, y + i, color);  /* 绘制像素 */
        }
    }
}

/**
 * @brief 绘制直线（Bresenham算法）
 * 
 * 使用Bresenham直线算法绘制任意角度的直线
 * 
 * @param fb 帧缓冲区指针
 * @param x1 起点X坐标
 * @param y1 起点Y坐标
 * @param x2 终点X坐标
 * @param y2 终点Y坐标
 * @param color 线条颜色
 */
void fb_draw_line(FrameBuffer *fb, int x1, int y1, int x2, int y2, unsigned int color)
{
    int dx = abs(x2 - x1);  /* X方向距离的绝对值 */
    int dy = abs(y2 - y1);  /* Y方向距离的绝对值 */
    int sx = (x1 < x2) ? 1 : -1;  /* X方向步进 */
    int sy = (y1 < y2) ? 1 : -1;  /* Y方向步进 */
    int err = dx - dy;  /* 误差项 */
    int e2;  /* 误差项的两倍 */
    
    /* Bresenham直线算法主循环 */
    while (1) {
        fb_draw_point(fb, x1, y1, color);  /* 绘制当前点 */
        
        /* 检查是否到达终点 */
        if (x1 == x2 && y1 == y2) {
            break;  /* 直线绘制完成 */
        }
        
        /* 计算下一步 */
        e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;  /* 更新误差项 */
            x1 += sx;   /* X方向步进 */
        }
        if (e2 < dx) {
            err += dx;  /* 更新误差项 */
            y1 += sy;   /* Y方向步进 */
        }
    }
}

/**
 * @brief 绘制圆形边框（中点圆算法）
 * 
 * 使用中点圆算法绘制圆形
 * 
 * @param fb 帧缓冲区指针
 * @param cx 圆心X坐标
 * @param cy 圆心Y坐标
 * @param r 半径
 * @param color 圆形颜色
 */
void fb_draw_circle(FrameBuffer *fb, int cx, int cy, int r, unsigned int color)
{
    int x = 0;      /* 当前X坐标（相对于圆心） */
    int y = r;      /* 当前Y坐标（相对于圆心） */
    int d = 3 - 2 * r;  /* 决策参数 */
    
    /* 中点圆算法主循环 */
    while (x <= y) {
        /* 利用圆的八分对称性，一次绘制8个点 */
        fb_draw_point(fb, cx + x, cy + y, color);  /* 第1象限 */
        fb_draw_point(fb, cx - x, cy + y, color);  /* 第2象限 */
        fb_draw_point(fb, cx + x, cy - y, color);  /* 第8象限 */
        fb_draw_point(fb, cx - x, cy - y, color);  /* 第7象限 */
        fb_draw_point(fb, cx + y, cy + x, color);  /* 第1象限（交换xy） */
        fb_draw_point(fb, cx - y, cy + x, color);  /* 第2象限（交换xy） */
        fb_draw_point(fb, cx + y, cy - x, color);  /* 第8象限（交换xy） */
        fb_draw_point(fb, cx - y, cy - x, color);  /* 第7象限（交换xy） */
        
        /* 更新决策参数 */
        if (d < 0) {
            d = d + 4 * x + 6;  /* 选择内点 */
        } else {
            d = d + 4 * (x - y) + 10;  /* 选择外点 */
            y--;  /* Y坐标减1 */
        }
        x++;  /* X坐标加1 */
    }
}

/**
 * @brief 绘制填充圆形
 * 
 * 通过遍历圆的外接矩形，检查每个点是否在圆内
 * 
 * @param fb 帧缓冲区指针
 * @param cx 圆心X坐标
 * @param cy 圆心Y坐标
 * @param r 半径
 * @param color 填充颜色
 */
void fb_draw_circle_fill(FrameBuffer *fb, int cx, int cy, int r, unsigned int color)
{
    int x, y;  /* 循环计数器 */
    
    /* 遍历圆的外接矩形 */
    for (y = -r; y <= r; y++) {
        for (x = -r; x <= r; x++) {
            /* 检查点是否在圆内：x² + y² <= r² */
            if (x * x + y * y <= r * r) {
                fb_draw_point(fb, cx + x, cy + y, color);  /* 绘制像素 */
            }
        }
    }
}

/**
 * @brief 清屏（用指定颜色填充整个屏幕）
 * 
 * @param fb 帧缓冲区指针
 * @param color 填充颜色
 */
void fb_clear(FrameBuffer *fb, unsigned int color)
{
    int i;  /* 循环计数器 */
    
    /* 遍历所有像素并设置颜色 */
    for (i = 0; i < (int)(fb->width * fb->height); i++) {
        fb->fb_mem[i] = color;
    }
}

/* ==================== 图片加载和显示函数 ==================== */

#ifdef USE_SDL2

/**
 * @brief 加载并显示图片（SDL2版本）
 * 
 * 支持BMP、PNG、JPG等多种图片格式
 * 
 * @param fb 帧缓冲区指针
 * @param bmp_path 图片文件路径
 * @param x 显示位置X坐标
 * @param y 显示位置Y坐标
 */
void fb_draw_bmp(FrameBuffer *fb, const char *bmp_path, int x, int y)
{
    /* 尝试使用SDL_image加载图片（支持多种格式） */
    SDL_Surface *surface = IMG_Load(bmp_path);
    if (surface == NULL) {
        /* 如果SDL_image失败，尝试使用SDL原生BMP加载 */
        surface = SDL_LoadBMP(bmp_path);
    }
    /* 检查是否成功加载 */
    if (surface == NULL) {
        return;  /* 加载失败，直接返回 */
    }
    
    /* 将图片转换为ARGB8888格式 */
    SDL_Surface *converted = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(surface);  /* 释放原始表面 */
    
    /* 检查转换是否成功 */
    if (converted == NULL) {
        return;  /* 转换失败 */
    }
    
    int i, j;  /* 循环计数器 */
    unsigned int *pixels = (unsigned int*)converted->pixels;  /* 像素数据指针 */
    int src_w = converted->w;  /* 图片宽度 */
    int src_h = converted->h;  /* 图片高度 */
    
    /* 逐像素复制到帧缓冲区 */
    for (i = 0; i < src_h; i++) {
        for (j = 0; j < src_w; j++) {
            unsigned int color = pixels[i * src_w + j];  /* 获取像素颜色 */
            fb_draw_point(fb, x + j, y + i, color);  /* 绘制到帧缓冲区 */
        }
    }
    
    SDL_FreeSurface(converted);  /* 释放转换后的表面 */
}

/**
 * @brief 加载并显示缩放后的图片（SDL2版本）
 * 
 * @param fb 帧缓冲区指针
 * @param bmp_path 图片文件路径
 * @param x 显示位置X坐标
 * @param y 显示位置Y坐标
 * @param scale 缩放比例（1.0为原始大小）
 */
void fb_draw_bmp_scaled(FrameBuffer *fb, const char *bmp_path, int x, int y, float scale)
{
    /* 加载图片 */
    SDL_Surface *surface = IMG_Load(bmp_path);
    if (surface == NULL) {
        surface = SDL_LoadBMP(bmp_path);
    }
    if (surface == NULL) {
        return;  /* 加载失败 */
    }
    
    /* 转换为ARGB8888格式 */
    SDL_Surface *converted = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(surface);
    
    if (converted == NULL) {
        return;  /* 转换失败 */
    }
    
    /* 计算缩放后的尺寸 */
    int src_w = converted->w;  /* 原始宽度 */
    int src_h = converted->h;  /* 原始高度 */
    int dst_w = (int)(src_w * scale);  /* 目标宽度 */
    int dst_h = (int)(src_h * scale);  /* 目标高度 */
    
    unsigned int *pixels = (unsigned int*)converted->pixels;  /* 像素数据 */
    
    int i, j;  /* 循环计数器 */
    /* 逐像素复制并进行最近邻插值缩放 */
    for (i = 0; i < dst_h; i++) {
        for (j = 0; j < dst_w; j++) {
            /* 计算源图片中的对应位置 */
            int src_x = (int)(j / scale);
            int src_y = (int)(i / scale);
            /* 边界检查 */
            if (src_x >= src_w) src_x = src_w - 1;
            if (src_y >= src_h) src_y = src_h - 1;
            /* 获取像素颜色并绘制 */
            unsigned int color = pixels[src_y * src_w + src_x];
            fb_draw_point(fb, x + j, y + i, color);
        }
    }
    
    SDL_FreeSurface(converted);  /* 释放表面 */
}

#else /* 非SDL2版本 */

/**
 * @brief 加载并显示BMP图片（非SDL2版本）
 * 
 * 直接解析BMP文件格式进行加载
 * 
 * @param fb 帧缓冲区指针
 * @param bmp_path BMP文件路径
 * @param x 显示位置X坐标
 * @param y 显示位置Y坐标
 */
void fb_draw_bmp(FrameBuffer *fb, const char *bmp_path, int x, int y)
{
    /* 打开BMP文件 */
    FILE *fp = fopen(bmp_path, "rb");
    if (fp == NULL) {
        return;  /* 文件打开失败 */
    }
    
    /* 读取BMP文件头（54字节） */
    unsigned char header[54];
    if (fread(header, 1, 54, fp) != 54) {
        fclose(fp);  /* 读取失败 */
        return;
    }
    
    /* 从文件头中提取图片信息 */
    int width = *(int*)&header[18];   /* 图片宽度（偏移18字节） */
    int height = *(int*)&header[22];  /* 图片高度（偏移22字节） */
    int bpp = *(short*)&header[28];   /* 每像素位数（偏移28字节） */
    
    /* 检查颜色深度（只支持24位和32位） */
    if (bpp != 24 && bpp != 32) {
        fclose(fp);
        return;  /* 不支持的格式 */
    }
    
    /* 计算每行字节数（BMP每行4字节对齐） */
    int row_size = (width * bpp / 8 + 3) & ~3;
    /* 分配行数据缓冲区 */
    unsigned char *row_data = (unsigned char*)malloc(row_size);
    
    int i, j;  /* 循环计数器 */
    /* 从下往上读取BMP数据（BMP存储顺序是从下到上） */
    for (i = height - 1; i >= 0; i--) {
        /* 读取一行数据 */
        if (fread(row_data, 1, row_size, fp) != row_size) {
            break;  /* 读取失败 */
        }
        
        /* 解析并绘制每个像素 */
        for (j = 0; j < width; j++) {
            /* BMP使用BGR顺序存储 */
            unsigned char b = row_data[j * (bpp / 8)];     /* 蓝色分量 */
            unsigned char g = row_data[j * (bpp / 8) + 1]; /* 绿色分量 */
            unsigned char r = row_data[j * (bpp / 8) + 2]; /* 红色分量 */
            /* 组合成ARGB颜色 */
            unsigned int color = make_color(r, g, b, 0xFF);
            fb_draw_point(fb, x + j, y + i, color);
        }
    }
    
    free(row_data);  /* 释放行数据缓冲区 */
    fclose(fp);      /* 关闭文件 */
}

/**
 * @brief 加载并显示缩放后的BMP图片（非SDL2版本）
 * 
 * @param fb 帧缓冲区指针
 * @param bmp_path BMP文件路径
 * @param x 显示位置X坐标
 * @param y 显示位置Y坐标
 * @param scale 缩放比例
 */
void fb_draw_bmp_scaled(FrameBuffer *fb, const char *bmp_path, int x, int y, float scale)
{
    /* 打开BMP文件 */
    FILE *fp = fopen(bmp_path, "rb");
    if (fp == NULL) {
        return;
    }
    
    /* 读取BMP文件头 */
    unsigned char header[54];
    if (fread(header, 1, 54, fp) != 54) {
        fclose(fp);
        return;
    }
    
    /* 提取图片信息 */
    int src_width = *(int*)&header[18];   /* 原始宽度 */
    int src_height = *(int*)&header[22];  /* 原始高度 */
    int bpp = *(short*)&header[28];       /* 每像素位数 */
    
    /* 检查格式 */
    if (bpp != 24 && bpp != 32) {
        fclose(fp);
        return;
    }
    
    /* 计算缩放后的尺寸 */
    int dst_width = (int)(src_width * scale);
    int dst_height = (int)(src_height * scale);
    
    /* 检查目标尺寸是否有效 */
    if (dst_width <= 0 || dst_height <= 0) {
        fclose(fp);
        return;
    }
    
    /* 计算行大小并分配内存 */
    int row_size = (src_width * bpp / 8 + 3) & ~3;
    unsigned char *bmp_data = (unsigned char*)malloc(src_height * row_size);
    
    int i;  /* 循环计数器 */
    /* 读取整个BMP数据 */
    for (i = src_height - 1; i >= 0; i--) {
        if (fread(bmp_data + i * row_size, 1, row_size, fp) != row_size) {
            free(bmp_data);
            fclose(fp);
            return;
        }
    }
    fclose(fp);  /* 关闭文件 */
    
    int j;  /* 循环计数器 */
    /* 进行最近邻插值缩放 */
    for (i = 0; i < dst_height; i++) {
        for (j = 0; j < dst_width; j++) {
            /* 计算源图片中的对应位置 */
            int src_x = (int)(j / scale);
            int src_y = (int)(i / scale);
            
            /* 边界检查 */
            if (src_x >= src_width) src_x = src_width - 1;
            if (src_y >= src_height) src_y = src_height - 1;
            
            /* 获取像素颜色 */
            unsigned char b = bmp_data[src_y * row_size + src_x * (bpp / 8)];
            unsigned char g = bmp_data[src_y * row_size + src_x * (bpp / 8) + 1];
            unsigned char r = bmp_data[src_y * row_size + src_x * (bpp / 8) + 2];
            unsigned int color = make_color(r, g, b, 0xFF);
            fb_draw_point(fb, x + j, y + i, color);
        }
    }
    
    free(bmp_data);  /* 释放BMP数据 */
}

#endif /* USE_SDL2 */

/**
 * @brief 在指定区域内显示图片（保持比例）
 * 
 * 图片会按比例缩放以适应指定区域，并居中显示
 * 
 * @param fb 帧缓冲区指针
 * @param bmp_path 图片文件路径
 * @param x 区域左上角X坐标
 * @param y 区域左上角Y坐标
 * @param max_w 区域最大宽度
 * @param max_h 区域最大高度
 */
void fb_draw_bmp_region(FrameBuffer *fb, const char *bmp_path, int x, int y, int max_w, int max_h)
{
#ifdef USE_SDL2
    /* SDL2版本：使用SDL_image加载图片 */
    SDL_Surface *surface = IMG_Load(bmp_path);
    if (surface == NULL) {
        surface = SDL_LoadBMP(bmp_path);
    }
    if (surface == NULL) {
        printf("Failed to load image: %s (%s)\n", bmp_path, IMG_GetError());
        return;
    }
    
    /* 转换为ARGB8888格式 */
    SDL_Surface *converted = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(surface);
    
    if (converted == NULL) {
        printf("Failed to convert surface: %s\n", bmp_path);
        return;
    }
    
    /* 获取图片尺寸 */
    int src_w = converted->w;
    int src_h = converted->h;
    
    /* 计算缩放比例（保持宽高比） */
    float scale_x = (float)max_w / src_w;
    float scale_y = (float)max_h / src_h;
    float scale = scale_x < scale_y ? scale_x : scale_y;  /* 选择较小的比例 */
    if (scale > 1.0f) scale = 1.0f;  /* 不放大图片 */
    
    /* 计算缩放后的尺寸和居中位置 */
    int dst_w = (int)(src_w * scale);
    int dst_h = (int)(src_h * scale);
    int start_x = x + (max_w - dst_w) / 2;  /* 水平居中 */
    int start_y = y + (max_h - dst_h) / 2;  /* 垂直居中 */
    
    unsigned int *pixels = (unsigned int*)converted->pixels;
    
    int i, j;
    /* 绘制缩放后的图片 */
    for (i = 0; i < dst_h; i++) {
        for (j = 0; j < dst_w; j++) {
            int src_x = (int)(j / scale);
            int src_y = (int)(i / scale);
            if (src_x >= src_w) src_x = src_w - 1;
            if (src_y >= src_h) src_y = src_h - 1;
            unsigned int color = pixels[src_y * src_w + src_x];
            fb_draw_point(fb, start_x + j, start_y + i, color);
        }
    }
    
    SDL_FreeSurface(converted);
#else
    /* 非SDL2版本：直接解析BMP */
    FILE *fp = fopen(bmp_path, "rb");
    if (fp == NULL) {
        return;
    }
    
    /* 读取BMP文件头 */
    unsigned char header[54];
    if (fread(header, 1, 54, fp) != 54) {
        fclose(fp);
        return;
    }
    
    /* 提取图片尺寸 */
    int width = *(int*)&header[18];
    int height = *(int*)&header[22];
    fclose(fp);
    
    /* 计算缩放比例 */
    float scale_x = (float)max_w / width;
    float scale_y = (float)max_h / height;
    float scale = scale_x < scale_y ? scale_x : scale_y;
    if (scale > 1.0f) scale = 1.0f;
    
    /* 计算缩放后的尺寸和位置 */
    int dst_width = (int)(width * scale);
    int dst_height = (int)(height * scale);
    int start_x = x + (max_w - dst_width) / 2;
    int start_y = y + (max_h - dst_height) / 2;
    
    /* 调用缩放显示函数 */
    fb_draw_bmp_scaled(fb, bmp_path, start_x, start_y, scale);
#endif
}

/**
 * @brief 在指定位置显示图片
 * 
 * @param fb 帧缓冲区指针
 * @param image_path 图片文件路径
 * @param x 显示位置X坐标
 * @param y 显示位置Y坐标
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
int fb_show_image(FrameBuffer *fb, const char *image_path, int x, int y)
{
#ifdef USE_SDL2
    /* SDL2版本：直接调用绘制函数 */
    fb_draw_bmp(fb, image_path, x, y);
    return SUCCESS;
#else
    /* 非SDL2版本：只支持BMP格式 */
    int len = strlen(image_path);
    if (len < 4) {
        return FAILURE;  /* 文件名太短 */
    }
    
    /* 检查文件扩展名 */
    if (strcmp(image_path + len - 4, ".bmp") == 0 ||
        strcmp(image_path + len - 4, ".BMP") == 0) {
        fb_draw_bmp(image_path, image_path, x, y);
        return SUCCESS;
    }
    
    return FAILURE;  /* 不支持的格式 */
#endif
}

/**
 * @brief 在屏幕中央显示图片
 * 
 * @param fb 帧缓冲区指针
 * @param image_path 图片文件路径
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
int fb_show_image_centered(FrameBuffer *fb, const char *image_path)
{
#ifdef USE_SDL2
    /* SDL2版本：加载图片获取尺寸 */
    SDL_Surface *surface = IMG_Load(image_path);
    if (surface == NULL) {
        surface = SDL_LoadBMP(image_path);
    }
    if (surface == NULL) {
        return FAILURE;
    }
    
    /* 获取图片尺寸 */
    int width = surface->w;
    int height = surface->h;
    SDL_FreeSurface(surface);
    
    /* 计算居中位置 */
    int x = (fb->width - width) / 2;
    int y = (fb->height - height) / 2;
    
    return fb_show_image(fb, image_path, x, y);
#else
    /* 非SDL2版本：解析BMP获取尺寸 */
    FILE *fp = fopen(image_path, "rb");
    if (fp == NULL) {
        return FAILURE;
    }
    
    unsigned char header[54];
    if (fread(header, 1, 54, fp) != 54) {
        fclose(fp);
        return FAILURE;
    }
    
    /* 获取图片尺寸 */
    int width = *(int*)&header[18];
    int height = *(int*)&header[22];
    fclose(fp);
    
    /* 计算居中位置 */
    int x = (fb->width - width) / 2;
    int y = (fb->height - height) / 2;
    
    return fb_show_image(fb, image_path, x, y);
#endif
}

/* ==================== 文字绘制函数 ==================== */

/**
 * @brief 在指定位置绘制单个字符
 * 
 * 使用内置的8x16点阵字体
 * 
 * @param fb 帧缓冲区指针
 * @param x X坐标
 * @param y Y坐标
 * @param c 要绘制的字符
 * @param color 字符颜色
 */
void fb_draw_char(FrameBuffer *fb, int x, int y, char c, unsigned int color)
{
    /* 检查字符是否在有效范围内 */
    if (c < 0 || c >= 128) {
        return;  /* 无效字符 */
    }
    
    /* 获取字符的点阵数据 */
    const unsigned char *char_data = font_data[(int)c];
    int i, j;  /* 循环计数器 */
    
    /* 遍历字符的每一行 */
    for (i = 0; i < FONT_HEIGHT; i++) {
        unsigned char line = char_data[i];  /* 获取当前行的点阵数据 */
        /* 遍历当前行的每一位 */
        for (j = 0; j < FONT_WIDTH; j++) {
            /* 检查当前位是否为1（需要绘制） */
            if (line & (0x80 >> j)) {
                fb_draw_point(fb, x + j, y + i, color);  /* 绘制像素点 */
            }
        }
    }
}

/**
 * @brief 在指定位置绘制字符串
 * 
 * @param fb 帧缓冲区指针
 * @param x X坐标
 * @param y Y坐标
 * @param str 要绘制的字符串
 * @param color 字符串颜色
 */
void fb_draw_string(FrameBuffer *fb, int x, int y, const char *str, unsigned int color)
{
    int i = 0;  /* 字符索引 */
    
    /* 遍历字符串中的每个字符 */
    while (str[i] != '\0') {
        /* 绘制当前字符 */
        fb_draw_char(fb, x + i * FONT_WIDTH, y, str[i], color);
        i++;  /* 移动到下一个字符 */
    }
}

/**
 * @brief 在屏幕中央绘制字符串（水平居中）
 * 
 * @param fb 帧缓冲区指针
 * @param y Y坐标
 * @param str 要绘制的字符串
 * @param color 字符串颜色
 */
void fb_draw_string_centered(FrameBuffer *fb, int y, const char *str, unsigned int color)
{
    int len = strlen(str);  /* 字符串长度 */
    /* 计算居中起始X坐标 */
    int x = (fb->width - len * FONT_WIDTH) / 2;
    /* 绘制字符串 */
    fb_draw_string(fb, x, y, str, color);
}

/**
 * @brief 绘制按钮
 * 
 * @param fb 帧缓冲区指针
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param w 按钮宽度
 * @param h 按钮高度
 * @param text 按钮文本
 * @param bg_color 背景颜色
 * @param border_color 边框颜色
 */
void fb_draw_button(FrameBuffer *fb, int x, int y, int w, int h, const char *text, unsigned int bg_color, unsigned int border_color)
{
    /* 绘制按钮背景 */
    fb_draw_rect_fill(fb, x, y, w, h, bg_color);
    /* 绘制按钮边框 */
    fb_draw_rect(fb, x, y, w, h, border_color);
    
    /* 计算文本居中位置 */
    int text_len = strlen(text);  /* 文本长度 */
    int text_x = x + (w - text_len * FONT_WIDTH) / 2;  /* 水平居中 */
    int text_y = y + (h - FONT_HEIGHT) / 2;  /* 垂直居中 */
    
    /* 绘制按钮文本（白色） */
    fb_draw_string(fb, text_x, text_y, text, 0xFFFFFFFF);
}

/**
 * @brief 复制帧缓冲区中的一个区域
 * 
 * @param fb 帧缓冲区指针
 * @param src_x 源区域左上角X坐标
 * @param src_y 源区域左上角Y坐标
 * @param dst_x 目标区域左上角X坐标
 * @param dst_y 目标区域左上角Y坐标
 * @param w 区域宽度
 * @param h 区域高度
 */
void fb_copy_region(FrameBuffer *fb, int src_x, int src_y, int dst_x, int dst_y, int w, int h)
{
    int i, j;  /* 循环计数器 */
    
    /* 遍历区域内的每个像素 */
    for (i = 0; i < h; i++) {
        for (j = 0; j < w; j++) {
            /* 计算源坐标和目标坐标 */
            int sx = src_x + j;
            int sy = src_y + i;
            int dx = dst_x + j;
            int dy = dst_y + i;
            
            /* 边界检查 */
            if (sx >= 0 && sx < (int)fb->width && sy >= 0 && sy < (int)fb->height &&
                dx >= 0 && dx < (int)fb->width && dy >= 0 && dy < (int)fb->height) {
                /* 复制像素 */
                fb->fb_mem[dy * fb->width + dx] = fb->fb_mem[sy * fb->width + sx];
            }
        }
    }
}

/**
 * @brief 绘制进度条
 * 
 * @param fb 帧缓冲区指针
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param w 进度条宽度
 * @param h 进度条高度
 * @param progress 进度百分比（0-100）
 * @param bg_color 背景颜色
 * @param fg_color 前景颜色（进度部分）
 */
void fb_draw_progress_bar(FrameBuffer *fb, int x, int y, int w, int h, int progress, unsigned int bg_color, unsigned int fg_color)
{
    /* 限制进度范围 */
    if (progress < 0) progress = 0;
    if (progress > 100) progress = 100;
    
    /* 绘制背景 */
    fb_draw_rect_fill(fb, x, y, w, h, bg_color);
    
    /* 计算并绘制进度部分 */
    int fill_width = w * progress / 100;  /* 进度填充宽度 */
    fb_draw_rect_fill(fb, x, y, fill_width, h, fg_color);
    
    /* 绘制边框 */
    fb_draw_rect(fb, x, y, w, h, 0xFFFFFFFF);
}

/* ==================== SDL2特定函数 ==================== */
#ifdef USE_SDL2

/**
 * @brief 更新屏幕显示（SDL2版本）
 * 
 * 将帧缓冲区内容更新到SDL纹理并呈现
 * 
 * @param fb 帧缓冲区指针
 */
void fb_update(FrameBuffer *fb)
{
    /* 检查纹理和渲染器是否有效 */
    if (sdl_texture && sdl_renderer) {
        /* 更新纹理数据 */
        SDL_UpdateTexture(sdl_texture, NULL, fb->fb_mem, fb->width * 4);
        /* 清除渲染器 */
        SDL_RenderClear(sdl_renderer);
        /* 将纹理复制到渲染器 */
        SDL_RenderCopy(sdl_renderer, sdl_texture, NULL, NULL);
        /* 呈现渲染结果 */
        SDL_RenderPresent(sdl_renderer);
    }
}

/**
 * @brief 处理SDL事件
 * 
 * 处理窗口关闭、鼠标点击、键盘输入等事件
 * 
 * @param app 应用上下文指针
 * @return int 继续运行返回TRUE，需要退出返回FALSE
 */
int fb_process_events(struct AppContext *app)
{
    SDL_Event event;  /* SDL事件结构体 */
    
    /* 轮询所有待处理的事件 */
    while (SDL_PollEvent(&event)) {
        /* 处理窗口关闭事件 */
        if (event.type == SDL_QUIT) {
            app->running = FALSE;  /* 设置退出标志 */
            return FALSE;  /* 返回FALSE表示需要退出 */
        }
        /* 处理鼠标按下事件 */
        else if (event.type == SDL_MOUSEBUTTONDOWN) {
            app->touch.event.pressed = TRUE;  /* 设置按下标志 */
            app->touch.event.x = event.button.x;  /* 记录X坐标 */
            app->touch.event.y = event.button.y;  /* 记录Y坐标 */
        }
        /* 处理鼠标释放事件 */
        else if (event.type == SDL_MOUSEBUTTONUP) {
            app->touch.event.pressed = FALSE;  /* 清除按下标志 */
            app->touch.event.x = event.button.x;  /* 记录X坐标 */
            app->touch.event.y = event.button.y;  /* 记录Y坐标 */
        }
        /* 处理鼠标移动事件 */
        else if (event.type == SDL_MOUSEMOTION) {
            /* 只有在鼠标按下时才跟踪移动 */
            if (event.motion.state & SDL_BUTTON_LMASK) {
                app->touch.event.x = event.motion.x;  /* 更新X坐标 */
                app->touch.event.y = event.motion.y;  /* 更新Y坐标 */
            }
        }
        /* 处理键盘按下事件 */
        else if (event.type == SDL_KEYDOWN) {
            /* ESC键退出程序 */
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                app->running = FALSE;  /* 设置退出标志 */
                return FALSE;  /* 返回FALSE表示需要退出 */
            }
        }
    }
    return TRUE;  /* 继续运行 */
}
#endif /* USE_SDL2 */
