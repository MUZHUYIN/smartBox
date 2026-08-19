/**
 * @file airplane.h
 * @brief 飞机大战游戏模块头文件
 * 
 * 本文件定义了飞机大战游戏的数据结构和函数接口。
 * 
 * 功能特性：
 * - 玩家飞机控制和射击
 * - 多种敌机类型（普通、快速、坦克、Boss）
 * - 道具系统（生命、武器升级、护盾、炸弹）
 * - 关卡系统
 * - 爆炸特效
 * - 多线程并发（渲染、逻辑、音乐）
 */

#ifndef _AIRPLANE_H_
#define _AIRPLANE_H_

#include "common.h"
#include "framebuffer.h"

/* ==============================================================================
 * 宏定义
 * ============================================================================== */

/** @brief 最大敌机数量 */
#define AIRPLANE_MAX_ENEMIES 30

/** @brief 最大子弹数量 */
#define AIRPLANE_MAX_BULLETS 100

/** @brief 最大爆炸效果数量 */
#define AIRPLANE_MAX_EXPLOSIONS 20

/** @brief 最大道具数量 */
#define AIRPLANE_MAX_POWERUPS 10

/** @brief 玩家移动速度 */
#define AIRPLANE_PLAYER_SPEED 8

/** @brief 敌机基础速度 */
#define AIRPLANE_ENEMY_SPEED 2

/** @brief 子弹速度 */
#define AIRPLANE_BULLET_SPEED 12

/** @brief Boss 出现间隔（击杀敌机数） */
#define AIRPLANE_BOSS_INTERVAL 15

/** @brief 最大关卡数 */
#define AIRPLANE_MAX_LEVEL 10

/* ==============================================================================
 * 枚举类型定义
 * ============================================================================== */

/**
 * @brief 游戏状态枚举
 */
typedef enum {
    AIRPLANE_STATE_IDLE = 0,        /* 空闲状态 */
    AIRPLANE_STATE_PLAYING,         /* 游戏进行中 */
    AIRPLANE_STATE_PAUSED,          /* 游戏暂停 */
    AIRPLANE_STATE_OVER,            /* 游戏结束 */
    AIRPLANE_STATE_LEVELUP          /* 关卡升级 */
} AirplaneGameState;

/**
 * @brief 敌机类型枚举
 */
typedef enum {
    ENEMY_TYPE_NORMAL = 0,          /* 普通敌机 */
    ENEMY_TYPE_FAST,                /* 快速敌机 */
    ENEMY_TYPE_TANK,                /* 坦克敌机 */
    ENEMY_TYPE_BOSS                 /* Boss 敌机 */
} EnemyType;

/**
 * @brief 道具类型枚举
 */
typedef enum {
    POWERUP_TYPE_LIFE = 0,          /* 生命道具 */
    POWERUP_TYPE_WEAPON,            /* 武器升级道具 */
    POWERUP_TYPE_SHIELD,            /* 护盾道具 */
    POWERUP_TYPE_BOMB               /* 炸弹道具 */
} PowerUpType;

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 玩家飞机结构体
 */
typedef struct {
    int x;              /* X 坐标 */
    int y;              /* Y 坐标 */
    int width;          /* 宽度 */
    int height;         /* 高度 */
    int speed;          /* 移动速度 */
    int hp;             /* 当前生命值 */
    int max_hp;         /* 最大生命值 */
    int active;         /* 是否激活 */
    int weapon_level;   /* 武器等级（1-3） */
    int shield;         /* 护盾层数 */
    int shield_timer;   /* 护盾计时器 */
    int bomb_count;     /* 炸弹数量 */
} Player;

/**
 * @brief 敌机结构体
 */
typedef struct {
    int x;              /* X 坐标 */
    int y;              /* Y 坐标 */
    int width;          /* 宽度 */
    int height;         /* 高度 */
    int speed;          /* 移动速度 */
    int hp;             /* 当前生命值 */
    int max_hp;         /* 最大生命值 */
    EnemyType type;     /* 敌机类型 */
    int active;         /* 是否激活 */
    int shoot_timer;    /* 射击计时器 */
    int move_timer;     /* 移动计时器 */
    int move_dir;       /* 移动方向（Boss 使用） */
    int score_value;    /* 击杀得分 */
} Enemy;

/**
 * @brief 子弹结构体
 */
typedef struct {
    int x;              /* X 坐标 */
    int y;              /* Y 坐标 */
    int speed;          /* 移动速度 */
    int damage;         /* 伤害值 */
    int is_player;      /* 是否为玩家子弹 */
    int is_missile;     /* 是否为导弹 */
    int active;         /* 是否激活 */
} Bullet;

/**
 * @brief 爆炸效果结构体
 */
typedef struct {
    int x;              /* X 坐标 */
    int y;              /* Y 坐标 */
    int frame;          /* 当前帧 */
    int max_frames;     /* 总帧数 */
    int size;           /* 爆炸大小 */
    int active;         /* 是否激活 */
} Explosion;

/**
 * @brief 道具结构体
 */
typedef struct {
    int x;              /* X 坐标 */
    int y;              /* Y 坐标 */
    int speed;          /* 下落速度 */
    PowerUpType type;   /* 道具类型 */
    int timer;          /* 存在时间 */
    int active;         /* 是否激活 */
} PowerUp;

/**
 * @brief 飞机大战游戏结构体
 */
typedef struct {
    Player player;                          /* 玩家飞机 */
    Enemy enemies[AIRPLANE_MAX_ENEMIES];    /* 敌机数组 */
    Bullet bullets[AIRPLANE_MAX_BULLETS];   /* 子弹数组 */
    Explosion explosions[AIRPLANE_MAX_EXPLOSIONS]; /* 爆炸数组 */
    PowerUp powerups[AIRPLANE_MAX_POWERUPS];/* 道具数组 */
    AirplaneGameState state;                /* 游戏状态 */
    int score;                              /* 当前得分 */
    int high_score;                         /* 最高分 */
    int level;                              /* 当前关卡 */
    int lives;                              /* 生命数 */
    FrameBuffer *fb;                        /* 帧缓冲区指针 */
    pthread_t render_thread;                /* 渲染线程 */
    pthread_t logic_thread;                 /* 逻辑线程 */
    pthread_t music_thread;                 /* 音乐线程 */
    pthread_mutex_t mutex;                  /* 互斥锁 */
    int running;                            /* 运行标志 */
    int fps;                                /* 帧率 */
    int enemy_spawn_timer;                  /* 敌机生成计时器 */
    int level_timer;                        /* 关卡计时器 */
    int boss_active;                        /* Boss 是否激活 */
    int enemies_killed;                     /* 击杀敌机数 */
    int powerup_spawn_timer;                /* 道具生成计时器 */
    char status_text[64];                   /* 状态文本 */
} AirplaneGame;

/* ==============================================================================
 * 初始化和销毁函数
 * ============================================================================== */

int airplane_init(AirplaneGame *game, FrameBuffer *fb);
void airplane_destroy(AirplaneGame *game);
void airplane_reset(AirplaneGame *game);

/* ==============================================================================
 * 游戏控制函数
 * ============================================================================== */

int airplane_start(AirplaneGame *game);
int airplane_pause(AirplaneGame *game);
int airplane_resume(AirplaneGame *game);
int airplane_game_over(AirplaneGame *game);
int airplane_next_level(AirplaneGame *game);

/* ==============================================================================
 * 玩家控制函数
 * ============================================================================== */

void airplane_player_move(AirplaneGame *game, int dx, int dy);
void airplane_player_shoot(AirplaneGame *game);
void airplane_use_bomb(AirplaneGame *game);

/* ==============================================================================
 * 生成函数
 * ============================================================================== */

void airplane_spawn_enemy(AirplaneGame *game);
void airplane_spawn_boss(AirplaneGame *game);
void airplane_spawn_powerup(AirplaneGame *game, int x, int y);

/* ==============================================================================
 * 更新函数
 * ============================================================================== */

void airplane_update_bullets(AirplaneGame *game);
void airplane_update_enemies(AirplaneGame *game);
void airplane_update_powerups(AirplaneGame *game);
void airplane_update_explosions(AirplaneGame *game);
void airplane_update_player(AirplaneGame *game);
void airplane_check_collision(AirplaneGame *game);

/* ==============================================================================
 * 绘制函数
 * ============================================================================== */

void airplane_draw(AirplaneGame *game);
void airplane_draw_player(AirplaneGame *game);
void airplane_draw_enemies(AirplaneGame *game);
void airplane_draw_bullets(AirplaneGame *game);
void airplane_draw_explosions(AirplaneGame *game);
void airplane_draw_powerups(AirplaneGame *game);
void airplane_draw_hud(AirplaneGame *game);

/* ==============================================================================
 * 线程函数
 * ============================================================================== */

void* airplane_render_thread(void *arg);
void* airplane_logic_thread(void *arg);
void* airplane_music_thread(void *arg);
int airplane_start_threads(AirplaneGame *game);
void airplane_stop_threads(AirplaneGame *game);

/* ==============================================================================
 * 事件处理函数
 * ============================================================================== */

int airplane_handle_touch(AirplaneGame *game, int x, int y, int pressed, int released);

/* ==============================================================================
 * 辅助函数
 * ============================================================================== */

void airplane_enemy_shoot(AirplaneGame *game, int enemy_index);
void airplane_boss_shoot(AirplaneGame *game, int boss_index);
void airplane_create_explosion(AirplaneGame *game, int x, int y, int size);

#endif /* _AIRPLANE_H_ */
