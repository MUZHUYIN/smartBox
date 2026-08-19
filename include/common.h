/**
 * @file common.h
 * @brief 公共头文件 - 通用类型定义和宏定义
 * 
 * 本文件是整个项目的公共基础头文件，包含：
 * - 常用标准库头文件引用
 * - 通用宏定义（成功/失败、真/假、屏幕尺寸等）
 * - 路径和名称长度限制
 * 
 * 所有其他模块都应该包含此头文件以获取基础定义。
 * 
 * 使用方法：
 * #include "common.h"
 */

#ifndef _COMMON_H_
#define _COMMON_H_

/* ==============================================================================
 * 标准库头文件引用
 * ============================================================================== */

#include <stdio.h>      /* 标准输入输出：printf, scanf, fopen, fclose 等 */
#include <stdlib.h>     /* 标准库函数：malloc, free, exit, rand 等 */
#include <string.h>     /* 字符串操作：strlen, strcpy, strcmp, memset 等 */
#include <unistd.h>     /* POSIX 系统调用：read, write, close, sleep, usleep 等 */
#include <fcntl.h>      /* 文件控制：open, fcntl, O_RDONLY, O_WRONLY 等常量 */
#include <pthread.h>    /* POSIX 线程库：pthread_create, pthread_mutex_t 等 */
#include <sys/types.h>  /* 系统数据类型：pid_t, size_t, ssize_t 等 */
#include <sys/stat.h>   /* 文件状态：stat, mkdir, S_IRUSR 等权限常量 */
#include <sys/mman.h>   /* 内存映射：mmap, munmap, PROT_READ, MAP_SHARED 等 */
#include <sys/ioctl.h>  /* I/O 控制：ioctl 函数 */
#include <sys/wait.h>   /* 进程等待：wait, waitpid, WNOHANG 等 */
#include <linux/fb.h>   /* Linux 帧缓冲区：fb_var_screeninfo, fb_fix_screeninfo 等 */
#include <linux/input.h> /* Linux 输入子系统：input_event, EV_ABS, EV_KEY 等 */
#include <dirent.h>     /* 目录操作：DIR, opendir, readdir, closedir 等 */
#include <errno.h>      /* 错误码：errno, perror, EINVAL, ENOENT 等 */
#include <time.h>       /* 时间函数：time, localtime, strftime 等 */
#include <signal.h>     /* 信号处理：signal, SIGINT, SIGTERM 等 */

/* ==============================================================================
 * 函数返回值宏定义
 * ============================================================================== */

/**
 * @brief 操作成功返回值
 * 
 * 函数执行成功时返回此值。
 * 用于函数返回值判断，如：if (func() == SUCCESS)
 */
#define SUCCESS 0

/**
 * @brief 操作失败返回值
 * 
 * 函数执行失败时返回此值。
 * 用于函数返回值判断，如：if (func() == FAILURE)
 */
#define FAILURE -1

/* ==============================================================================
 * 布尔值宏定义
 * ============================================================================== */

/**
 * @brief 布尔真值
 * 
 * 用于条件判断和标志位设置。
 * 示例：int running = TRUE;
 */
#define TRUE 1

/**
 * @brief 布尔假值
 * 
 * 用于条件判断和标志位设置。
 * 示例：int stopped = FALSE;
 */
#define FALSE 0

/* ==============================================================================
 * 屏幕尺寸宏定义
 * ============================================================================== */

/**
 * @brief 屏幕宽度（像素）
 * 
 * 定义目标设备的屏幕水平分辨率。
 * 用于图形绘制、触摸坐标计算等。
 * 默认值：800 像素
 */
#define SCREEN_WIDTH 800

/**
 * @brief 屏幕高度（像素）
 * 
 * 定义目标设备的屏幕垂直分辨率。
 * 用于图形绘制、触摸坐标计算等。
 * 默认值：480 像素
 */
#define SCREEN_HEIGHT 480

/* ==============================================================================
 * 路径和名称长度限制
 * ============================================================================== */

/**
 * @brief 最大路径长度
 * 
 * 定义文件路径的最大字符数。
 * 用于文件路径字符串数组大小。
 * 示例：char filepath[MAX_PATH_LEN];
 */
#define MAX_PATH_LEN 256

/**
 * @brief 最大名称长度
 * 
 * 定义文件名、标题等名称的最大字符数。
 * 用于名称字符串数组大小。
 * 示例：char title[MAX_NAME_LEN];
 */
#define MAX_NAME_LEN 128

#endif /* _COMMON_H_ */
