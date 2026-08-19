# SmartBox 开发指南

## 目录

1. [开发环境搭建](#开发环境搭建)
2. [项目结构](#项目结构)
3. [编译和运行](#编译和运行)
4. [调试技巧](#调试技巧)
5. [代码规范](#代码规范)
6. [添加新功能](#添加新功能)
7. [常见问题](#常见问题)

---

## 开发环境搭建

### 硬件要求

| 项目 | 最低要求 | 推荐配置 |
|------|----------|----------|
| CPU | 双核 1GHz | 四核 1.5GHz+ |
| 内存 | 512MB | 1GB+ |
| 存储 | 100MB | 1GB+ |
| 显示 | 800×480 | 800×480 触摸屏 |

### 软件要求

#### 开发主机（用于交叉编译）

| 软件 | 版本 | 用途 |
|------|------|------|
| Ubuntu | 20.04 LTS | 开发操作系统 |
| GCC | 9.0+ | 本地编译器 |
| ARM GCC | 9.0+ | 交叉编译器 |
| Make | 4.0+ | 构建工具 |

#### 目标设备（ARM Linux）

| 软件 | 版本 | 用途 |
|------|------|------|
| Linux 内核 | 4.0+ | 操作系统 |
| glibc | 2.17+ | C 标准库 |
| mplayer | 1.0+ | 媒体播放 |
| SDL2 | 2.0+ | 图形渲染（可选） |

### 安装交叉编译工具链

#### Ubuntu/Debian

```bash
# 安装 ARM 交叉编译器
sudo apt update
sudo apt install gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf

# 验证安装
arm-linux-gnueabihf-gcc --version
```

#### 安装 SDL2 开发库（可选，用于 SDL2 模式）

```bash
# 安装 ARM 版 SDL2
sudo apt install libsdl2-dev:armhf libsdl2-image-dev:armhf

# 或者安装本地版（用于 x86 测试）
sudo apt install libsdl2-dev libsdl2-image-dev
```

### 安装 mplayer

```bash
# Ubuntu/Debian
sudo apt install mplayer

# 验证安装
mplayer --version
```

---

## 项目结构

```
smartBox/
├── include/              # 头文件目录
│   ├── common.h          # 公共定义
│   ├── framebuffer.h     # 帧缓冲区接口
│   ├── touch.h           # 触摸设备接口
│   ├── list.h            # 链表接口
│   ├── player.h          # 播放器接口
│   ├── album.h           # 相册接口
│   ├── gomoku.h          # 五子棋接口
│   ├── airplane.h        # 飞机大战接口
│   ├── ui.h              # UI 接口
│   └── app.h             # 应用接口
│
├── src/                  # 源文件目录
│   ├── lib/              # 核心库
│   │   ├── list.c        # 链表实现
│   │   ├── framebuffer.c # 帧缓冲区实现
│   │   └── touch.c       # 触摸设备实现
│   │
│   ├── player/           # 播放器模块
│   │   └── player.c
│   │
│   ├── album/            # 相册模块
│   │   └── album.c
│   │
│   ├── games/            # 游戏模块
│   │   ├── gomoku.c      # 五子棋
│   │   └── airplane.c    # 飞机大战
│   │
│   ├── ui/               # UI 模块
│   │   └── ui.c
│   │
│   └── main/             # 主程序
│       └── app.c
│
├── config/               # 配置文件目录
│   └── smartbox.conf     # 主配置文件
│
├── scripts/              # 脚本目录
│   ├── smartbox.sh       # 服务脚本
│   ├── start_vnc.sh      # VNC 启动脚本
│   └── deploy.sh         # 部署脚本
│
├── docs/                 # 文档目录
│   ├── ARCHITECTURE.md   # 架构文档
│   └── API.md            # API 文档
│
├── Makefile              # 构建文件
└── README.md             # 项目说明
```

---

## 编译和运行

### 编译选项

#### 使用 SDL2 模式编译

```bash
# 默认使用 SDL2
make

# 或者显式指定
make sdl
```

#### 使用帧缓冲区模式编译

```bash
make fb
```

#### 编译调试版本

```bash
make debug
```

#### 清理编译文件

```bash
make clean
```

### 交叉编译

```bash
# 指定交叉编译器
make CC=arm-linux-gnueabihf-gcc

# 或者设置环境变量
export CC=arm-linux-gnueabihf-gcc
make
```

### 运行程序

#### 本地运行（x86）

```bash
# SDL2 模式
./bin/smartbox

# 帧缓冲区模式（需要 root 权限）
sudo ./bin/smartbox
```

#### 在目标设备上运行

```bash
# 复制可执行文件到设备
scp bin/smartbox user@device:/home/user/

# 复制配置文件
scp -r config user@device:/etc/smartbox/

# SSH 登录设备并运行
ssh user@device
./smartbox
```

### 使用 VNC 远程显示

```bash
# 在目标设备上运行 VNC 启动脚本
./scripts/start_vnc.sh

# 然后使用 VNC 客户端连接
# 地址：<设备IP>:5900
```

---

## 调试技巧

### 使用 GDB 调试

#### 编译调试版本

```bash
make debug
```

#### 启动 GDB

```bash
# 本地调试
gdb ./bin/smartbox

# 交叉调试（需要 gdbserver）
# 在目标设备上
gdbserver :1234 ./smartbox

# 在开发主机上
arm-linux-gnueabihf-gdb ./bin/smartbox
(gdb) target remote <设备IP>:1234
```

#### 常用 GDB 命令

```gdb
# 设置断点
break main
break player_play

# 运行程序
run

# 单步执行
next        # 单步（不进入函数）
step        # 单步（进入函数）

# 继续执行
continue

# 查看变量
print variable_name
print *pointer

# 查看调用栈
backtrace

# 查看线程
info threads
thread 2    # 切换到线程 2
```

### 日志调试

#### 启用日志

在 `config/smartbox.conf` 中设置：

```ini
[Debug]
EnableLog = true
LogLevel = debug
LogPath = /var/log/smartbox.log
```

#### 查看日志

```bash
# 实时查看日志
tail -f /var/log/smartbox.log

# 查看最近 100 行
tail -n 100 /var/log/smartbox.log

# 搜索特定内容
grep "Error" /var/log/smartbox.log
```

### 内存调试

#### 使用 Valgrind 检测内存泄漏

```bash
# 安装 Valgrind
sudo apt install valgrind

# 运行检测
valgrind --leak-check=full ./bin/smartbox

# 输出到文件
valgrind --leak-check=full --log-file=valgrind.log ./bin/smartbox
```

### 常见问题排查

#### 1. 程序无法启动

```bash
# 检查依赖库
ldd ./bin/smartbox

# 检查文件权限
ls -l ./bin/smartbox

# 检查设备文件
ls -l /dev/fb0
ls -l /dev/input/event0
```

#### 2. 触摸无响应

```bash
# 检查触摸设备
cat /proc/bus/input/devices

# 测试触摸设备
evtest /dev/input/event0

# 检查权限
sudo chmod 666 /dev/input/event0
```

#### 3. 视频播放失败

```bash
# 检查 mplayer
which mplayer
mplayer --version

# 手动测试 mplayer
mplayer -vo fbdev /mnt/video/test.mp4

# 检查视频文件
file /mnt/video/test.mp4
```

---

## 代码规范

### 命名规范

#### 变量命名

```c
/* 小写字母，下划线分隔 */
int player_count;
char *file_path;

/* 结构体成员 */
typedef struct {
    int x_position;
    int y_position;
} Point;

/* 布尔变量以 is_/has_/can_ 开头 */
int is_running;
int has_error;
int can_play;
```

#### 函数命名

```c
/* 模块前缀 + 动词 + 名词 */
int player_init(Player *p);
void player_destroy(Player *p);
int player_play(Player *p);
int player_stop(Player *p);

/* 获取/设置函数 */
int player_get_volume(Player *p);
int player_set_volume(Player *p, int vol);

/* 布尔返回函数以 is_/has_/can_ 开头 */
int player_is_playing(Player *p);
int player_has_media(Player *p);
```

#### 宏命名

```c
/* 全大写，下划线分隔 */
#define MAX_PATH_LEN 256
#define SCREEN_WIDTH 800

/* 带参数的宏 */
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
```

#### 枚举命名

```c
/* 枚举类型：模块前缀 + 名词 */
typedef enum {
    PLAYER_STATE_IDLE,      /* 枚举值：模块前缀 + 名词 + 状态 */
    PLAYER_STATE_PLAYING,
    PLAYER_STATE_PAUSED,
    PLAYER_STATE_STOPPED
} PlayerState;
```

### 代码格式

#### 缩进

```c
/* 使用 4 个空格缩进，不使用 Tab */
int main(void)
{
    int i;
    for (i = 0; i < 10; i++) {
        printf("%d\n", i);
    }
    return 0;
}
```

#### 大括号

```c
/* K&R 风格：左大括号不换行 */
if (condition) {
    do_something();
} else {
    do_other();
}

/* 函数定义：左大括号换行 */
int function_name(int arg)
{
    return arg * 2;
}
```

#### 注释

```c
/**
 * @brief 函数简要说明
 * 
 * 详细说明...
 * 
 * @param arg1 参数1说明
 * @param arg2 参数2说明
 * @return 返回值说明
 */
int function_name(int arg1, int arg2)
{
    /* 单行注释 */
    int result = arg1 + arg2;
    
    /*
     * 多行注释
     * 第二行
     */
    return result;
}
```

### 错误处理

```c
/* 检查返回值 */
int ret = some_function();
if (ret != SUCCESS) {
    printf("Error: some_function failed\n");
    return FAILURE;
}

/* 检查指针 */
void *ptr = malloc(size);
if (ptr == NULL) {
    printf("Error: memory allocation failed\n");
    return FAILURE;
}

/* 使用 goto 进行错误清理 */
int function_with_cleanup(void)
{
    int ret = FAILURE;
    void *resource1 = NULL;
    void *resource2 = NULL;
    
    resource1 = malloc(100);
    if (resource1 == NULL) {
        goto cleanup;
    }
    
    resource2 = malloc(200);
    if (resource2 == NULL) {
        goto cleanup;
    }
    
    /* 成功 */
    ret = SUCCESS;
    
cleanup:
    if (resource1) free(resource1);
    if (resource2) free(resource2);
    return ret;
}
```

---

## 添加新功能

### 添加新的应用模块

#### 1. 创建头文件

在 `include/` 目录创建 `myapp.h`：

```c
#ifndef _MYAPP_H_
#define _MYAPP_H_

#include "common.h"
#include "framebuffer.h"

/* 数据结构 */
typedef struct {
    FrameBuffer *fb;
    int running;
    /* ... 其他成员 */
} MyApp;

/* 函数声明 */
int myapp_init(MyApp *app, FrameBuffer *fb);
void myapp_destroy(MyApp *app);
void myapp_run(MyApp *app);
int myapp_handle_touch(MyApp *app, int x, int y, int pressed, int released);

#endif
```

#### 2. 创建源文件

在 `src/myapp/` 目录创建 `myapp.c`：

```c
#include "myapp.h"

int myapp_init(MyApp *app, FrameBuffer *fb)
{
    memset(app, 0, sizeof(MyApp));
    app->fb = fb;
    app->running = TRUE;
    return SUCCESS;
}

void myapp_destroy(MyApp *app)
{
    app->running = FALSE;
}

void myapp_run(MyApp *app)
{
    while (app->running) {
        /* 主循环逻辑 */
        fb_clear(app->fb, 0xFF1A1A2E);
        /* ... 绘制界面 */
        fb_update(app->fb);
        usleep(20000);
    }
}

int myapp_handle_touch(MyApp *app, int x, int y, int pressed, int released)
{
    if (released) {
        /* 处理触摸事件 */
    }
    return 0;
}
```

#### 3. 更新 Makefile

```makefile
# 添加源文件
MYAPP_SRC = $(wildcard $(SRC_DIR)/myapp/*.c)
ALL_SRC = ... $(MYAPP_SRC)

# 添加目标文件目录
dirs:
    mkdir -p ... $(OBJ_DIR)/myapp ...
```

#### 4. 集成到主程序

在 `app.h` 中添加：

```c
#include "myapp.h"

typedef enum {
    /* ... 现有应用 */
    APP_MYAPP,      /* 新应用 */
} AppCurrent;

typedef struct {
    /* ... 现有成员 */
    MyApp myapp;    /* 新应用 */
} AppContext;
```

在 `app.c` 中添加：

```c
void app_run_myapp(AppContext *app)
{
    myapp_init(&app->myapp, &app->fb);
    myapp_run(&app->myapp);
    myapp_destroy(&app->myapp);
}

// 在 app_run() 中添加
case APP_MYAPP:
    app_run_myapp(app);
    break;
```

### 添加新的游戏

参考现有游戏模块：

1. **五子棋 (gomoku.c)**：回合制游戏，AI 对战
2. **飞机大战 (airplane.c)**：实时游戏，多线程

关键步骤：

1. 定义游戏状态枚举
2. 定义游戏数据结构
3. 实现初始化/销毁/重置函数
4. 实现游戏逻辑函数
5. 实现渲染函数
6. 实现触摸处理函数
7. 如需多线程，创建线程函数

---

## 常见问题

### Q1: 如何修改屏幕分辨率？

修改 `include/common.h`：

```c
#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 600
```

### Q2: 如何更改触摸设备路径？

修改 `include/touch.h`：

```c
#define TOUCH_DEVICE "/dev/input/event1"
```

### Q3: 如何添加新的媒体格式支持？

mplayer 支持大多数格式，无需修改代码。
如果需要过滤特定格式，修改 `player.c` 中的 `is_music_file()` 或 `is_video_file()` 函数。

### Q4: 如何禁用背景音乐？

在游戏初始化后设置：

```c
game->music_count = 0;  // 禁用音乐
```

### Q5: 如何调整游戏难度？

修改 `config/smartbox.conf`：

```ini
[Gomoku]
AILevel = hard

[Airplane]
MaxEnemies = 30
EnemySpeed = 5
```

### Q6: 如何在无触摸屏设备上测试？

使用 SDL2 模式，支持鼠标模拟触摸：

```bash
make sdl
./bin/smartbox
```

### Q7: 如何减小可执行文件大小？

1. 使用 `-Os` 优化大小：

```makefile
CFLAGS = -Wall -Os -I./include
```

2. 使用 `strip` 去除符号：

```bash
arm-linux-gnueabihf-strip bin/smartbox
```

3. 静态链接 SDL2（如果需要）：

```makefile
LDFLAGS = -lpthread -lm -lrt -static
```

---

## 性能优化建议

### 1. 减少绘制次数

```c
/* 只在需要时重绘 */
static int last_x = -1, last_y = -1;
if (x != last_x || y != last_y) {
    fb_clear(fb, bg_color);
    draw_content(fb);
    last_x = x;
    last_y = y;
}
```

### 2. 使用脏矩形

```c
/* 只更新变化区域 */
typedef struct {
    int x, y, w, h;
    int dirty;
} DirtyRect;

void update_dirty_region(FrameBuffer *fb, DirtyRect *rect)
{
    if (rect->dirty) {
        /* 只更新矩形区域 */
        for (int y = rect->y; y < rect->y + rect->h; y++) {
            for (int x = rect->x; x < rect->x + rect->w; x++) {
                /* 更新像素 */
            }
        }
        rect->dirty = 0;
    }
}
```

### 3. 预计算

```c
/* 预计算常用值 */
static int screen_center_x = SCREEN_WIDTH / 2;
static int screen_center_y = SCREEN_HEIGHT / 2;
```

### 4. 避免频繁内存分配

```c
/* 使用静态数组代替动态分配 */
static Bullet bullets[MAX_BULLETS];  // 而不是 malloc

/* 使用对象池 */
typedef struct {
    Object objects[MAX_OBJECTS];
    int free_list[MAX_OBJECTS];
    int free_count;
} ObjectPool;
```

---

## 联系方式

如有问题，请提交 Issue 或联系开发团队。
