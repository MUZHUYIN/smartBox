/**
 * @file airplane.c
 * @brief 飞机大战游戏模块实现
 * 
 * 本文件实现了飞机大战游戏的完整功能，包括：
 * - 玩家飞机控制和射击
 * - 敌机生成和 AI 行为
 * - Boss 战斗系统
 * - 子弹碰撞检测
 * - 道具系统（生命、武器升级、护盾、炸弹）
 * - 爆炸特效
 * - 关卡系统
 * - 多线程并发（渲染、逻辑、音乐线程）
 * 
 * 技术要点：
 * - 使用 pthread 实现多线程并发
 * - 使用 mutex 保护共享数据
 * - 基于帧的游戏循环
 * - 简单的碰撞检测算法
 */

#include "airplane.h"  /* 飞机大战头文件，包含数据结构定义和函数声明 */
#include "ui.h"        /* 用户界面头文件，包含界面绘制相关定义 */

#include <sys/time.h>  /* 时间相关头文件，用于获取精确时间 */

/* 颜色宏定义 */
#define COLOR_BG         0xFF1A1A2E    /* 背景颜色：深蓝色 */
#define COLOR_PLAYER     0xFF00FF00    /* 玩家飞机颜色：绿色 */
#define COLOR_ENEMY1     0xFFFF0000    /* 普通敌机颜色：红色 */
#define COLOR_ENEMY2     0xFFFF6600    /* 快速敌机颜色：橙色 */
#define COLOR_ENEMY3     0xFFFF00FF    /* 坦克敌机颜色：紫色 */
#define COLOR_ENEMY_BOSS 0xFFFF0000    /* Boss 敌机颜色：红色 */
#define COLOR_BULLET_P   0xFFFFFF00    /* 玩家子弹颜色：黄色 */
#define COLOR_BULLET_E   0xFFFF0000    /* 敌机子弹颜色：红色 */
#define COLOR_EXPLOSION  0xFFFF6600    /* 爆炸特效颜色：橙色 */
#define COLOR_POWERUP_LIFE   0xFF00FF00    /* 生命道具颜色：绿色 */
#define COLOR_POWERUP_WEAPON 0xFF00FFFF    /* 武器道具颜色：青色 */
#define COLOR_POWERUP_SHIELD 0xFF0000FF    /* 护盾道具颜色：蓝色 */
#define COLOR_POWERUP_BOMB   0xFFFFFFFF    /* 炸弹道具颜色：白色 */
#define COLOR_TEXT       0xFFFFFFFF    /* 文字颜色：白色 */
#define COLOR_ACCENT     0xFFE94560    /* 强调颜色：粉红色 */

/**
 * @brief 获取敌机颜色
 * 
 * 根据敌机类型返回对应的颜色值。
 * 
 * @param type 敌机类型
 * @return 对应的颜色值
 */
static unsigned int get_enemy_color(EnemyType type)
{
    switch (type) {
        case ENEMY_TYPE_NORMAL: return COLOR_ENEMY1;  /* 普通敌机：红色 */
        case ENEMY_TYPE_FAST:   return COLOR_ENEMY2;  /* 快速敌机：橙色 */
        case ENEMY_TYPE_TANK:   return COLOR_ENEMY3;  /* 坦克敌机：紫色 */
        case ENEMY_TYPE_BOSS:   return COLOR_ENEMY_BOSS;  /* Boss：红色 */
        default:                return COLOR_ENEMY1;  /* 默认：红色 */
    }
}

/**
 * @brief 获取道具颜色
 * 
 * 根据道具类型返回对应的颜色值。
 * 
 * @param type 道具类型
 * @return 对应的颜色值
 */
static unsigned int get_powerup_color(PowerUpType type)
{
    switch (type) {
        case POWERUP_TYPE_LIFE:   return COLOR_POWERUP_LIFE;    /* 生命道具：绿色 */
        case POWERUP_TYPE_WEAPON: return COLOR_POWERUP_WEAPON;  /* 武器道具：青色 */
        case POWERUP_TYPE_SHIELD: return COLOR_POWERUP_SHIELD;  /* 护盾道具：蓝色 */
        case POWERUP_TYPE_BOMB:   return COLOR_POWERUP_BOMB;    /* 炸弹道具：白色 */
        default:                  return COLOR_POWERUP_LIFE;    /* 默认：绿色 */
    }
}

/**
 * @brief 初始化飞机大战游戏
 * 
 * 初始化游戏结构体的所有成员变量，设置初始游戏状态。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @param fb 指向 FrameBuffer 结构体的指针
 * @return 成功返回 SUCCESS
 */
int airplane_init(AirplaneGame *game, FrameBuffer *fb)
{
    /* 将整个结构体清零 */
    memset(game, 0, sizeof(AirplaneGame));
    
    /* 设置帧缓冲区指针 */
    game->fb = fb;
    
    /* 设置游戏状态为空闲 */
    game->state = AIRPLANE_STATE_IDLE;
    
    /* 初始化分数 */
    game->score = 0;
    
    /* 初始化最高分 */
    game->high_score = 0;
    
    /* 初始化关卡为 1 */
    game->level = 1;
    
    /* 初始化生命数为 2 */
    game->lives = 2;
    
    /* 设置运行标志为 FALSE */
    game->running = FALSE;
    
    /* 设置帧率为 30 FPS */
    game->fps = 30;
    
    /* 初始化敌机生成计时器 */
    game->enemy_spawn_timer = 0;
    
    /* 初始化关卡计时器 */
    game->level_timer = 0;
    
    /* 初始化 Boss 激活标志 */
    game->boss_active = 0;
    
    /* 初始化击杀敌机计数 */
    game->enemies_killed = 0;
    
    /* 初始化道具生成计时器 */
    game->powerup_spawn_timer = 0;
    
    /* 初始化玩家飞机 */
    /* 设置初始位置：屏幕底部中央 */
    game->player.x = SCREEN_WIDTH / 2;
    game->player.y = SCREEN_HEIGHT - 60;
    
    /* 设置飞机尺寸 */
    game->player.width = 40;
    game->player.height = 40;
    
    /* 设置移动速度 */
    game->player.speed = AIRPLANE_PLAYER_SPEED;
    
    /* 设置生命值 */
    game->player.hp = 100;
    game->player.max_hp = 100;
    
    /* 设置激活状态 */
    game->player.active = 1;
    
    /* 设置武器等级为 1 */
    game->player.weapon_level = 1;
    
    /* 设置护盾数为 0 */
    game->player.shield = 0;
    
    /* 设置炸弹数为 0 */
    game->player.bomb_count = 0;
    
    /* 初始化互斥锁 */
    pthread_mutex_init(&game->mutex, NULL);
    
    return SUCCESS;
}

/**
 * @brief 销毁飞机大战游戏
 * 
 * 停止所有线程，销毁互斥锁。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_destroy(AirplaneGame *game)
{
    /* 停止所有游戏线程 */
    airplane_stop_threads(game);
    
    /* 销毁互斥锁 */
    pthread_mutex_destroy(&game->mutex);
}

/**
 * @brief 重置游戏状态
 * 
 * 重置所有游戏数据，开始新游戏。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_reset(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 重置分数 */
    game->score = 0;
    
    /* 重置关卡 */
    game->level = 1;
    
    /* 重置生命数 */
    game->lives = 2;
    
    /* 设置游戏状态为进行中 */
    game->state = AIRPLANE_STATE_PLAYING;
    
    /* 重置敌机生成计时器 */
    game->enemy_spawn_timer = 0;
    
    /* 重置关卡计时器 */
    game->level_timer = 0;
    
    /* 重置 Boss 激活标志 */
    game->boss_active = 0;
    
    /* 重置击杀计数 */
    game->enemies_killed = 0;
    
    /* 重置道具生成计时器 */
    game->powerup_spawn_timer = 0;
    
    /* 重置玩家飞机位置 */
    game->player.x = SCREEN_WIDTH / 2;
    game->player.y = SCREEN_HEIGHT - 60;
    game->player.width = 40;
    game->player.height = 40;
    game->player.speed = AIRPLANE_PLAYER_SPEED;
    game->player.hp = 100;
    game->player.max_hp = 100;
    game->player.active = 1;
    game->player.weapon_level = 1;
    game->player.shield = 0;
    game->player.bomb_count = 0;
    
    /* 清空所有敌机 */
    for (i = 0; i < AIRPLANE_MAX_ENEMIES; i++) {
        game->enemies[i].active = 0;
    }
    
    /* 清空所有子弹 */
    for (i = 0; i < AIRPLANE_MAX_BULLETS; i++) {
        game->bullets[i].active = 0;
    }
    
    /* 清空所有爆炸效果 */
    for (i = 0; i < AIRPLANE_MAX_EXPLOSIONS; i++) {
        game->explosions[i].active = 0;
    }
    
    /* 清空所有道具 */
    for (i = 0; i < AIRPLANE_MAX_POWERUPS; i++) {
        game->powerups[i].active = 0;
    }
    
    /* 设置状态文本 */
    snprintf(game->status_text, sizeof(game->status_text), "Level %d", game->level);
}

/**
 * @brief 开始游戏
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @return 成功返回 SUCCESS
 */
int airplane_start(AirplaneGame *game)
{
    game->state = AIRPLANE_STATE_PLAYING;
    return SUCCESS;
}

/**
 * @brief 暂停游戏
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int airplane_pause(AirplaneGame *game)
{
    /* 只有在游戏进行中才能暂停 */
    if (game->state == AIRPLANE_STATE_PLAYING) {
        game->state = AIRPLANE_STATE_PAUSED;
        return SUCCESS;
    }
    return FAILURE;
}

/**
 * @brief 恢复游戏
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int airplane_resume(AirplaneGame *game)
{
    /* 只有在暂停状态才能恢复 */
    if (game->state == AIRPLANE_STATE_PAUSED) {
        game->state = AIRPLANE_STATE_PLAYING;
        return SUCCESS;
    }
    return FAILURE;
}

/**
 * @brief 移动玩家飞机
 * 
 * 根据输入的位移量移动玩家飞机，并进行边界检查。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @param dx X 方向位移量
 * @param dy Y 方向位移量
 */
void airplane_player_move(AirplaneGame *game, int dx, int dy)
{
    /* 只有在游戏进行中才能移动 */
    if (game->state != AIRPLANE_STATE_PLAYING) return;
    
    /* 更新玩家位置 */
    game->player.x += dx;
    game->player.y += dy;
    
    /* 左边界检查 */
    if (game->player.x < game->player.width / 2) {
        game->player.x = game->player.width / 2;
    }
    
    /* 右边界检查 */
    if (game->player.x > SCREEN_WIDTH - game->player.width / 2) {
        game->player.x = SCREEN_WIDTH - game->player.width / 2;
    }
    
    /* 上边界检查 */
    if (game->player.y < game->player.height / 2) {
        game->player.y = game->player.height / 2;
    }
    
    /* 下边界检查 */
    if (game->player.y > SCREEN_HEIGHT - game->player.height / 2) {
        game->player.y = SCREEN_HEIGHT - game->player.height / 2;
    }
}

/**
 * @brief 玩家发射子弹
 * 
 * 根据武器等级发射相应数量的子弹。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_player_shoot(AirplaneGame *game)
{
    /* 只有在游戏进行中才能射击 */
    if (game->state != AIRPLANE_STATE_PLAYING) return;
    
    /* 循环变量 */
    int i;
    
    /* 根据武器等级确定发射子弹数量 */
    int bullets_to_fire = game->player.weapon_level;
    
    /* 遍历子弹数组，找到空闲位置发射子弹 */
    for (i = 0; i < AIRPLANE_MAX_BULLETS && bullets_to_fire > 0; i++) {
        /* 找到未激活的子弹槽位 */
        if (!game->bullets[i].active) {
            /* 设置子弹起始位置（玩家飞机顶部） */
            game->bullets[i].x = game->player.x;
            game->bullets[i].y = game->player.y - game->player.height / 2;
            
            /* 设置子弹速度 */
            game->bullets[i].speed = AIRPLANE_BULLET_SPEED;
            
            /* 设置子弹伤害（根据武器等级） */
            game->bullets[i].damage = 10 * game->player.weapon_level;
            
            /* 标记为玩家子弹 */
            game->bullets[i].is_player = 1;
            
            /* 标记为非导弹 */
            game->bullets[i].is_missile = 0;
            
            /* 激活子弹 */
            game->bullets[i].active = 1;
            
            /* 减少待发射数量 */
            bullets_to_fire--;
        }
    }
}

/**
 * @brief 生成普通敌机
 * 
 * 在屏幕顶部随机位置生成一架敌机，类型随机确定。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_spawn_enemy(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历敌机数组，找到空闲位置 */
    for (i = 0; i < AIRPLANE_MAX_ENEMIES; i++) {
        /* 找到未激活的敌机槽位 */
        if (!game->enemies[i].active) {
            /* 随机生成 X 坐标（避开边缘） */
            game->enemies[i].x = rand() % (SCREEN_WIDTH - 60) + 30;
            
            /* Y 坐标从屏幕上方开始 */
            game->enemies[i].y = -30;
            
            /* 设置敌机尺寸 */
            game->enemies[i].width = 30;
            game->enemies[i].height = 30;
            
            /* 随机决定敌机类型 */
            int type_roll = rand() % 100;
            
            if (type_roll < 50) {
                /* 50% 概率：普通敌机 */
                game->enemies[i].type = ENEMY_TYPE_NORMAL;
                game->enemies[i].speed = AIRPLANE_ENEMY_SPEED + game->level;
                game->enemies[i].hp = 30 + game->level * 8;
                game->enemies[i].score_value = 10;
            } else if (type_roll < 80) {
                /* 30% 概率：快速敌机 */
                game->enemies[i].type = ENEMY_TYPE_FAST;
                game->enemies[i].speed = AIRPLANE_ENEMY_SPEED + game->level + 3;
                game->enemies[i].hp = 15 + game->level * 5;
                game->enemies[i].score_value = 15;
            } else {
                /* 20% 概率：坦克敌机 */
                game->enemies[i].type = ENEMY_TYPE_TANK;
                game->enemies[i].speed = AIRPLANE_ENEMY_SPEED + game->level / 2;
                game->enemies[i].hp = 80 + game->level * 15;
                game->enemies[i].score_value = 25;
            }
            
            /* 记录最大生命值（用于显示血条） */
            game->enemies[i].max_hp = game->enemies[i].hp;
            
            /* 激活敌机 */
            game->enemies[i].active = 1;
            
            /* 设置射击计时器（随机延迟） */
            game->enemies[i].shoot_timer = rand() % 40 + 20;
            
            /* 生成一架敌机后退出循环 */
            break;
        }
    }
}

/**
 * @brief 生成 Boss 敌机
 * 
 * 在屏幕顶部中央生成 Boss 敌机。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_spawn_boss(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历敌机数组，找到空闲位置 */
    for (i = 0; i < AIRPLANE_MAX_ENEMIES; i++) {
        /* 找到未激活的敌机槽位 */
        if (!game->enemies[i].active) {
            /* 设置 Boss 初始位置（屏幕顶部中央） */
            game->enemies[i].x = SCREEN_WIDTH / 2;
            game->enemies[i].y = -60;
            
            /* 设置 Boss 尺寸（随关卡增大） */
            game->enemies[i].width = 80 + game->level * 5;
            game->enemies[i].height = 60 + game->level * 3;
            
            /* 设置敌机类型为 Boss */
            game->enemies[i].type = ENEMY_TYPE_BOSS;
            
            /* 设置 Boss 移动速度 */
            game->enemies[i].speed = 2 + game->level / 2;
            
            /* 设置 Boss 生命值（随关卡增加） */
            game->enemies[i].hp = 800 + game->level * 300;
            game->enemies[i].max_hp = game->enemies[i].hp;
            
            /* 激活 Boss */
            game->enemies[i].active = 1;
            
            /* 设置射击计时器 */
            game->enemies[i].shoot_timer = 3;
            
            /* 设置移动计时器 */
            game->enemies[i].move_timer = 0;
            
            /* 设置初始移动方向（向右） */
            game->enemies[i].move_dir = 1;
            
            /* 设置击杀得分 */
            game->enemies[i].score_value = 100 + game->level * 50;
            
            /* 标记 Boss 已激活 */
            game->boss_active = 1;
            
            /* 更新状态文本 */
            snprintf(game->status_text, sizeof(game->status_text), "BOSS Lv%d!", game->level);
            
            break;
        }
    }
}

/**
 * @brief 生成道具
 * 
 * 在指定位置生成随机类型的道具。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @param x 道具生成的 X 坐标
 * @param y 道具生成的 Y 坐标
 */
void airplane_spawn_powerup(AirplaneGame *game, int x, int y)
{
    /* 循环变量 */
    int i;
    
    /* 遍历道具数组，找到空闲位置 */
    for (i = 0; i < AIRPLANE_MAX_POWERUPS; i++) {
        /* 找到未激活的道具槽位 */
        if (!game->powerups[i].active) {
            /* 设置道具位置 */
            game->powerups[i].x = x;
            game->powerups[i].y = y;
            
            /* 设置道具下落速度 */
            game->powerups[i].speed = 2;
            
            /* 设置道具存在时间（帧数） */
            game->powerups[i].timer = 300;
            
            /* 随机决定道具类型 */
            int type_roll = rand() % 100;
            
            if (type_roll < 40) {
                /* 40% 概率：生命道具 */
                game->powerups[i].type = POWERUP_TYPE_LIFE;
            } else if (type_roll < 70) {
                /* 30% 概率：武器升级道具 */
                game->powerups[i].type = POWERUP_TYPE_WEAPON;
            } else if (type_roll < 90) {
                /* 20% 概率：护盾道具 */
                game->powerups[i].type = POWERUP_TYPE_SHIELD;
            } else {
                /* 10% 概率：炸弹道具 */
                game->powerups[i].type = POWERUP_TYPE_BOMB;
            }
            
            /* 激活道具 */
            game->powerups[i].active = 1;
            
            break;
        }
    }
}

/**
 * @brief 更新所有子弹位置
 * 
 * 移动所有激活的子弹，检查是否超出屏幕边界。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_update_bullets(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有子弹 */
    for (i = 0; i < AIRPLANE_MAX_BULLETS; i++) {
        /* 只处理激活的子弹 */
        if (game->bullets[i].active) {
            /* 根据子弹所有者决定移动方向 */
            if (game->bullets[i].is_player) {
                /* 玩家子弹向上移动 */
                game->bullets[i].y -= game->bullets[i].speed;
            } else {
                /* 敌机子弹向下移动 */
                game->bullets[i].y += game->bullets[i].speed;
            }
            
            /* 检查是否超出屏幕边界 */
            if (game->bullets[i].y < 0 || game->bullets[i].y > SCREEN_HEIGHT) {
                /* 超出边界则停用子弹 */
                game->bullets[i].active = 0;
            }
        }
    }
}

/**
 * @brief 更新所有敌机状态
 * 
 * 移动敌机，处理射击逻辑，检查边界。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_update_enemies(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有敌机 */
    for (i = 0; i < AIRPLANE_MAX_ENEMIES; i++) {
        /* 只处理激活的敌机 */
        if (game->enemies[i].active) {
            /* Boss 敌机的特殊行为 */
            if (game->enemies[i].type == ENEMY_TYPE_BOSS) {
                /* Boss 先移动到屏幕顶部指定位置 */
                if (game->enemies[i].y < 50) {
                    game->enemies[i].y += game->enemies[i].speed;
                }
                
                /* Boss 左右移动 */
                int move_speed = 2 + game->level / 2;
                game->enemies[i].x += game->enemies[i].move_dir * move_speed;
                
                /* 边界检查，碰到边界则反向移动 */
                int margin = game->enemies[i].width / 2 + 10;
                if (game->enemies[i].x < margin) {
                    game->enemies[i].x = margin;
                    game->enemies[i].move_dir = 1;  /* 向右 */
                }
                if (game->enemies[i].x > SCREEN_WIDTH - margin) {
                    game->enemies[i].x = SCREEN_WIDTH - margin;
                    game->enemies[i].move_dir = -1;  /* 向左 */
                }
                
                /* Boss 射击逻辑 */
                game->enemies[i].shoot_timer--;
                if (game->enemies[i].shoot_timer <= 0) {
                    /* 发射子弹 */
                    airplane_boss_shoot(game, i);
                    
                    /* 计算下次射击间隔（随关卡加快） */
                    int shoot_interval = 12 - game->level;
                    if (shoot_interval < 2) shoot_interval = 2;
                    game->enemies[i].shoot_timer = shoot_interval + rand() % 2;
                }
            } else {
                /* 普通敌机：向下移动 */
                game->enemies[i].y += game->enemies[i].speed;
                
                /* 敌机射击逻辑 */
                game->enemies[i].shoot_timer--;
                if (game->enemies[i].shoot_timer <= 0) {
                    /* 发射子弹 */
                    airplane_enemy_shoot(game, i);
                    
                    /* 设置下次射击间隔 */
                    game->enemies[i].shoot_timer = 25 - game->level + rand() % 20;
                }
                
                /* 检查是否飞出屏幕底部 */
                if (game->enemies[i].y > SCREEN_HEIGHT + 30) {
                    game->enemies[i].active = 0;
                }
            }
        }
    }
}

/**
 * @brief 敌机发射子弹
 * 
 * 指定敌机发射一颗子弹。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @param enemy_index 敌机在数组中的索引
 */
void airplane_enemy_shoot(AirplaneGame *game, int enemy_index)
{
    /* 检查敌机是否激活 */
    if (!game->enemies[enemy_index].active) return;
    
    /* 循环变量 */
    int i;
    
    /* 遍历子弹数组，找到空闲位置 */
    for (i = 0; i < AIRPLANE_MAX_BULLETS; i++) {
        if (!game->bullets[i].active) {
            /* 设置子弹起始位置（敌机底部） */
            game->bullets[i].x = game->enemies[enemy_index].x;
            game->bullets[i].y = game->enemies[enemy_index].y + game->enemies[enemy_index].height / 2;
            
            /* 设置子弹速度（比玩家子弹慢） */
            game->bullets[i].speed = AIRPLANE_BULLET_SPEED / 2 + game->level;
            
            /* 设置子弹伤害 */
            game->bullets[i].damage = 15 + game->level * 2;
            
            /* 标记为敌机子弹 */
            game->bullets[i].is_player = 0;
            
            /* 标记为非导弹 */
            game->bullets[i].is_missile = 0;
            
            /* 激活子弹 */
            game->bullets[i].active = 1;
            
            break;
        }
    }
}

/**
 * @brief Boss 发射子弹
 * 
 * Boss 发射多颗子弹（散射模式）。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @param boss_index Boss 在敌机数组中的索引
 */
void airplane_boss_shoot(AirplaneGame *game, int boss_index)
{
    /* 检查 Boss 是否激活 */
    if (!game->enemies[boss_index].active) return;
    
    /* 循环变量 */
    int i;
    
    /* 定义散射角度（5 个方向） */
    int angles[] = {-30, -15, 0, 15, 30};
    
    /* 发射 5 颗子弹 */
    for (i = 0; i < 5; i++) {
        int bullet_idx;
        
        /* 遍历子弹数组，找到空闲位置 */
        for (bullet_idx = 0; bullet_idx < AIRPLANE_MAX_BULLETS; bullet_idx++) {
            if (!game->bullets[bullet_idx].active) {
                /* 设置子弹起始位置 */
                game->bullets[bullet_idx].x = game->enemies[boss_index].x;
                game->bullets[bullet_idx].y = game->enemies[boss_index].y + game->enemies[boss_index].height / 2;
                
                /* 设置子弹速度 */
                game->bullets[bullet_idx].speed = AIRPLANE_BULLET_SPEED / 2;
                
                /* 设置子弹伤害 */
                game->bullets[bullet_idx].damage = 15;
                
                /* 标记为敌机子弹 */
                game->bullets[bullet_idx].is_player = 0;
                
                /* 标记为非导弹 */
                game->bullets[bullet_idx].is_missile = 0;
                
                /* 激活子弹 */
                game->bullets[bullet_idx].active = 1;
                
                break;
            }
        }
    }
}

/**
 * @brief 更新所有道具状态
 * 
 * 移动道具，更新存在时间，检查是否过期。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_update_powerups(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有道具 */
    for (i = 0; i < AIRPLANE_MAX_POWERUPS; i++) {
        /* 只处理激活的道具 */
        if (game->powerups[i].active) {
            /* 道具向下移动 */
            game->powerups[i].y += game->powerups[i].speed;
            
            /* 减少存在时间 */
            game->powerups[i].timer--;
            
            /* 检查是否超出屏幕或过期 */
            if (game->powerups[i].y > SCREEN_HEIGHT || game->powerups[i].timer <= 0) {
                game->powerups[i].active = 0;
            }
        }
    }
}

/**
 * @brief 检测所有碰撞
 * 
 * 检测玩家子弹与敌机、敌机子弹与玩家、敌机与玩家、道具与玩家之间的碰撞。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_check_collision(AirplaneGame *game)
{
    /* 循环变量 */
    int i, j;
    
    /* === 检测玩家子弹与敌机的碰撞 === */
    for (i = 0; i < AIRPLANE_MAX_BULLETS; i++) {
        /* 只检查激活的玩家子弹 */
        if (!game->bullets[i].active || !game->bullets[i].is_player) continue;
        
        /* 遍历所有敌机 */
        for (j = 0; j < AIRPLANE_MAX_ENEMIES; j++) {
            /* 只检查激活的敌机 */
            if (!game->enemies[j].active) continue;
            
            /* 计算子弹与敌机的距离 */
            int dx = abs(game->bullets[i].x - game->enemies[j].x);
            int dy = abs(game->bullets[i].y - game->enemies[j].y);
            
            /* 检测碰撞（矩形碰撞检测） */
            if (dx < game->enemies[j].width / 2 && dy < game->enemies[j].height / 2) {
                /* 停用子弹 */
                game->bullets[i].active = 0;
                
                /* 如果敌机已死亡，跳过 */
                if (game->enemies[j].hp <= 0) {
                    continue;
                }
                
                /* 扣除敌机生命值 */
                game->enemies[j].hp -= game->bullets[i].damage;
                
                /* 检查敌机是否死亡 */
                if (game->enemies[j].hp <= 0) {
                    /* 确定爆炸效果大小 */
                    int exp_size = (game->enemies[j].type == ENEMY_TYPE_BOSS) ? 40 : 20;
                    
                    /* 创建爆炸效果 */
                    airplane_create_explosion(game, game->enemies[j].x, game->enemies[j].y, exp_size);
                    
                    /* 增加得分 */
                    game->score += game->enemies[j].score_value * game->level;
                    
                    /* 增加击杀计数 */
                    game->enemies_killed++;
                    
                    /* 停用敌机 */
                    game->enemies[j].active = 0;
                    
                    /* 如果是 Boss，进入下一关 */
                    if (game->enemies[j].type == ENEMY_TYPE_BOSS) {
                        game->boss_active = 0;
                        game->score += 500;  /* Boss 额外奖励 */
                        airplane_next_level(game);
                    }
                    
                    /* 10% 概率掉落道具 */
                    if (rand() % 100 < 10) {
                        airplane_spawn_powerup(game, game->enemies[j].x, game->enemies[j].y);
                    }
                }
                
                break;  /* 一颗子弹只能击中一个目标 */
            }
        }
    }
    
    /* === 检测敌机子弹与玩家的碰撞 === */
    for (i = 0; i < AIRPLANE_MAX_BULLETS; i++) {
        /* 只检查激活的敌机子弹 */
        if (!game->bullets[i].active || game->bullets[i].is_player) continue;
        
        /* 计算子弹与玩家的距离 */
        int dx = abs(game->player.x - game->bullets[i].x);
        int dy = abs(game->player.y - game->bullets[i].y);
        
        /* 检测碰撞 */
        if (dx < game->player.width / 2 && dy < game->player.height / 2) {
            /* 停用子弹 */
            game->bullets[i].active = 0;
            
            /* 检查玩家是否有护盾 */
            if (game->player.shield > 0) {
                /* 有护盾，消耗一层护盾 */
                game->player.shield--;
            } else {
                /* 无护盾，扣除生命值 */
                game->player.hp -= game->bullets[i].damage;
                
                /* 检查玩家是否死亡 */
                if (game->player.hp <= 0) {
                    /* 减少生命数 */
                    game->lives--;
                    
                    /* 检查是否游戏结束 */
                    if (game->lives <= 0) {
                        game->state = AIRPLANE_STATE_OVER;
                    } else {
                        /* 还有生命，恢复生命值 */
                        game->player.hp = game->player.max_hp;
                    }
                }
            }
            
            break;  /* 一颗子弹只能击中一次 */
        }
    }
    
    /* === 检测敌机与玩家的碰撞 === */
    for (j = 0; j < AIRPLANE_MAX_ENEMIES; j++) {
        /* 只检查激活的敌机 */
        if (!game->enemies[j].active) continue;
        
        /* 计算敌机与玩家的距离 */
        int dx = abs(game->player.x - game->enemies[j].x);
        int dy = abs(game->player.y - game->enemies[j].y);
        
        /* 检测碰撞 */
        if (dx < (game->player.width + game->enemies[j].width) / 2 &&
            dy < (game->player.height + game->enemies[j].height) / 2) {
            
            /* 与 Boss 碰撞直接游戏结束 */
            if (game->enemies[j].type == ENEMY_TYPE_BOSS) {
                airplane_create_explosion(game, game->player.x, game->player.y, 50);
                game->player.hp = 0;
                game->lives = 0;
                game->state = AIRPLANE_STATE_OVER;
                return;
            }
            
            /* 创建爆炸效果 */
            int exp_size = 20;
            airplane_create_explosion(game, game->enemies[j].x, game->enemies[j].y, exp_size);
            
            /* 停用敌机 */
            game->enemies[j].active = 0;
            
            /* 检查玩家是否有护盾 */
            if (game->player.shield > 0) {
                /* 有护盾，消耗一层护盾 */
                game->player.shield--;
            } else {
                /* 无护盾，扣除生命值 */
                game->player.hp -= 30;
                
                /* 检查玩家是否死亡 */
                if (game->player.hp <= 0) {
                    game->lives--;
                    if (game->lives <= 0) {
                        game->state = AIRPLANE_STATE_OVER;
                    } else {
                        game->player.hp = game->player.max_hp;
                    }
                }
            }
            
            break;
        }
    }
    
    /* === 检测道具与玩家的碰撞 === */
    for (i = 0; i < AIRPLANE_MAX_POWERUPS; i++) {
        /* 只检查激活的道具 */
        if (!game->powerups[i].active) continue;
        
        /* 计算道具与玩家的距离 */
        int dx = abs(game->player.x - game->powerups[i].x);
        int dy = abs(game->player.y - game->powerups[i].y);
        
        /* 检测碰撞 */
        if (dx < game->player.width / 2 + 15 && dy < game->player.height / 2 + 15) {
            /* 根据道具类型应用效果 */
            switch (game->powerups[i].type) {
                case POWERUP_TYPE_LIFE:
                    /* 生命道具：增加一条生命 */
                    game->lives++;
                    break;
                    
                case POWERUP_TYPE_WEAPON:
                    /* 武器道具：升级武器（最高3级） */
                    if (game->player.weapon_level < 3) {
                        game->player.weapon_level++;
                    }
                    break;
                    
                case POWERUP_TYPE_SHIELD:
                    /* 护盾道具：获得3层护盾 */
                    game->player.shield = 3;
                    break;
                    
                case POWERUP_TYPE_BOMB:
                    /* 炸弹道具：获得一颗炸弹 */
                    game->player.bomb_count++;
                    break;
            }
            
            /* 停用道具 */
            game->powerups[i].active = 0;
        }
    }
}

/**
 * @brief 创建爆炸效果
 * 
 * 在指定位置创建一个新的爆炸效果。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @param x 爆炸中心 X 坐标
 * @param y 爆炸中心 Y 坐标
 * @param size 爆炸效果最大尺寸
 */
void airplane_create_explosion(AirplaneGame *game, int x, int y, int size)
{
    /* 循环变量 */
    int i;
    
    /* 遍历爆炸效果数组，找到空闲位置 */
    for (i = 0; i < AIRPLANE_MAX_EXPLOSIONS; i++) {
        if (!game->explosions[i].active) {
            /* 设置爆炸位置 */
            game->explosions[i].x = x;
            game->explosions[i].y = y;
            
            /* 设置初始帧数为 0 */
            game->explosions[i].frame = 0;
            
            /* 设置总帧数 */
            game->explosions[i].max_frames = 15;
            
            /* 设置爆炸大小 */
            game->explosions[i].size = size;
            
            /* 激活爆炸效果 */
            game->explosions[i].active = 1;
            
            break;
        }
    }
}

/**
 * @brief 更新所有爆炸效果
 * 
 * 更新爆炸动画帧数，检查是否播放完毕。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_update_explosions(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有爆炸效果 */
    for (i = 0; i < AIRPLANE_MAX_EXPLOSIONS; i++) {
        /* 只处理激活的爆炸效果 */
        if (game->explosions[i].active) {
            /* 增加帧数 */
            game->explosions[i].frame++;
            
            /* 检查是否播放完毕 */
            if (game->explosions[i].frame >= game->explosions[i].max_frames) {
                game->explosions[i].active = 0;
            }
        }
    }
}

/**
 * @brief 绘制游戏画面
 * 
 * 根据游戏状态绘制相应的界面。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_draw(AirplaneGame *game)
{
    /* 清屏 */
    fb_clear(game->fb, COLOR_BG);
    
    /* 如果游戏结束，显示结束界面 */
    if (game->state == AIRPLANE_STATE_OVER) {
        /* 显示 "YOU DIED!" 文字 */
        fb_draw_string_centered(game->fb, SCREEN_HEIGHT / 2 - 60, "YOU DIED!", 0xFFFF0000);
        
        /* 显示最终得分 */
        char score_text[64];
        snprintf(score_text, sizeof(score_text), "Final Score: %d", game->score);
        fb_draw_string_centered(game->fb, SCREEN_HEIGHT / 2 - 20, score_text, COLOR_TEXT);
        
        /* 如果是新纪录，显示提示 */
        if (game->score >= game->high_score) {
            fb_draw_string_centered(game->fb, SCREEN_HEIGHT / 2 + 10, "NEW HIGH SCORE!", 0xFFFFFF00);
        }
        
        /* 绘制重新开始和退出按钮 */
        fb_draw_button(game->fb, SCREEN_WIDTH / 2 - 130, SCREEN_HEIGHT / 2 + 50, 120, 40, "Restart", COLOR_ACCENT, 0xFF00FF00);
        fb_draw_button(game->fb, SCREEN_WIDTH / 2 + 10, SCREEN_HEIGHT / 2 + 50, 120, 40, "Exit", COLOR_ACCENT, 0xFFFF6B6B);
    } else {
        /* 游戏进行中，绘制游戏元素 */
        airplane_draw_player(game);      /* 绘制玩家飞机 */
        airplane_draw_enemies(game);     /* 绘制敌机 */
        airplane_draw_bullets(game);     /* 绘制子弹 */
        airplane_draw_explosions(game);  /* 绘制爆炸效果 */
        airplane_draw_powerups(game);    /* 绘制道具 */
        airplane_draw_hud(game);         /* 绘制 HUD 界面 */
    }
}

/**
 * @brief 绘制玩家飞机
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_draw_player(AirplaneGame *game)
{
    /* 如果玩家未激活，不绘制 */
    if (!game->player.active) return;
    
    /* 计算绘制位置（左上角坐标） */
    int x = game->player.x - game->player.width / 2;
    int y = game->player.y - game->player.height / 2;
    
    /* 绘制玩家飞机主体 */
    fb_draw_rect_fill(game->fb, x, y, game->player.width, game->player.height, COLOR_PLAYER);
    
    /* 如果有护盾，绘制护盾效果 */
    if (game->player.shield > 0) {
        fb_draw_circle(game->fb, game->player.x, game->player.y, 
                       game->player.width / 2 + 5, COLOR_POWERUP_SHIELD);
    }
    
    /* 绘制飞机头部（炮管） */
    fb_draw_rect_fill(game->fb, x + game->player.width / 2 - 3, y - 10, 6, 10, COLOR_BULLET_P);
}

/**
 * @brief 绘制所有敌机
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_draw_enemies(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有敌机 */
    for (i = 0; i < AIRPLANE_MAX_ENEMIES; i++) {
        /* 只绘制激活的敌机 */
        if (game->enemies[i].active) {
            /* 获取敌机颜色 */
            unsigned int color = get_enemy_color(game->enemies[i].type);
            
            /* 计算绘制位置 */
            int x = game->enemies[i].x - game->enemies[i].width / 2;
            int y = game->enemies[i].y - game->enemies[i].height / 2;
            
            /* 绘制敌机主体 */
            fb_draw_rect_fill(game->fb, x, y, game->enemies[i].width, game->enemies[i].height, color);
            
            /* 如果是 Boss，绘制血条 */
            if (game->enemies[i].type == ENEMY_TYPE_BOSS) {
                /* 计算血条宽度 */
                int hp_bar_width = game->enemies[i].width * game->enemies[i].hp / game->enemies[i].max_hp;
                
                /* 绘制血条背景 */
                fb_draw_rect_fill(game->fb, x, y - 10, game->enemies[i].width, 5, 0xFF333333);
                
                /* 绘制当前血量 */
                fb_draw_rect_fill(game->fb, x, y - 10, hp_bar_width, 5, 0xFF00FF00);
            }
        }
    }
}

/**
 * @brief 绘制所有子弹
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_draw_bullets(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有子弹 */
    for (i = 0; i < AIRPLANE_MAX_BULLETS; i++) {
        /* 只绘制激活的子弹 */
        if (game->bullets[i].active) {
            /* 根据所有者选择颜色 */
            unsigned int color = game->bullets[i].is_player ? COLOR_BULLET_P : COLOR_BULLET_E;
            
            /* 绘制子弹（小矩形） */
            fb_draw_rect_fill(game->fb, game->bullets[i].x - 2, game->bullets[i].y - 5, 4, 10, color);
        }
    }
}

/**
 * @brief 绘制所有爆炸效果
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_draw_explosions(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有爆炸效果 */
    for (i = 0; i < AIRPLANE_MAX_EXPLOSIONS; i++) {
        /* 只绘制激活的爆炸效果 */
        if (game->explosions[i].active) {
            /* 计算当前爆炸半径（随帧数增大） */
            int radius = game->explosions[i].size * game->explosions[i].frame / game->explosions[i].max_frames;
            
            /* 绘制爆炸主体（填充圆） */
            fb_draw_circle_fill(game->fb, game->explosions[i].x, game->explosions[i].y, 
                                radius, COLOR_EXPLOSION);
            
            /* 绘制爆炸外圈（空心圆） */
            fb_draw_circle(game->fb, game->explosions[i].x, game->explosions[i].y, 
                           radius + 2, 0xFFFFFF00);
        }
    }
}

/**
 * @brief 绘制所有道具
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_draw_powerups(AirplaneGame *game)
{
    /* 循环变量 */
    int i;
    
    /* 遍历所有道具 */
    for (i = 0; i < AIRPLANE_MAX_POWERUPS; i++) {
        /* 只绘制激活的道具 */
        if (game->powerups[i].active) {
            /* 获取道具颜色 */
            unsigned int color = get_powerup_color(game->powerups[i].type);
            
            /* 绘制道具主体（正方形） */
            fb_draw_rect_fill(game->fb, game->powerups[i].x - 10, game->powerups[i].y - 10, 20, 20, color);
            
            /* 绘制道具边框 */
            fb_draw_rect(game->fb, game->powerups[i].x - 10, game->powerups[i].y - 10, 20, 20, 0xFFFFFFFF);
        }
    }
}

/**
 * @brief 绘制 HUD 界面
 * 
 * 绘制分数、生命值、武器等级、护盾等信息。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_draw_hud(AirplaneGame *game)
{
    /* 文本缓冲区 */
    char text[64];
    
    /* 绘制分数、关卡、生命信息 */
    snprintf(text, sizeof(text), "Score: %d  Level: %d  Lives: %d", game->score, game->level, game->lives);
    fb_draw_string(game->fb, 10, 10, text, COLOR_TEXT);
    
    /* 绘制生命值条 */
    int hp_bar_width = 100 * game->player.hp / game->player.max_hp;
    fb_draw_rect_fill(game->fb, 10, 30, 100, 10, 0xFF333333);  /* 背景 */
    fb_draw_rect_fill(game->fb, 10, 30, hp_bar_width, 10, 0xFF00FF00);  /* 当前血量 */
    fb_draw_string(game->fb, 120, 28, "HP", COLOR_TEXT);
    
    /* 如果武器等级大于1，显示武器等级 */
    if (game->player.weapon_level > 1) {
        snprintf(text, sizeof(text), "Weapon Lv%d", game->player.weapon_level);
        fb_draw_string(game->fb, 10, 50, text, COLOR_ACCENT);
    }
    
    /* 如果有护盾，显示护盾数 */
    if (game->player.shield > 0) {
        snprintf(text, sizeof(text), "Shield: %d", game->player.shield);
        fb_draw_string(game->fb, 10, 70, text, COLOR_POWERUP_SHIELD);
    }
    
    /* 如果有炸弹，显示炸弹按钮 */
    if (game->player.bomb_count > 0) {
        fb_draw_button(game->fb, 10, SCREEN_HEIGHT - 40, 70, 30, "BOMB", COLOR_POWERUP_BOMB, COLOR_ACCENT);
        snprintf(text, sizeof(text), "x%d", game->player.bomb_count);
        fb_draw_string(game->fb, 85, SCREEN_HEIGHT - 35, text, COLOR_TEXT);
    }
    
    /* 绘制状态文本 */
    fb_draw_string(game->fb, SCREEN_WIDTH - 150, 10, game->status_text, COLOR_ACCENT);
    
    /* 绘制返回按钮 */
    fb_draw_button(game->fb, SCREEN_WIDTH - 80, SCREEN_HEIGHT - 40, 70, 30, "Back", COLOR_ACCENT, 0xFFFF6B6B);
}

/**
 * @brief 渲染线程
 * 
 * 持续绘制游戏界面的线程函数。
 * 
 * @param arg 指向 AirplaneGame 结构体的指针（void* 类型）
 * @return 线程返回值（NULL）
 */
void* airplane_render_thread(void *arg)
{
    /* 将参数转换为 AirplaneGame 指针 */
    AirplaneGame *game = (AirplaneGame*)arg;
    
    /* 计算每帧时间（微秒） */
    int frame_time = 1000000 / game->fps;
    
    /* 主循环：持续渲染直到游戏停止 */
    while (game->running) {
        /* 只在特定状态下绘制 */
        if (game->state == AIRPLANE_STATE_PLAYING || 
            game->state == AIRPLANE_STATE_PAUSED ||
            game->state == AIRPLANE_STATE_OVER) {
            /* 加锁保护共享数据 */
            pthread_mutex_lock(&game->mutex);
            
            /* 绘制游戏画面 */
            airplane_draw(game);
            
            /* 解锁 */
            pthread_mutex_unlock(&game->mutex);
        }
        
        /* 休眠一帧时间 */
        usleep(frame_time);
    }
    
    return NULL;
}

/**
 * @brief 游戏逻辑线程
 * 
 * 处理游戏逻辑更新的线程函数，包括敌机生成、移动、碰撞检测等。
 * 
 * @param arg 指向 AirplaneGame 结构体的指针（void* 类型）
 * @return 线程返回值（NULL）
 */
void* airplane_logic_thread(void *arg)
{
    /* 将参数转换为 AirplaneGame 指针 */
    AirplaneGame *game = (AirplaneGame*)arg;
    
    /* 计算每帧时间（微秒） */
    int frame_time = 1000000 / game->fps;
    
    /* 主循环：持续更新直到游戏停止 */
    while (game->running) {
        /* 只在游戏进行中更新逻辑 */
        if (game->state == AIRPLANE_STATE_PLAYING) {
            /* 加锁保护共享数据 */
            pthread_mutex_lock(&game->mutex);
            
            /* 增加敌机生成计时器 */
            game->enemy_spawn_timer++;
            
            /* 计算敌机生成间隔（随关卡加快） */
            int spawn_interval = 30 / game->level;
            if (spawn_interval < 5) spawn_interval = 5;
            
            /* 如果达到生成间隔且没有 Boss，生成新敌机 */
            if (!game->boss_active && game->enemy_spawn_timer >= spawn_interval) {
                airplane_spawn_enemy(game);
                game->enemy_spawn_timer = 0;
            }
            
            /* 增加道具生成计时器 */
            game->powerup_spawn_timer++;
            
            /* 每 400 帧尝试生成道具 */
            if (game->powerup_spawn_timer >= 400) {
                /* 15% 概率生成道具 */
                if (rand() % 100 < 15) {
                    airplane_spawn_powerup(game, rand() % (SCREEN_WIDTH - 60) + 30, -20);
                }
                game->powerup_spawn_timer = 0;
            }
            
            /* 检查是否应该生成 Boss */
            /* 击杀数达到关卡要求且没有 Boss 时生成 */
            if (game->enemies_killed >= AIRPLANE_BOSS_INTERVAL * game->level && !game->boss_active) {
                airplane_spawn_boss(game);
            }
            
            /* 更新游戏元素 */
            airplane_update_bullets(game);      /* 更新子弹位置 */
            airplane_update_enemies(game);      /* 更新敌机状态 */
            airplane_update_powerups(game);     /* 更新道具状态 */
            airplane_check_collision(game);     /* 检测碰撞 */
            airplane_update_explosions(game);   /* 更新爆炸效果 */
            
            /* 解锁 */
            pthread_mutex_unlock(&game->mutex);
        }
        
        /* 休眠一帧时间 */
        usleep(frame_time);
    }
    
    return NULL;
}

/**
 * @brief 音乐播放线程
 * 
 * 管理背景音乐播放的线程函数（目前为占位实现）。
 * 
 * @param arg 指向 AirplaneGame 结构体的指针（void* 类型）
 * @return 线程返回值（NULL）
 */
void* airplane_music_thread(void *arg)
{
    /* 将参数转换为 AirplaneGame 指针 */
    AirplaneGame *game = (AirplaneGame*)arg;
    
    /* 主循环：持续运行直到游戏停止 */
    while (game->running) {
        /* 休眠 1 秒 */
        usleep(1000000);
    }
    
    return NULL;
}

/**
 * @brief 启动游戏线程
 * 
 * 创建渲染线程、逻辑线程和音乐播放线程。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int airplane_start_threads(AirplaneGame *game)
{
    /* 设置运行标志 */
    game->running = TRUE;
    
    /* 创建渲染线程 */
    if (pthread_create(&game->render_thread, NULL, airplane_render_thread, game) != 0) {
        printf("Failed to create airplane render thread\n");
        game->running = FALSE;
        return FAILURE;
    }
    
    /* 创建逻辑线程 */
    if (pthread_create(&game->logic_thread, NULL, airplane_logic_thread, game) != 0) {
        printf("Failed to create airplane logic thread\n");
        game->running = FALSE;
        pthread_join(game->render_thread, NULL);
        return FAILURE;
    }
    
    /* 创建音乐线程 */
    if (pthread_create(&game->music_thread, NULL, airplane_music_thread, game) != 0) {
        printf("Failed to create airplane music thread\n");
        game->running = FALSE;
        pthread_join(game->render_thread, NULL);
        pthread_join(game->logic_thread, NULL);
        return FAILURE;
    }
    
    printf("Airplane threads started\n");
    return SUCCESS;
}

/**
 * @brief 停止游戏线程
 * 
 * 等待所有游戏线程结束。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_stop_threads(AirplaneGame *game)
{
    /* 如果游戏正在运行 */
    if (game->running) {
        /* 设置运行标志为 FALSE，通知线程退出 */
        game->running = FALSE;
        
        /* 等待渲染线程结束 */
        pthread_join(game->render_thread, NULL);
        
        /* 等待逻辑线程结束 */
        pthread_join(game->logic_thread, NULL);
        
        /* 等待音乐线程结束 */
        pthread_join(game->music_thread, NULL);
        
        printf("Airplane threads stopped\n");
    }
}

/**
 * @brief 进入下一关
 * 
 * 清除所有敌机，增加关卡，恢复玩家生命值。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @return 成功返回 SUCCESS，已达最高关卡返回 FAILURE
 */
int airplane_next_level(AirplaneGame *game)
{
    /* 检查是否还有更高关卡 */
    if (game->level < AIRPLANE_MAX_LEVEL) {
        /* 增加关卡 */
        game->level++;
        
        /* 设置状态为升级中 */
        game->state = AIRPLANE_STATE_LEVELUP;
        
        /* 更新状态文本 */
        snprintf(game->status_text, sizeof(game->status_text), "Level %d!", game->level);
        
        /* 打印调试信息 */
        printf("Level up! Now at level %d\n", game->level);
        
        /* 循环变量 */
        int i;
        
        /* 清除所有敌机 */
        for (i = 0; i < AIRPLANE_MAX_ENEMIES; i++) {
            game->enemies[i].active = 0;
        }
        
        /* 重置 Boss 状态 */
        game->boss_active = 0;
        
        /* 重置击杀计数 */
        game->enemies_killed = 0;
        
        /* 恢复玩家生命值 */
        game->player.hp = game->player.max_hp;
        
        /* 恢复游戏进行状态 */
        game->state = AIRPLANE_STATE_PLAYING;
        
        return SUCCESS;
    }
    
    return FAILURE;
}

/**
 * @brief 游戏结束
 * 
 * 设置游戏状态为结束，更新最高分。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @return 成功返回 SUCCESS
 */
int airplane_game_over(AirplaneGame *game)
{
    /* 设置游戏状态为结束 */
    game->state = AIRPLANE_STATE_OVER;
    
    /* 更新最高分 */
    if (game->score > game->high_score) {
        game->high_score = game->score;
    }
    
    return SUCCESS;
}

/**
 * @brief 处理触摸事件
 * 
 * 根据触摸位置处理相应的游戏操作。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 * @param x 触摸点 X 坐标
 * @param y 触摸点 Y 坐标
 * @param pressed 是否按下
 * @param released 是否释放
 * @return 返回 1 表示事件已处理，-1 表示返回主菜单，0 表示未处理
 */
int airplane_handle_touch(AirplaneGame *game, int x, int y, int pressed, int released)
{
    /* 只在释放时处理触摸事件 */
    if (released) {
        /* 游戏结束状态的处理 */
        if (game->state == AIRPLANE_STATE_OVER) {
            /* 按钮区域 Y 坐标 */
            int btn_y = SCREEN_HEIGHT / 2 + 50;
            
            /* 检查是否在按钮区域内 */
            if (y >= btn_y && y <= btn_y + 40) {
                /* 检查是否点击了重新开始按钮 */
                if (x >= SCREEN_WIDTH / 2 - 130 && x <= SCREEN_WIDTH / 2 - 10) {
                    /* 更新最高分 */
                    if (game->score > game->high_score) {
                        game->high_score = game->score;
                    }
                    
                    /* 重置游戏 */
                    airplane_reset(game);
                    return 1;
                }
                
                /* 检查是否点击了退出按钮 */
                if (x >= SCREEN_WIDTH / 2 + 10 && x <= SCREEN_WIDTH / 2 + 130) {
                    return -1;  /* 返回主菜单 */
                }
            }
            
            return 0;
        }
        
        /* 检查是否点击了返回按钮 */
        if (y >= SCREEN_HEIGHT - 40 && x >= SCREEN_WIDTH - 80) {
            return -1;  /* 返回主菜单 */
        }
        
        /* 检查是否点击了炸弹按钮 */
        if (y >= SCREEN_HEIGHT - 40 && x >= 10 && x <= 80) {
            /* 如果有炸弹，使用炸弹 */
            if (game->player.bomb_count > 0) {
                airplane_use_bomb(game);
                return 1;
            }
        }
    }
    
    return 0;
}

/**
 * @brief 使用炸弹
 * 
 * 消耗一颗炸弹，清除屏幕上所有普通敌机和敌机子弹。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_use_bomb(AirplaneGame *game)
{
    /* 检查是否有炸弹 */
    if (game->player.bomb_count <= 0) return;
    
    /* 消耗一颗炸弹 */
    game->player.bomb_count--;
    
    /* 循环变量 */
    int i;
    
    /* 清除所有普通敌机（不包括 Boss） */
    for (i = 0; i < AIRPLANE_MAX_ENEMIES; i++) {
        if (game->enemies[i].active && game->enemies[i].type != ENEMY_TYPE_BOSS) {
            /* 创建爆炸效果 */
            airplane_create_explosion(game, game->enemies[i].x, game->enemies[i].y, 25);
            
            /* 增加得分 */
            game->score += game->enemies[i].score_value;
            
            /* 停用敌机 */
            game->enemies[i].active = 0;
        }
    }
    
    /* 清除所有敌机子弹 */
    for (i = 0; i < AIRPLANE_MAX_BULLETS; i++) {
        if (game->bullets[i].active && !game->bullets[i].is_player) {
            game->bullets[i].active = 0;
        }
    }
    
    /* 更新状态文本 */
    snprintf(game->status_text, sizeof(game->status_text), "BOMB!");
}

/**
 * @brief 更新玩家状态
 * 
 * 更新玩家的护盾计时器等状态。
 * 
 * @param game 指向 AirplaneGame 结构体的指针
 */
void airplane_update_player(AirplaneGame *game)
{
    /* 检查玩家是否有护盾 */
    if (game->player.shield > 0) {
        /* 减少护盾计时器 */
        game->player.shield_timer--;
        
        /* 如果计时器归零，移除护盾 */
        if (game->player.shield_timer <= 0) {
            game->player.shield = 0;
        }
    }
}
