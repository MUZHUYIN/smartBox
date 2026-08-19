# SmartBox API 接口文档

## 目录

1. [核心库 API](#核心库-api)
   - [双向链表 (list.h)](#双向链表-listh)
   - [帧缓冲区 (framebuffer.h)](#帧缓冲区-framebufferh)
   - [触摸设备 (touch.h)](#触摸设备-touchh)
2. [功能模块 API](#功能模块-api)
   - [媒体播放器 (player.h)](#媒体播放器-playerh)
   - [电子相册 (album.h)](#电子相册-albumh)
   - [五子棋游戏 (gomoku.h)](#五子棋游戏-gomokuh)
   - [飞机大战游戏 (airplane.h)](#飞机大战游戏-airplaneh)
3. [用户界面 API](#用户界面-api)
   - [UI 管理器 (ui.h)](#ui-管理器-uih)
4. [应用程序 API](#应用程序-api)
   - [应用上下文 (app.h)](#应用上下文-apph)

---

## 核心库 API

### 双向链表 (list.h)

提供带头节点的双向循环链表实现。

#### 数据结构

```c
/**
 * @brief 链表节点结构体
 */
typedef struct ListNode {
    void *data;             /* 数据指针 */
    struct ListNode *prev;  /* 前驱节点指针 */
    struct ListNode *next;  /* 后继节点指针 */
} ListNode;

/**
 * @brief 双向循环链表结构体
 */
typedef struct {
    ListNode *head;  /* 头节点指针 */
    int count;       /* 节点计数 */
} DoubleList;
```

#### 函数接口

##### list_create

```c
DoubleList* list_create(void);
```

创建一个带头节点的空双向循环链表。

**参数**：无

**返回值**：
- 成功：链表指针
- 失败：`NULL`

**示例**：
```c
DoubleList *list = list_create();
if (list == NULL) {
    printf("Failed to create list\n");
    return -1;
}
```

---

##### list_destroy

```c
void list_destroy(DoubleList *list);
```

销毁链表，释放所有节点和链表结构体。

**参数**：
- `list`：链表指针

**返回值**：无

**注意**：不会释放节点中存储的数据指针。

---

##### list_clear

```c
void list_clear(DoubleList *list, void (*free_func)(void*));
```

清空链表所有数据节点。

**参数**：
- `list`：链表指针
- `free_func`：释放数据的函数指针，`NULL` 表示不释放

**返回值**：无

**示例**：
```c
// 使用 free 函数释放数据
list_clear(list, free);

// 不释放数据，仅移除节点
list_clear(list, NULL);
```

---

##### list_insert_head

```c
int list_insert_head(DoubleList *list, void *data);
```

在链表头部插入节点。

**参数**：
- `list`：链表指针
- `data`：数据指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### list_insert_tail

```c
int list_insert_tail(DoubleList *list, void *data);
```

在链表尾部插入节点。

**参数**：
- `list`：链表指针
- `data`：数据指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### list_remove

```c
int list_remove(DoubleList *list, ListNode *node);
```

删除指定节点。

**参数**：
- `list`：链表指针
- `node`：要删除的节点指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### list_get_first

```c
ListNode* list_get_first(DoubleList *list);
```

获取第一个数据节点。

**参数**：
- `list`：链表指针

**返回值**：
- 第一个数据节点指针
- 空链表返回 `NULL`

---

##### list_get_last

```c
ListNode* list_get_last(DoubleList *list);
```

获取最后一个数据节点。

**参数**：
- `list`：链表指针

**返回值**：
- 最后一个数据节点指针
- 空链表返回 `NULL`

---

##### list_get_next

```c
ListNode* list_get_next(DoubleList *list, ListNode *node);
```

获取下一个节点。

**参数**：
- `list`：链表指针
- `node`：当前节点

**返回值**：
- 下一个数据节点指针
- 无下一个返回 `NULL`

---

##### list_get_prev

```c
ListNode* list_get_prev(DoubleList *list, ListNode *node);
```

获取上一个节点。

**参数**：
- `list`：链表指针
- `node`：当前节点

**返回值**：
- 上一个数据节点指针
- 无上一个返回 `NULL`

---

##### list_get_count

```c
int list_get_count(DoubleList *list);
```

获取节点数量。

**参数**：
- `list`：链表指针

**返回值**：节点数量

---

##### list_is_empty

```c
int list_is_empty(DoubleList *list);
```

检查链表是否为空。

**参数**：
- `list`：链表指针

**返回值**：
- 空链表：`TRUE` (1)
- 非空：`FALSE` (0)

---

##### list_find

```c
ListNode* list_find(DoubleList *list, void *data, int (*compare)(void*, void*));
```

查找节点。

**参数**：
- `list`：链表指针
- `data`：要查找的数据
- `compare`：比较函数，返回 0 表示匹配

**返回值**：
- 匹配的节点指针
- 未找到返回 `NULL`

---

### 帧缓冲区 (framebuffer.h)

提供跨平台的图形绘制功能。

#### 数据结构

```c
/**
 * @brief 帧缓冲区结构体
 */
typedef struct {
    int fd;                 /* 设备文件描述符 */
    unsigned int *fb_mem;   /* 内存映射地址 */
    unsigned int width;     /* 屏幕宽度 */
    unsigned int height;    /* 屏幕高度 */
    unsigned int bpp;       /* 每像素位数 */
    unsigned int screensize;/* 屏幕大小 */
} FrameBuffer;
```

#### 函数接口

##### fb_init

```c
int fb_init(FrameBuffer *fb);
```

初始化帧缓冲区。

**参数**：
- `fb`：帧缓冲区指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### fb_destroy

```c
void fb_destroy(FrameBuffer *fb);
```

销毁帧缓冲区。

**参数**：
- `fb`：帧缓冲区指针

**返回值**：无

---

##### fb_draw_point

```c
void fb_draw_point(FrameBuffer *fb, int x, int y, unsigned int color);
```

绘制像素点。

**参数**：
- `fb`：帧缓冲区指针
- `x`：X 坐标 (0 ~ width-1)
- `y`：Y 坐标 (0 ~ height-1)
- `color`：颜色值 (ARGB8888)

**返回值**：无

---

##### fb_draw_line

```c
void fb_draw_line(FrameBuffer *fb, int x1, int y1, int x2, int y2, unsigned int color);
```

绘制直线（Bresenham 算法）。

**参数**：
- `fb`：帧缓冲区指针
- `x1, y1`：起点坐标
- `x2, y2`：终点坐标
- `color`：颜色值

**返回值**：无

---

##### fb_draw_rect

```c
void fb_draw_rect(FrameBuffer *fb, int x, int y, int w, int h, unsigned int color);
```

绘制矩形边框。

**参数**：
- `fb`：帧缓冲区指针
- `x, y`：左上角坐标
- `w, h`：宽度和高度
- `color`：边框颜色

**返回值**：无

---

##### fb_draw_rect_fill

```c
void fb_draw_rect_fill(FrameBuffer *fb, int x, int y, int w, int h, unsigned int color);
```

绘制填充矩形。

**参数**：
- `fb`：帧缓冲区指针
- `x, y`：左上角坐标
- `w, h`：宽度和高度
- `color`：填充颜色

**返回值**：无

---

##### fb_draw_circle

```c
void fb_draw_circle(FrameBuffer *fb, int cx, int cy, int r, unsigned int color);
```

绘制空心圆（中点圆算法）。

**参数**：
- `fb`：帧缓冲区指针
- `cx, cy`：圆心坐标
- `r`：半径
- `color`：边框颜色

**返回值**：无

---

##### fb_draw_circle_fill

```c
void fb_draw_circle_fill(FrameBuffer *fb, int cx, int cy, int r, unsigned int color);
```

绘制填充圆。

**参数**：
- `fb`：帧缓冲区指针
- `cx, cy`：圆心坐标
- `r`：半径
- `color`：填充颜色

**返回值**：无

---

##### fb_clear

```c
void fb_clear(FrameBuffer *fb, unsigned int color);
```

清屏。

**参数**：
- `fb`：帧缓冲区指针
- `color`：填充颜色

**返回值**：无

---

##### fb_draw_string

```c
void fb_draw_string(FrameBuffer *fb, int x, int y, const char *str, unsigned int color);
```

绘制字符串（8x16 点阵字体）。

**参数**：
- `fb`：帧缓冲区指针
- `x, y`：左上角坐标
- `str`：字符串
- `color`：文字颜色

**返回值**：无

---

##### fb_draw_string_centered

```c
void fb_draw_string_centered(FrameBuffer *fb, int y, const char *str, unsigned int color);
```

居中绘制字符串。

**参数**：
- `fb`：帧缓冲区指针
- `y`：Y 坐标
- `str`：字符串
- `color`：文字颜色

**返回值**：无

---

##### fb_draw_button

```c
void fb_draw_button(FrameBuffer *fb, int x, int y, int w, int h, 
                    const char *text, unsigned int bg_color, unsigned int border_color);
```

绘制按钮。

**参数**：
- `fb`：帧缓冲区指针
- `x, y`：左上角坐标
- `w, h`：宽度和高度
- `text`：按钮文字
- `bg_color`：背景颜色
- `border_color`：边框颜色

**返回值**：无

---

##### fb_draw_progress_bar

```c
void fb_draw_progress_bar(FrameBuffer *fb, int x, int y, int w, int h, 
                          int progress, unsigned int bg_color, unsigned int fg_color);
```

绘制进度条。

**参数**：
- `fb`：帧缓冲区指针
- `x, y`：左上角坐标
- `w, h`：宽度和高度
- `progress`：进度 (0-100)
- `bg_color`：背景颜色
- `fg_color`：前景颜色

**返回值**：无

---

##### fb_draw_bmp

```c
void fb_draw_bmp(FrameBuffer *fb, const char *bmp_path, int x, int y);
```

显示 BMP 图片。

**参数**：
- `fb`：帧缓冲区指针
- `bmp_path`：图片路径
- `x, y`：左上角坐标

**返回值**：无

---

##### fb_draw_bmp_region

```c
void fb_draw_bmp_region(FrameBuffer *fb, const char *bmp_path, int x, int y, int max_w, int max_h);
```

显示图片到指定区域（自动缩放）。

**参数**：
- `fb`：帧缓冲区指针
- `bmp_path`：图片路径
- `x, y`：左上角坐标
- `max_w, max_h`：最大宽高

**返回值**：无

---

### 触摸设备 (touch.h)

提供触摸输入处理功能。

#### 数据结构

```c
/**
 * @brief 触摸事件结构体
 */
typedef struct {
    int x;          /* X 坐标 */
    int y;          /* Y 坐标 */
    int pressed;    /* 按下状态 */
} TouchEvent;

/**
 * @brief 触摸设备结构体
 */
typedef struct {
    int fd;         /* 设备文件描述符 */
    int x;          /* 当前 X 坐标 */
    int y;          /* 当前 Y 坐标 */
    int pressed;    /* 当前按下状态 */
    TouchEvent event;
} TouchDevice;
```

#### 函数接口

##### touch_init

```c
int touch_init(TouchDevice *touch);
```

初始化触摸设备。

**参数**：
- `touch`：触摸设备指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### touch_destroy

```c
void touch_destroy(TouchDevice *touch);
```

销毁触摸设备。

**参数**：
- `touch`：触摸设备指针

**返回值**：无

---

##### touch_read

```c
int touch_read(TouchDevice *touch, TouchEvent *event);
```

读取触摸事件。

**参数**：
- `touch`：触摸设备指针
- `event`：输出事件结构体

**返回值**：
- 成功：`SUCCESS` (0)
- 无事件：`FAILURE` (-1)

---

## 功能模块 API

### 媒体播放器 (player.h)

提供基于 mplayer 的媒体播放功能。

#### 数据结构

```c
/**
 * @brief 播放器状态枚举
 */
typedef enum {
    PLAYER_STATE_IDLE = 0,  /* 空闲 */
    PLAYER_STATE_PLAYING,   /* 播放中 */
    PLAYER_STATE_PAUSED,    /* 已暂停 */
    PLAYER_STATE_STOPPED    /* 已停止 */
} PlayerState;

/**
 * @brief 播放模式枚举
 */
typedef enum {
    PLAY_MODE_SEQUENCE = 0, /* 顺序播放 */
    PLAY_MODE_LOOP,         /* 列表循环 */
    PLAY_MODE_SINGLE,       /* 单曲循环 */
    PLAY_MODE_RANDOM        /* 随机播放 */
} PlayMode;

/**
 * @brief 媒体信息结构体
 */
typedef struct {
    char filepath[MAX_PATH_LEN];  /* 文件路径 */
    char title[MAX_NAME_LEN];     /* 标题 */
    MediaType type;               /* 类型 */
    int duration;                 /* 时长 */
} MediaInfo;

/**
 * @brief 媒体播放器结构体
 */
typedef struct {
    DoubleList *playlist;     /* 播放列表 */
    ListNode *current;        /* 当前播放项 */
    PlayerState state;        /* 播放状态 */
    PlayMode mode;            /* 播放模式 */
    int volume;               /* 音量 */
    int progress;             /* 进度 */
    int current_time;         /* 当前时间 */
    int total_time;           /* 总时长 */
    pid_t mplayer_pid;        /* mplayer 进程 ID */
    int pipe_stdin[2];        /* 输入管道 */
    int pipe_stdout[2];       /* 输出管道 */
    pthread_t monitor_thread; /* 监控线程 */
    int running;              /* 运行标志 */
    FrameBuffer *fb;          /* 帧缓冲区 */
} MediaPlayer;
```

#### 函数接口

##### player_init

```c
int player_init(MediaPlayer *player);
```

初始化播放器。

**参数**：
- `player`：播放器指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### player_destroy

```c
void player_destroy(MediaPlayer *player);
```

销毁播放器。

**参数**：
- `player`：播放器指针

**返回值**：无

---

##### player_load_playlist

```c
int player_load_playlist(MediaPlayer *player, const char *dir, MediaType type);
```

加载播放列表。

**参数**：
- `player`：播放器指针
- `dir`：目录路径
- `type`：媒体类型

**返回值**：加载的文件数量

---

##### player_play

```c
int player_play(MediaPlayer *player);
```

开始/恢复播放。

**参数**：
- `player`：播放器指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### player_pause

```c
int player_pause(MediaPlayer *player);
```

暂停播放。

**参数**：
- `player`：播放器指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### player_stop

```c
int player_stop(MediaPlayer *player);
```

停止播放。

**参数**：
- `player`：播放器指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### player_next

```c
int player_next(MediaPlayer *player);
```

播放下一曲。

**参数**：
- `player`：播放器指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### player_prev

```c
int player_prev(MediaPlayer *player);
```

播放上一曲。

**参数**：
- `player`：播放器指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### player_set_volume

```c
int player_set_volume(MediaPlayer *player, int vol);
```

设置音量。

**参数**：
- `player`：播放器指针
- `vol`：音量值 (0-100)

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### player_seek

```c
int player_seek(MediaPlayer *player, int seconds);
```

跳转到指定时间。

**参数**：
- `player`：播放器指针
- `seconds`：跳转秒数

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### player_set_mode

```c
int player_set_mode(MediaPlayer *player, PlayMode mode);
```

设置播放模式。

**参数**：
- `player`：播放器指针
- `mode`：播放模式

**返回值**：
- 成功：`SUCCESS` (0)

---

##### player_send_cmd

```c
int player_send_cmd(MediaPlayer *player, const char *cmd);
```

向 mplayer 发送命令。

**参数**：
- `player`：播放器指针
- `cmd`：命令字符串

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

### 电子相册 (album.h)

提供图片浏览和管理功能。

#### 数据结构

```c
/**
 * @brief 相册视图模式枚举
 */
typedef enum {
    ALBUM_VIEW_THUMBNAIL = 0, /* 缩略图视图 */
    ALBUM_VIEW_FULLSCREEN     /* 全屏视图 */
} AlbumViewMode;

/**
 * @brief 图片信息结构体
 */
typedef struct {
    char filepath[ALBUM_MAX_PATH];  /* 文件路径 */
    int width;                      /* 宽度 */
    int height;                     /* 高度 */
    int loaded;                     /* 是否加载 */
} ImageInfo;

/**
 * @brief 相册管理器结构体
 */
typedef struct {
    DoubleList *images;         /* 图片链表 */
    DoubleList *thumbnails;     /* 缩略图链表 */
    ListNode *current;          /* 当前图片 */
    int page_index;             /* 当前页 */
    int total_pages;            /* 总页数 */
    int images_per_page;        /* 每页图片数 */
    FrameBuffer *fb;            /* 帧缓冲区 */
    pthread_t load_thread;      /* 加载线程 */
    int loading;                /* 加载状态 */
    int running;                /* 运行标志 */
    AlbumViewMode view_mode;    /* 视图模式 */
    pthread_mutex_t cache_mutex;/* 互斥锁 */
} AlbumManager;
```

#### 函数接口

##### album_init

```c
int album_init(AlbumManager *album, FrameBuffer *fb);
```

初始化相册。

**参数**：
- `album`：相册指针
- `fb`：帧缓冲区指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### album_destroy

```c
void album_destroy(AlbumManager *album);
```

销毁相册。

**参数**：
- `album`：相册指针

**返回值**：无

---

##### album_scan_directory

```c
int album_scan_directory(AlbumManager *album, const char *dir);
```

扫描目录。

**参数**：
- `album`：相册指针
- `dir`：目录路径

**返回值**：找到的图片数量

---

##### album_show_page

```c
int album_show_page(AlbumManager *album, int page);
```

显示指定页。

**参数**：
- `album`：相册指针
- `page`：页码 (0 开始)

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### album_show_image

```c
int album_show_image(AlbumManager *album, ListNode *node);
```

显示指定图片。

**参数**：
- `album`：相册指针
- `node`：图片节点

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### album_next_image

```c
int album_next_image(AlbumManager *album);
```

显示下一张图片。

**参数**：
- `album`：相册指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### album_prev_image

```c
int album_prev_image(AlbumManager *album);
```

显示上一张图片。

**参数**：
- `album`：相册指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### album_delete_image

```c
int album_delete_image(AlbumManager *album, ListNode *node);
```

删除图片。

**参数**：
- `album`：相册指针
- `node`：图片节点

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### album_handle_touch

```c
int album_handle_touch(AlbumManager *album, int x, int y, int pressed, int released);
```

处理触摸事件。

**参数**：
- `album`：相册指针
- `x, y`：触摸坐标
- `pressed`：是否按下
- `released`：是否释放

**返回值**：
- 1：已处理
- -1：返回主菜单
- 0：未处理

---

### 五子棋游戏 (gomoku.h)

提供五子棋游戏功能。

#### 数据结构

```c
/**
 * @brief 游戏状态枚举
 */
typedef enum {
    GOMOKU_GAME_IDLE = 0,   /* 空闲 */
    GOMOKU_GAME_PLAYING,    /* 进行中 */
    GOMOKU_GAME_OVER,       /* 已结束 */
    GOMOKU_GAME_PAUSED      /* 已暂停 */
} GomokuGameState;

/**
 * @brief 棋子类型枚举
 */
typedef enum {
    GOMOKU_EMPTY = 0,   /* 空 */
    GOMOKU_BLACK,       /* 黑棋 */
    GOMOKU_WHITE        /* 白棋 */
} GomokuPiece;

/**
 * @brief 游戏模式枚举
 */
typedef enum {
    GOMOKU_MODE_PVP = 0,    /* 玩家对战 */
    GOMOKU_MODE_PVE         /* 人机对战 */
} GomokuMode;

/**
 * @brief AI 难度枚举
 */
typedef enum {
    GOMOKU_AI_EASY = 0,     /* 简单 */
    GOMOKU_AI_MEDIUM,       /* 中等 */
    GOMOKU_AI_HARD          /* 困难 */
} GomokuAILevel;

/**
 * @brief 五子棋游戏结构体
 */
typedef struct {
    GomokuPiece board[15][15];  /* 棋盘 */
    GomokuPiece current_player; /* 当前玩家 */
    GomokuGameState state;      /* 游戏状态 */
    GomokuPiece winner;         /* 获胜者 */
    GomokuMode mode;            /* 游戏模式 */
    GomokuAILevel ai_level;     /* AI 难度 */
    GomokuMove history[225];    /* 落子历史 */
    int history_count;          /* 历史数量 */
    int last_move_row;          /* 最后落子行 */
    int last_move_col;          /* 最后落子列 */
    FrameBuffer *fb;            /* 帧缓冲区 */
    pthread_t render_thread;    /* 渲染线程 */
    pthread_t music_thread;     /* 音乐线程 */
    pthread_mutex_t mutex;      /* 互斥锁 */
    int running;                /* 运行标志 */
} GomokuGame;
```

#### 函数接口

##### gomoku_init

```c
int gomoku_init(GomokuGame *game, FrameBuffer *fb);
```

初始化游戏。

**参数**：
- `game`：游戏指针
- `fb`：帧缓冲区指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### gomoku_destroy

```c
void gomoku_destroy(GomokuGame *game);
```

销毁游戏。

**参数**：
- `game`：游戏指针

**返回值**：无

---

##### gomoku_reset

```c
void gomoku_reset(GomokuGame *game);
```

重置游戏。

**参数**：
- `game`：游戏指针

**返回值**：无

---

##### gomoku_place_piece

```c
int gomoku_place_piece(GomokuGame *game, int row, int col);
```

落子。

**参数**：
- `game`：游戏指针
- `row`：行坐标 (0-14)
- `col`：列坐标 (0-14)

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### gomoku_check_win

```c
int gomoku_check_win(GomokuGame *game, int row, int col);
```

检查是否获胜。

**参数**：
- `game`：游戏指针
- `row, col`：坐标

**返回值**：
- 获胜：1
- 未获胜：0

---

##### gomoku_undo

```c
int gomoku_undo(GomokuGame *game);
```

悔棋。

**参数**：
- `game`：游戏指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### gomoku_ai_move

```c
int gomoku_ai_move(GomokuGame *game, int *row, int *col);
```

AI 计算落子位置。

**参数**：
- `game`：游戏指针
- `row`：输出行坐标
- `col`：输出列坐标

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### gomoku_start_threads

```c
int gomoku_start_threads(GomokuGame *game);
```

启动游戏线程。

**参数**：
- `game`：游戏指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### gomoku_stop_threads

```c
void gomoku_stop_threads(GomokuGame *game);
```

停止游戏线程。

**参数**：
- `game`：游戏指针

**返回值**：无

---

##### gomoku_handle_touch

```c
int gomoku_handle_touch(GomokuGame *game, int x, int y, int pressed, int released);
```

处理触摸事件。

**参数**：
- `game`：游戏指针
- `x, y`：触摸坐标
- `pressed`：是否按下
- `released`：是否释放

**返回值**：
- 1：已处理
- -1：返回主菜单
- 0：未处理

---

### 飞机大战游戏 (airplane.h)

提供飞机大战游戏功能。

#### 数据结构

```c
/**
 * @brief 游戏状态枚举
 */
typedef enum {
    AIRPLANE_STATE_IDLE = 0,    /* 空闲 */
    AIRPLANE_STATE_PLAYING,     /* 进行中 */
    AIRPLANE_STATE_PAUSED,      /* 已暂停 */
    AIRPLANE_STATE_OVER,        /* 已结束 */
    AIRPLANE_STATE_LEVELUP      /* 关卡升级 */
} AirplaneGameState;

/**
 * @brief 敌机类型枚举
 */
typedef enum {
    ENEMY_TYPE_NORMAL = 0,  /* 普通 */
    ENEMY_TYPE_FAST,        /* 快速 */
    ENEMY_TYPE_TANK,        /* 坦克 */
    ENEMY_TYPE_BOSS         /* Boss */
} EnemyType;

/**
 * @brief 道具类型枚举
 */
typedef enum {
    POWERUP_TYPE_LIFE = 0,  /* 生命 */
    POWERUP_TYPE_WEAPON,    /* 武器 */
    POWERUP_TYPE_SHIELD,    /* 护盾 */
    POWERUP_TYPE_BOMB       /* 炸弹 */
} PowerUpType;

/**
 * @brief 玩家飞机结构体
 */
typedef struct {
    int x, y;           /* 坐标 */
    int width, height;  /* 尺寸 */
    int speed;          /* 速度 */
    int hp, max_hp;     /* 生命值 */
    int active;         /* 是否激活 */
    int weapon_level;   /* 武器等级 */
    int shield;         /* 护盾数 */
    int bomb_count;     /* 炸弹数 */
} Player;

/**
 * @brief 飞机大战游戏结构体
 */
typedef struct {
    Player player;                          /* 玩家 */
    Enemy enemies[30];                      /* 敌机数组 */
    Bullet bullets[100];                    /* 子弹数组 */
    Explosion explosions[20];               /* 爆炸数组 */
    PowerUp powerups[10];                   /* 道具数组 */
    AirplaneGameState state;                /* 游戏状态 */
    int score;                              /* 得分 */
    int high_score;                         /* 最高分 */
    int level;                              /* 关卡 */
    int lives;                              /* 生命数 */
    FrameBuffer *fb;                        /* 帧缓冲区 */
    pthread_t render_thread;                /* 渲染线程 */
    pthread_t logic_thread;                 /* 逻辑线程 */
    pthread_t music_thread;                 /* 音乐线程 */
    pthread_mutex_t mutex;                  /* 互斥锁 */
    int running;                            /* 运行标志 */
    int boss_active;                        /* Boss 是否激活 */
} AirplaneGame;
```

#### 函数接口

##### airplane_init

```c
int airplane_init(AirplaneGame *game, FrameBuffer *fb);
```

初始化游戏。

**参数**：
- `game`：游戏指针
- `fb`：帧缓冲区指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### airplane_destroy

```c
void airplane_destroy(AirplaneGame *game);
```

销毁游戏。

**参数**：
- `game`：游戏指针

**返回值**：无

---

##### airplane_reset

```c
void airplane_reset(AirplaneGame *game);
```

重置游戏。

**参数**：
- `game`：游戏指针

**返回值**：无

---

##### airplane_player_move

```c
void airplane_player_move(AirplaneGame *game, int dx, int dy);
```

移动玩家飞机。

**参数**：
- `game`：游戏指针
- `dx`：X 方向位移
- `dy`：Y 方向位移

**返回值**：无

---

##### airplane_player_shoot

```c
void airplane_player_shoot(AirplaneGame *game);
```

玩家射击。

**参数**：
- `game`：游戏指针

**返回值**：无

---

##### airplane_use_bomb

```c
void airplane_use_bomb(AirplaneGame *game);
```

使用炸弹。

**参数**：
- `game`：游戏指针

**返回值**：无

---

##### airplane_start_threads

```c
int airplane_start_threads(AirplaneGame *game);
```

启动游戏线程。

**参数**：
- `game`：游戏指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### airplane_stop_threads

```c
void airplane_stop_threads(AirplaneGame *game);
```

停止游戏线程。

**参数**：
- `game`：游戏指针

**返回值**：无

---

##### airplane_handle_touch

```c
int airplane_handle_touch(AirplaneGame *game, int x, int y, int pressed, int released);
```

处理触摸事件。

**参数**：
- `game`：游戏指针
- `x, y`：触摸坐标
- `pressed`：是否按下
- `released`：是否释放

**返回值**：
- 1：已处理
- -1：返回主菜单
- 0：未处理

---

## 用户界面 API

### UI 管理器 (ui.h)

提供用户界面管理功能。

#### 数据结构

```c
/**
 * @brief 主菜单按钮索引枚举
 */
typedef enum {
    UI_BTN_MUSIC = 0,   /* 音乐播放器 */
    UI_BTN_VIDEO,       /* 视频播放器 */
    UI_BTN_ALBUM,       /* 电子相册 */
    UI_BTN_GOMOKU,      /* 五子棋 */
    UI_BTN_AIRPLANE,    /* 飞机大战 */
    UI_BTN_EXIT,        /* 退出 */
    UI_BTN_COUNT        /* 按钮总数 */
} UIMainButtonIndex;

/**
 * @brief 按钮结构体
 */
typedef struct {
    char text[32];          /* 按钮文字 */
    int x, y;               /* 坐标 */
    int width, height;      /* 尺寸 */
    unsigned int bg_color;      /* 背景颜色 */
    unsigned int border_color;  /* 边框颜色 */
    unsigned int hover_color;   /* 悬停颜色 */
    int is_hover;           /* 是否悬停 */
    int is_pressed;         /* 是否按下 */
} UIButton;

/**
 * @brief UI 管理器结构体
 */
typedef struct {
    FrameBuffer *fb;                    /* 帧缓冲区 */
    UIButton main_buttons[UI_BTN_COUNT];/* 主菜单按钮 */
    UIButton ctrl_buttons[6];           /* 控制按钮 */
    int touch_fd;                       /* 触摸设备 */
    int running;                        /* 运行标志 */
} UIManager;
```

#### 函数接口

##### ui_init

```c
int ui_init(UIManager *ui, FrameBuffer *fb);
```

初始化 UI 管理器。

**参数**：
- `ui`：UI 管理器指针
- `fb`：帧缓冲区指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### ui_destroy

```c
void ui_destroy(UIManager *ui);
```

销毁 UI 管理器。

**参数**：
- `ui`：UI 管理器指针

**返回值**：无

---

##### ui_draw_main_menu

```c
void ui_draw_main_menu(UIManager *ui);
```

绘制主菜单。

**参数**：
- `ui`：UI 管理器指针

**返回值**：无

---

##### ui_check_button_click

```c
int ui_check_button_click(UIManager *ui, int x, int y);
```

检查按钮点击。

**参数**：
- `ui`：UI 管理器指针
- `x, y`：触摸坐标

**返回值**：
- 按钮索引 (≥0)
- 无效点击：-1

---

## 应用程序 API

### 应用上下文 (app.h)

提供应用程序管理功能。

#### 数据结构

```c
/**
 * @brief 当前应用枚举
 */
typedef enum {
    APP_MAIN_MENU = 0,  /* 主菜单 */
    APP_MUSIC_PLAYER,   /* 音乐播放器 */
    APP_VIDEO_PLAYER,   /* 视频播放器 */
    APP_ALBUM,          /* 电子相册 */
    APP_GOMOKU,         /* 五子棋 */
    APP_AIRPLANE        /* 飞机大战 */
} AppCurrent;

/**
 * @brief 应用上下文结构体
 */
typedef struct {
    FrameBuffer fb;         /* 帧缓冲区 */
    TouchDevice touch;      /* 触摸设备 */
    UIManager ui;           /* UI 管理器 */
    MediaPlayer player;     /* 媒体播放器 */
    AlbumManager album;     /* 电子相册 */
    GomokuGame gomoku;      /* 五子棋 */
    AirplaneGame airplane;  /* 飞机大战 */
    AppCurrent current_app; /* 当前应用 */
    int running;            /* 运行标志 */
} AppContext;
```

#### 函数接口

##### app_init

```c
int app_init(AppContext *app);
```

初始化应用程序。

**参数**：
- `app`：应用上下文指针

**返回值**：
- 成功：`SUCCESS` (0)
- 失败：`FAILURE` (-1)

---

##### app_destroy

```c
void app_destroy(AppContext *app);
```

销毁应用程序。

**参数**：
- `app`：应用上下文指针

**返回值**：无

---

##### app_run

```c
void app_run(AppContext *app);
```

运行应用程序主循环。

**参数**：
- `app`：应用上下文指针

**返回值**：无

---

## 错误码定义

| 错误码 | 值 | 说明 |
|--------|-----|------|
| `SUCCESS` | 0 | 操作成功 |
| `FAILURE` | -1 | 操作失败 |

---

## 常量定义

### 屏幕尺寸

```c
#define SCREEN_WIDTH 800    /* 屏幕宽度 */
#define SCREEN_HEIGHT 480   /* 屏幕高度 */
```

### 布尔值

```c
#define TRUE 1
#define FALSE 0
```

### 路径长度

```c
#define MAX_PATH_LEN 256    /* 最大路径长度 */
#define MAX_NAME_LEN 128    /* 最大名称长度 */
```

---

## 版本信息

- **API 版本**：1.0.0
- **更新日期**：2024-01
- **兼容性**：向后兼容
