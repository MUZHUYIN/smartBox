/**
 * @file touch.h
 * @brief 触摸设备驱动模块头文件
 * 
 * 本文件定义了触摸屏设备相关的数据结构和函数接口，
 * 用于读取和处理触摸输入事件。
 * 
 * 功能特性：
 * - 支持 Linux input 子系统
 * - 支持单点触摸和多点触摸协议
 * - 自动进行坐标映射转换
 * - 非阻塞事件读取
 * 
 * 使用方法：
 * 1. 调用 touch_init() 初始化触摸设备
 * 2. 调用 touch_read() 读取触摸事件
 * 3. 使用完毕后调用 touch_destroy() 销毁
 */

#ifndef _TOUCH_H_
#define _TOUCH_H_

#include "common.h"

/* ==============================================================================
 * 设备路径宏定义
 * ============================================================================== */

/**
 * @brief 触摸设备路径
 * 
 * Linux 系统中触摸设备的输入事件文件路径。
 * 通常为 /dev/input/event0 或 /dev/input/event1 等。
 * 具体路径取决于系统配置和设备连接顺序。
 */
#define TOUCH_DEVICE "/dev/input/event0"

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 触摸事件结构体
 * 
 * 存储单次触摸事件的信息，包括坐标和按下状态。
 */
typedef struct {
    int x;          /* 触摸点 X 坐标（屏幕坐标，已映射） */
                    /* 范围：0 ~ SCREEN_WIDTH-1 */
    
    int y;          /* 触摸点 Y 坐标（屏幕坐标，已映射） */
                    /* 范围：0 ~ SCREEN_HEIGHT-1 */
    
    int pressed;    /* 触摸按下状态 */
                    /* TRUE (1): 手指按下 */
                    /* FALSE (0): 手指释放 */
} TouchEvent;

/**
 * @brief 触摸设备结构体
 * 
 * 封装触摸设备的所有状态信息。
 */
typedef struct {
    int fd;         /* 设备文件描述符 */
                    /* 通过 open() 打开 TOUCH_DEVICE 获得 */
    
    int x;          /* 当前触摸点 X 坐标 */
    
    int y;          /* 当前触摸点 Y 坐标 */
    
    int pressed;    /* 当前触摸按下状态 */
    
    TouchEvent event;   /* 最近一次触摸事件 */
} TouchDevice;

/* ==============================================================================
 * 函数声明
 * ============================================================================== */

/**
 * @brief 初始化触摸设备
 * 
 * 打开触摸设备文件，初始化设备结构体。
 * 设备以非阻塞模式打开。
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int touch_init(TouchDevice *touch);

/**
 * @brief 销毁触摸设备
 * 
 * 关闭设备文件，释放资源。
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 */
void touch_destroy(TouchDevice *touch);

/**
 * @brief 读取触摸事件
 * 
 * 从触摸设备读取原始事件，解析并转换为屏幕坐标。
 * 
 * 事件类型：
 * - EV_ABS: 绝对坐标事件（X/Y 坐标）
 * - EV_KEY: 按键事件（触摸按下/释放）
 * - EV_SYN: 同步事件（事件组结束）
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 * @param event 输出参数，存储解析后的触摸事件
 * @return 成功读取到完整事件返回 SUCCESS，否则返回 FAILURE
 */
int touch_read(TouchDevice *touch, TouchEvent *event);

/**
 * @brief 获取触摸位置
 * 
 * 读取触摸事件直到检测到按下事件，返回触摸坐标。
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 * @param x 输出参数，触摸点 X 坐标
 * @param y 输出参数，触摸点 Y 坐标
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int touch_get_pos(TouchDevice *touch, int *x, int *y);

/**
 * @brief 等待触摸释放
 * 
 * 阻塞等待直到触摸屏被释放（手指离开屏幕）。
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 * @return 成功返回 SUCCESS
 */
int touch_wait_for_release(TouchDevice *touch);

#endif /* _TOUCH_H_ */
