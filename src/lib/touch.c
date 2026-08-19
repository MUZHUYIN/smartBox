/**
 * @file touch.c
 * @brief 触摸设备驱动模块实现
 * 
 * 本文件实现了触摸屏设备的输入处理功能，包括：
 * - 触摸设备初始化和销毁
 * - 触摸事件读取和解析
 * - 触摸坐标转换
 * - 触摸状态检测
 * 
 * 技术要点：
 * - 使用 Linux input 子系统读取触摸事件
 * - 支持单点触摸和多点触摸协议
 * - 坐标映射：将触摸屏坐标转换为屏幕坐标
 * - 非阻塞 I/O 模式
 * 
 * 触摸事件流程：
 * 1. 触摸屏硬件产生中断
 * 2. 内核驱动将事件放入 input 子系统
 * 3. 应用程序通过 /dev/input/eventX 读取事件
 * 4. 解析 EV_ABS（坐标）、EV_KEY（按键）、EV_SYN（同步）事件
 */

#include "touch.h"  /* 触摸设备头文件，包含数据结构定义和函数声明 */

/**
 * @brief 初始化触摸设备
 * 
 * 打开触摸设备文件，初始化触摸设备结构体。
 * 设备以非阻塞模式打开，避免读取时阻塞程序。
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int touch_init(TouchDevice *touch)
{
    /* 将整个 TouchDevice 结构体清零 */
    memset(touch, 0, sizeof(TouchDevice));
    
    /* 打开触摸设备文件 */
    /* TOUCH_DEVICE 通常定义为 "/dev/input/event0" 或类似路径 */
    /* O_RDONLY: 只读模式 */
    /* O_NONBLOCK: 非阻塞模式，read() 不会阻塞 */
    touch->fd = open(TOUCH_DEVICE, O_RDONLY | O_NONBLOCK);
    
    /* 如果打开失败，打印错误信息并返回失败 */
    if (touch->fd < 0) {
        perror("open touch device");
        return FAILURE;
    }
    
    /* 初始化触摸坐标为 0 */
    touch->x = 0;
    touch->y = 0;
    
    /* 初始化按下状态为 FALSE */
    touch->pressed = FALSE;
    
    return SUCCESS;
}

/**
 * @brief 销毁触摸设备
 * 
 * 关闭触摸设备文件描述符，释放资源。
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 */
void touch_destroy(TouchDevice *touch)
{
    /* 如果文件描述符有效，关闭它 */
    if (touch->fd >= 0) {
        close(touch->fd);
        touch->fd = -1;  /* 重置为无效值 */
    }
}

/**
 * @brief 读取触摸事件
 * 
 * 从触摸设备读取原始事件，解析并转换为触摸事件结构体。
 * 
 * 事件类型说明：
 * - EV_ABS: 绝对坐标事件，包含 X/Y 坐标
 * - EV_KEY: 按键事件，包含触摸按下/释放状态
 * - EV_SYN: 同步事件，表示一组事件传输完成
 * 
 * 坐标转换：
 * - 触摸屏原始坐标范围通常为 0-1023（X轴）和 0-599（Y轴）
 * - 需要映射到屏幕分辨率（SCREEN_WIDTH x SCREEN_HEIGHT）
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 * @param event 输出参数，存储解析后的触摸事件
 * @return 成功读取到完整事件返回 SUCCESS，否则返回 FAILURE
 */
int touch_read(TouchDevice *touch, TouchEvent *event)
{
    /* Linux input 事件结构体 */
    struct input_event ev;
    
    /* 读取字节数 */
    ssize_t bytes;
    
    /* 静态变量，保存当前的绝对坐标 */
    /* 使用 static 确保在多次调用之间保持状态 */
    static int abs_x = 0, abs_y = 0;
    
    /* 静态变量，保存当前的触摸按键状态 */
    static int btn_touch = 0;
    
    /* 初始化输出事件为当前状态 */
    event->x = touch->x;
    event->y = touch->y;
    event->pressed = touch->pressed;
    
    /* 从设备文件读取原始事件 */
    bytes = read(touch->fd, &ev, sizeof(ev));
    
    /* 如果读取的字节数不足，说明没有完整事件 */
    if (bytes < (ssize_t)sizeof(ev)) {
        return FAILURE;
    }
    
    /* 根据事件类型进行处理 */
    switch (ev.type) {
        /* 绝对坐标事件 */
        case EV_ABS:
            /* 根据坐标代码更新对应值 */
            switch (ev.code) {
                /* X 坐标（单点触摸协议） */
                case ABS_X:
                    abs_x = ev.value;
                    break;
                    
                /* Y 坐标（单点触摸协议） */
                case ABS_Y:
                    abs_y = ev.value;
                    break;
                    
                /* 多点触摸 X 坐标 */
                case ABS_MT_POSITION_X:
                    abs_x = ev.value;
                    break;
                    
                /* 多点触摸 Y 坐标 */
                case ABS_MT_POSITION_Y:
                    abs_y = ev.value;
                    break;
            }
            break;
            
        /* 按键事件 */
        case EV_KEY:
            /* BTN_TOUCH 表示触摸屏是否被触摸 */
            if (ev.code == BTN_TOUCH) {
                /* ev.value: 1 = 按下, 0 = 释放 */
                btn_touch = ev.value;
            }
            break;
            
        /* 同步事件 */
        case EV_SYN:
            /* 收到同步事件，表示一组事件传输完成 */
            /* 进行坐标映射转换 */
            /* 原始坐标范围 0-1023 映射到屏幕宽度 */
            touch->x = abs_x * SCREEN_WIDTH / 1024;
            
            /* 原始坐标范围 0-599 映射到屏幕高度 */
            touch->y = abs_y * SCREEN_HEIGHT / 600;
            
            /* 更新按下状态 */
            touch->pressed = btn_touch;
            
            /* 设置输出事件 */
            event->x = touch->x;
            event->y = touch->y;
            event->pressed = touch->pressed;
            
            /* 返回成功，表示读取到一个完整的触摸事件 */
            return SUCCESS;
    }
    
    /* 未收到同步事件，继续读取 */
    return FAILURE;
}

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
int touch_get_pos(TouchDevice *touch, int *x, int *y)
{
    /* 触摸事件结构体 */
    TouchEvent event;
    
    /* 循环读取事件直到检测到按下 */
    while (touch_read(touch, &event) == SUCCESS) {
        /* 如果检测到按下事件 */
        if (event.pressed) {
            /* 保存坐标 */
            *x = event.x;
            *y = event.y;
            return SUCCESS;
        }
    }
    
    return FAILURE;
}

/**
 * @brief 等待触摸释放
 * 
 * 阻塞等待直到触摸屏被释放（手指离开屏幕）。
 * 
 * @param touch 指向 TouchDevice 结构体的指针
 * @return 成功返回 SUCCESS
 */
int touch_wait_for_release(TouchDevice *touch)
{
    /* 触摸事件结构体 */
    TouchEvent event;
    
    /* 无限循环等待释放 */
    while (1) {
        /* 读取触摸事件 */
        if (touch_read(touch, &event) == SUCCESS) {
            /* 如果检测到释放（pressed 为 FALSE） */
            if (!event.pressed) {
                return SUCCESS;
            }
        }
        
        /* 休眠 10 毫秒，避免 CPU 占用过高 */
        usleep(10000);
    }
    
    return SUCCESS;
}
