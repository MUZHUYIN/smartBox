/**
 * @file album.h
 * @brief 电子相册模块头文件
 * 
 * 本文件定义了电子相册的数据结构和函数接口。
 * 
 * 功能特性：
 * - 递归扫描目录中的图片文件
 * - 缩略图网格显示
 * - 全屏图片浏览
 * - 图片删除功能
 * - 页面翻页功能
 * - 图片切换过渡动画
 * - 多线程异步加载缩略图
 */

#ifndef _ALBUM_H_
#define _ALBUM_H_

#include "common.h"
#include "list.h"
#include "framebuffer.h"

/* ==============================================================================
 * 宏定义
 * ============================================================================== */

/** @brief 缩略图宽度 */
#define ALBUM_THUMB_WIDTH 100

/** @brief 缩略图高度 */
#define ALBUM_THUMB_HEIGHT 75

/** @brief 每行缩略图数量 */
#define ALBUM_COLS 6

/** @brief 每列缩略图数量 */
#define ALBUM_ROWS 4

/** @brief 最大路径长度 */
#define ALBUM_MAX_PATH 256

/** @brief 缓存大小 */
#define ALBUM_CACHE_SIZE 24

/* ==============================================================================
 * 枚举类型定义
 * ============================================================================== */

/**
 * @brief 相册视图模式枚举
 */
typedef enum {
    ALBUM_VIEW_THUMBNAIL = 0,   /* 缩略图视图：显示图片网格 */
    ALBUM_VIEW_FULLSCREEN       /* 全屏视图：显示单张图片 */
} AlbumViewMode;

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 图片信息结构体
 */
typedef struct {
    char filepath[ALBUM_MAX_PATH];  /* 图片文件完整路径 */
    int width;                      /* 图片宽度 */
    int height;                     /* 图片高度 */
    int loaded;                     /* 是否已加载 */
    int selected;                   /* 是否被选中 */
} ImageInfo;

/**
 * @brief 缩略图信息结构体
 */
typedef struct {
    char thumbpath[ALBUM_MAX_PATH]; /* 缩略图缓存路径 */
    char source_path[ALBUM_MAX_PATH]; /* 源图片路径 */
    int width;                      /* 缩略图宽度 */
    int height;                     /* 缩略图高度 */
    int loaded;                     /* 是否已加载 */
} ThumbnailInfo;

/**
 * @brief 相册管理器结构体
 */
typedef struct {
    DoubleList *images;             /* 图片信息链表 */
    DoubleList *thumbnails;         /* 缩略图信息链表 */
    ListNode *current;              /* 当前图片节点 */
    ListNode *current_thumb;        /* 当前缩略图节点 */
    int page_index;                 /* 当前页索引 */
    int total_pages;                /* 总页数 */
    int images_per_page;            /* 每页图片数 */
    int total_images;               /* 图片总数 */
    FrameBuffer *fb;                /* 帧缓冲区指针 */
    pthread_t load_thread;          /* 加载线程 */
    int loading;                    /* 是否正在加载 */
    int running;                    /* 运行标志 */
    AlbumViewMode view_mode;        /* 当前视图模式 */
    int transition_frame;           /* 过渡动画帧数 */
    int transition_direction;       /* 过渡方向 */
    pthread_mutex_t cache_mutex;    /* 缓存互斥锁 */
    char cache_dir[ALBUM_MAX_PATH]; /* 缓存目录路径 */
} AlbumManager;

/* ==============================================================================
 * 初始化和销毁函数
 * ============================================================================== */

int album_init(AlbumManager *album, FrameBuffer *fb);
void album_destroy(AlbumManager *album);
int album_scan_directory(AlbumManager *album, const char *dir);

/* ==============================================================================
 * 显示函数
 * ============================================================================== */

int album_load_thumbnails(AlbumManager *album);
int album_show_page(AlbumManager *album, int page);
int album_show_image(AlbumManager *album, ListNode *node);
int album_show_image_fullscreen(AlbumManager *album, ListNode *node);
void album_draw_thumbnail_view(AlbumManager *album);
void album_draw_fullscreen_view(AlbumManager *album);

/* ==============================================================================
 * 导航函数
 * ============================================================================== */

int album_next_image(AlbumManager *album);
int album_prev_image(AlbumManager *album);
int album_page_next(AlbumManager *album);
int album_page_prev(AlbumManager *album);

/* ==============================================================================
 * 编辑函数
 * ============================================================================== */

int album_delete_image(AlbumManager *album, ListNode *node);
int album_create_thumbnail(const char *src, const char *dst, int w, int h);

/* ==============================================================================
 * 事件处理函数
 * ============================================================================== */

void* album_load_thread(void *arg);
int album_handle_touch(AlbumManager *album, int x, int y, int pressed, int released);
void album_start_transition(AlbumManager *album, int direction);
void album_update_transition(AlbumManager *album);
int album_get_selected_index(AlbumManager *album, int x, int y);
void album_toggle_view_mode(AlbumManager *album);

#endif /* _ALBUM_H_ */
