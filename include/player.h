/**
 * @file player.h
 * @brief 媒体播放器模块头文件
 * 
 * 本文件定义了基于 mplayer 的媒体播放器数据结构和函数接口。
 * 
 * 功能特性：
 * - 支持音频和视频播放
 * - 通过管道与 mplayer 进程通信
 * - 支持播放列表管理
 * - 支持多种播放模式（顺序、循环、单曲、随机）
 * - 支持音量控制和进度跳转
 * - 多线程监控播放状态
 * 
 * 技术要点：
 * - 使用 fork() + execlp() 启动 mplayer
 * - 使用 pipe() 进行进程间通信
 * - 使用 pthread 进行状态监控
 */

#ifndef _PLAYER_H_
#define _PLAYER_H_

#include "common.h"
#include "list.h"
#include "framebuffer.h"

/* ==============================================================================
 * 宏定义
 * ============================================================================== */

/** @brief 命令字符串最大长度 */
#define PLAYER_CMD_LEN 256

/** @brief 最大音量值 */
#define PLAYER_MAX_VOL 100

/** @brief 最小音量值 */
#define PLAYER_MIN_VOL 0

/** @brief 标题最大长度 */
#define PLAYER_MAX_TITLE_LEN 64

/** @brief 播放列表最大显示数量 */
#define PLAYER_MAX_PLAYLIST_DISPLAY 10

/* ==============================================================================
 * 枚举类型定义
 * ============================================================================== */

/**
 * @brief 播放器状态枚举
 */
typedef enum {
    PLAYER_STATE_IDLE = 0,      /* 空闲状态：未加载媒体 */
    PLAYER_STATE_PLAYING,       /* 播放中：正在播放媒体 */
    PLAYER_STATE_PAUSED,        /* 已暂停：播放被暂停 */
    PLAYER_STATE_STOPPED        /* 已停止：播放已停止 */
} PlayerState;

/**
 * @brief 媒体类型枚举
 */
typedef enum {
    MEDIA_TYPE_MUSIC = 0,       /* 音乐类型：音频文件 */
    MEDIA_TYPE_VIDEO            /* 视频类型：视频文件 */
} MediaType;

/**
 * @brief 播放模式枚举
 */
typedef enum {
    PLAY_MODE_SEQUENCE = 0,     /* 顺序播放：按顺序播放，播完停止 */
    PLAY_MODE_LOOP,             /* 列表循环：播放完最后一首后回到第一首 */
    PLAY_MODE_SINGLE,           /* 单曲循环：重复播放当前歌曲 */
    PLAY_MODE_RANDOM            /* 随机播放：随机选择下一首 */
} PlayMode;

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 媒体信息结构体
 * 
 * 存储单个媒体文件的信息。
 */
typedef struct {
    char filepath[MAX_PATH_LEN];    /* 媒体文件完整路径 */
    char title[MAX_NAME_LEN];       /* 媒体标题（不含扩展名） */
    MediaType type;                 /* 媒体类型（音乐/视频） */
    int duration;                   /* 媒体时长（秒） */
    int loaded;                     /* 是否已加载详细信息 */
} MediaInfo;

/**
 * @brief 媒体播放器结构体
 * 
 * 封装播放器的所有状态和资源。
 */
typedef struct {
    DoubleList *playlist;           /* 播放列表链表 */
    ListNode *current;              /* 当前播放项节点 */
    PlayerState state;              /* 当前播放状态 */
    PlayMode mode;                  /* 播放模式 */
    int volume;                     /* 当前音量（0-100） */
    int mute;                       /* 是否静音 */
    int progress;                   /* 播放进度（0-100） */
    int current_time;               /* 当前播放时间（秒） */
    int total_time;                 /* 总时长（秒） */
    pid_t mplayer_pid;              /* mplayer 进程 ID */
    int pipe_stdin[2];              /* 标准输入管道：[0]读端, [1]写端 */
    int pipe_stdout[2];             /* 标准输出管道 */
    int pipe_ctrl[2];               /* 控制管道 */
    pthread_t monitor_thread;       /* 监控线程 */
    pthread_t progress_thread;      /* 进度更新线程 */
    int running;                    /* 运行标志 */
    FrameBuffer *fb;                /* 帧缓冲区指针 */
    char status_text[128];          /* 状态文本 */
} MediaPlayer;

/* ==============================================================================
 * 初始化和销毁函数
 * ============================================================================== */

/**
 * @brief 初始化媒体播放器
 */
int player_init(MediaPlayer *player);

/**
 * @brief 销毁媒体播放器
 */
void player_destroy(MediaPlayer *player);

/**
 * @brief 加载播放列表
 */
int player_load_playlist(MediaPlayer *player, const char *dir, MediaType type);

/* ==============================================================================
 * 播放控制函数
 * ============================================================================== */

/**
 * @brief 开始/恢复播放
 */
int player_play(MediaPlayer *player);

/**
 * @brief 暂停播放
 */
int player_pause(MediaPlayer *player);

/**
 * @brief 停止播放
 */
int player_stop(MediaPlayer *player);

/**
 * @brief 播放下一曲
 */
int player_next(MediaPlayer *player);

/**
 * @brief 播放上一曲
 */
int player_prev(MediaPlayer *player);

/* ==============================================================================
 * 音量和进度控制函数
 * ============================================================================== */

/**
 * @brief 设置音量
 */
int player_set_volume(MediaPlayer *player, int vol);

/**
 * @brief 增加音量
 */
int player_volume_up(MediaPlayer *player);

/**
 * @brief 降低音量
 */
int player_volume_down(MediaPlayer *player);

/**
 * @brief 跳转到指定时间
 */
int player_seek(MediaPlayer *player, int seconds);

/**
 * @brief 设置播放模式
 */
int player_set_mode(MediaPlayer *player, PlayMode mode);

/* ==============================================================================
 * 通信和监控函数
 * ============================================================================== */

/**
 * @brief 向 mplayer 发送命令
 */
int player_send_cmd(MediaPlayer *player, const char *cmd);

/**
 * @brief 获取当前播放项索引
 */
int player_get_current_index(MediaPlayer *player);

/**
 * @brief 跳转到指定索引
 */
int player_jump_to_index(MediaPlayer *player, int index);

/**
 * @brief 更新播放器显示
 */
void player_update_display(MediaPlayer *player);

/**
 * @brief 获取状态字符串
 */
const char* player_get_state_string(MediaPlayer *player);

/**
 * @brief 获取模式字符串
 */
const char* player_get_mode_string(MediaPlayer *player);

/**
 * @brief 播放器监控线程
 */
void* player_monitor_thread(void *arg);

#endif /* _PLAYER_H_ */
