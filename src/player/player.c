/**
 * @file player.c
 * @brief 媒体播放器模块实现
 * 
 * 本文件实现了基于 mplayer 的媒体播放器功能，包括：
 * - 音频文件和视频文件的播放控制
 * - 播放列表管理（加载、切换、循环播放）
 * - 通过管道与 mplayer 进程通信
 * - 播放状态监控线程
 * - 音量控制、进度控制等功能
 * 
 * 技术要点：
 * - 使用 fork() 创建子进程运行 mplayer
 * - 使用 pipe() 创建管道进行进程间通信（IPC）
 * - 使用 select() 实现非阻塞 I/O 读取 mplayer 输出
 * - 使用 pthread 创建监控线程检测播放状态
 */

#include "player.h"      /* 媒体播放器头文件，包含数据结构定义和函数声明 */
#include "ui.h"          /* 用户界面头文件，包含界面绘制相关定义 */
#include "common.h"      /* 公共头文件，包含通用宏定义和数据类型 */
#include <fcntl.h>       /* 文件控制头文件，提供 fcntl() 函数用于设置非阻塞模式 */
#include <sys/select.h>  /* select() 系统调用头文件，用于多路复用 I/O */

/**
 * @brief 判断文件是否为音乐文件
 * 
 * 通过检查文件扩展名来判断文件是否为支持的音乐格式。
 * 支持的音乐格式包括：mp3、wav、wma、ogg、fla、aac
 * 
 * @param filename 文件名（包含扩展名）
 * @return 1 表示是音乐文件，0 表示不是音乐文件
 */
static int is_music_file(const char *filename)
{
    /* 获取文件名长度 */
    int len = strlen(filename);
    
    /* 如果文件名长度小于4，不可能包含有效的扩展名，直接返回0 */
    if (len < 4) return 0;
    
    /* 计算扩展名起始位置（文件名末尾往前4个字符） */
    const char *ext = filename + len - 4;
    
    /* 检查扩展名是否为支持的音乐格式（大小写不敏感） */
    /* mp3 格式 - MPEG Audio Layer 3，最常用的音频格式 */
    /* wav 格式 - 波形音频文件，无损音质 */
    /* wma 格式 - Windows Media Audio，微软音频格式 */
    /* ogg 格式 - Ogg Vorbis，开源音频格式 */
    /* fla 格式 - FLAC 无损音频格式 */
    /* aac 格式 - Advanced Audio Coding，高级音频编码 */
    return (strcmp(ext, ".mp3") == 0 || strcmp(ext, ".MP3") == 0 ||
            strcmp(ext, ".wav") == 0 || strcmp(ext, ".WAV") == 0 ||
            strcmp(ext, ".wma") == 0 || strcmp(ext, ".WMA") == 0 ||
            strcmp(ext, ".ogg") == 0 || strcmp(ext, ".OGG") == 0 ||
            strcmp(ext, ".fla") == 0 || strcmp(ext, ".FLA") == 0 ||
            strcmp(ext, ".aac") == 0 || strcmp(ext, ".AAC") == 0);
}

/**
 * @brief 判断文件是否为视频文件
 * 
 * 通过检查文件扩展名来判断文件是否为支持的视频格式。
 * 支持的视频格式包括：mp4、avi、mkv、mov、flv、wmv、3gp
 * 
 * @param filename 文件名（包含扩展名）
 * @return 1 表示是视频文件，0 表示不是视频文件
 */
static int is_video_file(const char *filename)
{
    /* 获取文件名长度 */
    int len = strlen(filename);
    
    /* 如果文件名长度小于4，不可能包含有效的扩展名，直接返回0 */
    if (len < 4) return 0;
    
    /* 计算扩展名起始位置（文件名末尾往前4个字符） */
    const char *ext = filename + len - 4;
    
    /* 检查扩展名是否为支持的视频格式（大小写不敏感） */
    /* mp4 格式 - MPEG-4，最常用的视频格式 */
    /* avi 格式 - Audio Video Interleave，传统视频格式 */
    /* mkv 格式 - Matroska Video，开源容器格式 */
    /* mov 格式 - QuickTime 电影格式 */
    /* flv 格式 - Flash Video，网络视频格式 */
    /* wmv 格式 - Windows Media Video，微软视频格式 */
    /* 3gp 格式 - 3GPP 多媒体格式，移动设备常用 */
    return (strcmp(ext, ".mp4") == 0 || strcmp(ext, ".MP4") == 0 ||
            strcmp(ext, ".avi") == 0 || strcmp(ext, ".AVI") == 0 ||
            strcmp(ext, ".mkv") == 0 || strcmp(ext, ".MKV") == 0 ||
            strcmp(ext, ".mov") == 0 || strcmp(ext, ".MOV") == 0 ||
            strcmp(ext, ".flv") == 0 || strcmp(ext, ".FLV") == 0 ||
            strcmp(ext, ".wmv") == 0 || strcmp(ext, ".WMV") == 0 ||
            strcmp(ext, ".3gp") == 0 || strcmp(ext, ".3GP") == 0);
}

/**
 * @brief 从文件路径中提取不带扩展名的文件名
 * 
 * 从完整的文件路径中提取纯文件名（不含目录路径和扩展名），
 * 用于在播放器界面显示媒体标题。
 * 
 * @param filepath 完整的文件路径
 * @param title 输出参数，存储提取的文件名
 * @param max_len title 缓冲区的最大长度
 */
static void get_filename_without_ext(const char *filepath, char *title, int max_len)
{
    /* 查找最后一个路径分隔符 '/'，获取文件名起始位置 */
    const char *start = strrchr(filepath, '/');
    
    /* 如果没有找到路径分隔符，说明 filepath 本身就是文件名 */
    if (start == NULL) {
        /* 直接从 filepath 开头开始 */
        start = filepath;
    } else {
        /* 找到了路径分隔符，文件名从分隔符后一个字符开始 */
        start++;
    }
    
    /* 将文件名复制到 title 缓冲区，最多复制 max_len - 1 个字符 */
    strncpy(title, start, max_len - 1);
    
    /* 确保字符串以 null 结尾 */
    title[max_len - 1] = '\0';
    
    /* 查找文件名中的最后一个点号 '.'，用于去除扩展名 */
    char *dot = strrchr(title, '.');
    
    /* 如果找到点号，将其替换为字符串结束符，从而去除扩展名 */
    if (dot != NULL) {
        *dot = '\0';
    }
}

/**
 * @brief 初始化媒体播放器
 * 
 * 初始化 MediaPlayer 结构体的所有成员变量，
 * 创建播放列表链表，设置默认播放参数。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_init(MediaPlayer *player)
{
    /* 将整个 MediaPlayer 结构体清零，确保所有成员初始化为 0 或 NULL */
    memset(player, 0, sizeof(MediaPlayer));
    
    /* 创建播放列表链表（带头节点的双向循环链表） */
    player->playlist = list_create();
    
    /* 如果链表创建失败，返回失败状态 */
    if (player->playlist == NULL) {
        return FAILURE;
    }
    
    /* 设置初始状态为空闲状态 */
    player->state = PLAYER_STATE_IDLE;
    
    /* 设置默认播放模式为顺序播放 */
    player->mode = PLAY_MODE_SEQUENCE;
    
    /* 设置默认音量为 50% */
    player->volume = 50;
    
    /* 设置默认不静音 */
    player->mute = FALSE;
    
    /* 初始化播放进度为 0 */
    player->progress = 0;
    
    /* 初始化当前播放时间为 0 */
    player->current_time = 0;
    
    /* 初始化总时长为 0 */
    player->total_time = 0;
    
    /* 初始化 mplayer 进程 ID 为 -1，表示没有运行中的进程 */
    player->mplayer_pid = -1;
    
    /* 设置运行标志为 TRUE，表示播放器处于活动状态 */
    player->running = TRUE;
    
    /* 初始化标准输入管道的读写端为 -1 */
    player->pipe_stdin[0] = -1;   /* 读端 */
    player->pipe_stdin[1] = -1;   /* 写端 */
    
    /* 初始化标准输出管道的读写端为 -1 */
    player->pipe_stdout[0] = -1;  /* 读端 */
    player->pipe_stdout[1] = -1;  /* 写端 */
    
    /* 返回成功状态 */
    return SUCCESS;
}

/**
 * @brief 销毁媒体播放器
 * 
 * 停止播放，释放播放列表链表占用的内存资源。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 */
void player_destroy(MediaPlayer *player)
{
    /* 设置运行标志为 FALSE，通知监控线程退出 */
    player->running = FALSE;
    
    /* 停止当前播放，终止 mplayer 进程 */
    player_stop(player);
    
    /* 如果播放列表存在，销毁链表并释放内存 */
    if (player->playlist != NULL) {
        /* list_destroy 会调用 free 函数释放每个节点的数据 */
        list_destroy(player->playlist);
    }
}

/**
 * @brief 从指定目录加载播放列表
 * 
 * 遍历指定目录，根据媒体类型筛选文件，
 * 将符合条件的媒体文件添加到播放列表中。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @param dir 要扫描的目录路径
 * @param type 媒体类型（MUSIC 或 VIDEO）
 * @return 加载的媒体文件数量
 */
int player_load_playlist(MediaPlayer *player, const char *dir, MediaType type)
{
    /* 目录流指针 */
    DIR *dp;
    
    /* 目录项结构体指针 */
    struct dirent *entry;
    
    /* 计数器，记录加载的媒体文件数量 */
    int count = 0;
    
    /* 打开指定目录 */
    dp = opendir(dir);
    
    /* 如果打开目录失败，打印错误信息并返回 0 */
    if (dp == NULL) {
        perror("opendir");
        return 0;
    }
    
    /* 清空现有播放列表，释放所有节点和数据 */
    list_clear(player->playlist, free);
    
    /* 遍历目录中的每个条目 */
    while ((entry = readdir(dp)) != NULL) {
        /* 标记文件是否为有效的媒体文件 */
        int valid = 0;
        
        /* 根据媒体类型检查文件扩展名 */
        if (type == MEDIA_TYPE_MUSIC) {
            /* 音乐类型：检查是否为音乐文件 */
            valid = is_music_file(entry->d_name);
        } else if (type == MEDIA_TYPE_VIDEO) {
            /* 视频类型：检查是否为视频文件 */
            valid = is_video_file(entry->d_name);
        }
        
        /* 如果是有效的媒体文件，添加到播放列表 */
        if (valid) {
            /* 分配 MediaInfo 结构体内存 */
            MediaInfo *info = (MediaInfo*)malloc(sizeof(MediaInfo));
            
            /* 如果内存分配失败，跳过此文件 */
            if (info == NULL) continue;
            
            /* 构建完整的文件路径：目录路径 + "/" + 文件名 */
            int ret = snprintf(info->filepath, sizeof(info->filepath), "%s/%s", dir, entry->d_name);
            
            /* 如果路径过长导致截断，释放内存并跳过 */
            if (ret < 0 || ret >= (int)sizeof(info->filepath)) {
                free(info);
                continue;
            }
            
            /* 提取不带扩展名的文件名作为标题 */
            get_filename_without_ext(entry->d_name, info->title, sizeof(info->title));
            
            /* 设置媒体类型 */
            info->type = type;
            
            /* 初始化时长为 0（尚未获取） */
            info->duration = 0;
            
            /* 设置加载标志为 0（尚未加载详细信息） */
            info->loaded = 0;
            
            /* 将媒体信息插入到播放列表尾部 */
            list_insert_tail(player->playlist, info);
            
            /* 增加计数器 */
            count++;
        }
    }
    
    /* 关闭目录流 */
    closedir(dp);
    
    /* 如果加载了媒体文件，设置当前播放项为第一个 */
    if (count > 0) {
        player->current = list_get_first(player->playlist);
    } else {
        /* 如果没有加载任何文件，当前播放项设为 NULL */
        player->current = NULL;
    }
    
    /* 打印加载结果 */
    printf("Loaded %d media files from %s\n", count, dir);
    
    /* 返回加载的文件数量 */
    return count;
}

/**
 * @brief 启动 mplayer 进程播放媒体
 * 
 * 使用 fork() 创建子进程，在子进程中执行 mplayer 程序。
 * 通过管道实现父进程与 mplayer 进程之间的通信。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @param info 指向要播放的媒体信息结构体
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
static int start_mplayer(MediaPlayer *player, MediaInfo *info)
{
    /* 标准输入管道：父进程写入命令，子进程读取 */
    int stdin_pipe[2];
    
    /* 标准输出管道：子进程写入输出，父进程读取 */
    int stdout_pipe[2];
    
    /* 创建两个管道，用于进程间通信 */
    if (pipe(stdin_pipe) < 0 || pipe(stdout_pipe) < 0) {
        /* 管道创建失败，打印错误信息 */
        perror("pipe");
        return FAILURE;
    }
    
    /* 创建子进程 */
    player->mplayer_pid = fork();
    
    /* fork 失败处理 */
    if (player->mplayer_pid < 0) {
        perror("fork");
        /* 关闭已创建的管道 */
        close(stdin_pipe[0]);
        close(stdin_pipe[1]);
        close(stdout_pipe[0]);
        close(stdout_pipe[1]);
        return FAILURE;
    }
    
    /* 子进程代码块 */
    if (player->mplayer_pid == 0) {
        /* 关闭管道不需要的端 */
        /* stdin_pipe[1] 是写端，子进程只需要读取，所以关闭 */
        close(stdin_pipe[1]);
        /* stdout_pipe[0] 是读端，子进程只需要写入，所以关闭 */
        close(stdout_pipe[0]);
        
        /* 将管道的读端重定向到标准输入 */
        /* 这样 mplayer 从管道读取父进程发送的命令 */
        dup2(stdin_pipe[0], STDIN_FILENO);
        
        /* 将管道的写端重定向到标准输出 */
        /* 这样 mplayer 的输出会发送到父进程 */
        dup2(stdout_pipe[1], STDOUT_FILENO);
        
        /* 关闭原始的管道文件描述符（已被 dup2 复制） */
        close(stdin_pipe[0]);
        close(stdout_pipe[1]);
        
        /* 准备音量参数 */
        char vol_arg[32];
        snprintf(vol_arg, sizeof(vol_arg), "-volume");
        
        /* 准备音量值参数 */
        char vol_val[32];
        snprintf(vol_val, sizeof(vol_val), "%d", player->volume);
        
        /* 根据媒体类型选择不同的 mplayer 参数 */
        if (info->type == MEDIA_TYPE_VIDEO) {
            /* 视频文件的播放参数配置 */
#ifdef USE_SDL2
            /* SDL2 版本：使用 X11 视频输出 */
            /* -quiet: 安静模式，减少输出 */
            /* -slave: 从模式，接受命令输入 */
            /* -vo x11: 使用 X11 视频输出驱动 */
            /* -zoom: 允许缩放视频 */
            /* -x 800 -y 400: 设置视频窗口大小 */
            /* -ao alsa: 使用 ALSA 音频输出 */
            /* -softvol: 使用软件音量控制 */
            /* -autosync 30: 自动同步，容忍 30 帧延迟 */
            /* -framedrop: 允许丢帧以保持同步 */
            /* -cache 8192: 设置缓存大小为 8MB */
            /* -lavdopts: 视频解码器优化选项 */
            /* -nolirc: 禁用红外遥控 */
            /* -nomouseinput: 禁用鼠标输入 */
            execlp("mplayer", "mplayer", "-quiet", "-slave",
                   "-vo", "x11", "-zoom", "-x", "800", "-y", "400",
                   "-ao", "alsa", "-softvol",
                   "-autosync", "30", "-framedrop", "-cache", "8192",
                   "-lavdopts", "lowres=1:fast:skiploopfilter=all",
                   "-nolirc", "-nomouseinput",
                   vol_arg, vol_val, info->filepath, NULL);
#else
            /* 帧缓冲区版本：使用 fbdev 视频输出 */
            /* -vo fbdev: 使用帧缓冲区设备输出 */
            /* -x 800 -y 480: 设置全屏显示大小 */
            execlp("mplayer", "mplayer", "-quiet", "-slave",
                   "-vo", "fbdev", "-zoom", "-x", "800", "-y", "480",
                   "-ao", "alsa", "-softvol",
                   "-autosync", "30", "-framedrop", "-cache", "8192",
                   vol_arg, vol_val, info->filepath, NULL);
#endif
        } else {
            /* 音频文件的播放参数配置 */
            /* 音频文件不需要视频输出参数 */
            /* -cache 4096: 音频缓存设为 4MB */
            execlp("mplayer", "mplayer", "-quiet", "-slave",
                   "-ao", "alsa", "-softvol",
                   "-autosync", "30", "-cache", "4096",
                   vol_arg, vol_val, info->filepath, NULL);
        }
        
        /* 如果 execlp 返回，说明执行失败 */
        perror("execlp mplayer");
        
        /* 子进程退出 */
        exit(EXIT_FAILURE);
    }
    
    /* 父进程代码块 */
    
    /* 关闭管道不需要的端 */
    /* stdin_pipe[0] 是读端，父进程只需要写入，所以关闭 */
    close(stdin_pipe[0]);
    /* stdout_pipe[1] 是写端，父进程只需要读取，所以关闭 */
    close(stdout_pipe[1]);
    
    /* 保存管道文件描述符到播放器结构体 */
    /* stdin_pipe[1] 用于向 mplayer 发送命令 */
    player->pipe_stdin[1] = stdin_pipe[1];
    /* stdout_pipe[0] 用于读取 mplayer 的输出 */
    player->pipe_stdout[0] = stdout_pipe[0];
    
    /* 返回成功状态 */
    return SUCCESS;
}

/**
 * @brief 停止 mplayer 进程
 * 
 * 向 mplayer 发送退出命令或发送终止信号，
 * 确保进程完全退出，并关闭管道。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 */
static void stop_mplayer_process(MediaPlayer *player)
{
    /* 检查是否有运行中的 mplayer 进程 */
    if (player->mplayer_pid > 0) {
        /* 如果管道写端有效且不在暂停状态，发送 quit 命令 */
        /* 注意：在暂停状态下发送 quit 命令可能无效，需要直接发送信号 */
        if (player->pipe_stdin[1] >= 0 && player->state != PLAYER_STATE_PAUSED) {
            /* 向 mplayer 发送 quit 命令，请求正常退出 */
            write(player->pipe_stdin[1], "quit\n", 5);
            
            /* 等待 200 毫秒，给 mplayer 时间正常退出 */
            usleep(200000);
        }
        
        /* 进程状态变量 */
        int status;
        
        /* 非阻塞方式检查子进程是否已退出 */
        /* WNOHANG: 如果子进程未退出，立即返回 0 */
        pid_t result = waitpid(player->mplayer_pid, &status, WNOHANG);
        
        /* 如果子进程还未退出 */
        if (result != player->mplayer_pid) {
            /* 发送 SIGTERM 信号，请求进程终止 */
            kill(player->mplayer_pid, SIGTERM);
            
            /* 等待 200 毫秒 */
            usleep(200000);
            
            /* 再次检查进程状态 */
            result = waitpid(player->mplayer_pid, &status, WNOHANG);
            
            /* 如果进程仍然没有退出 */
            if (result != player->mplayer_pid) {
                /* 发送 SIGKILL 信号，强制终止进程 */
                kill(player->mplayer_pid, SIGKILL);
                
                /* 阻塞等待进程完全退出 */
                waitpid(player->mplayer_pid, &status, 0);
            }
        }
        
        /* 重置进程 ID 为 -1，表示没有运行中的进程 */
        player->mplayer_pid = -1;
    }
    
    /* 关闭标准输入管道的写端 */
    if (player->pipe_stdin[1] >= 0) {
        close(player->pipe_stdin[1]);
        player->pipe_stdin[1] = -1;
    }
    
    /* 关闭标准输出管道的读端 */
    if (player->pipe_stdout[0] >= 0) {
        close(player->pipe_stdout[0]);
        player->pipe_stdout[0] = -1;
    }
}

/**
 * @brief 开始或恢复播放
 * 
 * 如果当前处于暂停状态，则恢复播放；
 * 如果当前处于停止或空闲状态，则启动新的播放。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_play(MediaPlayer *player)
{
    /* 检查是否有选中的媒体文件 */
    if (player->current == NULL) {
        printf("No media selected\n");
        return FAILURE;
    }
    
    /* 如果当前处于暂停状态，发送 pause 命令恢复播放 */
    /* mplayer 的 pause 命令是切换命令：暂停时恢复，播放时暂停 */
    if (player->state == PLAYER_STATE_PAUSED) {
        /* 向 mplayer 发送 pause 命令 */
        player_send_cmd(player, "pause\n");
        
        /* 更新状态为播放中 */
        player->state = PLAYER_STATE_PLAYING;
        
        return SUCCESS;
    }
    
    /* 如果已经在播放中，直接返回成功 */
    if (player->state == PLAYER_STATE_PLAYING) {
        return SUCCESS;
    }
    
    /* 停止任何正在运行的 mplayer 进程 */
    stop_mplayer_process(player);
    
    /* 获取当前媒体信息 */
    MediaInfo *info = (MediaInfo*)player->current->data;
    
    /* 打印调试信息 */
    printf("Starting mplayer for: %s\n", info->filepath);
    
    /* 启动 mplayer 进程播放当前媒体 */
    if (start_mplayer(player, info) != SUCCESS) {
        printf("Failed to start mplayer\n");
        return FAILURE;
    }
    
    /* 更新播放状态为播放中 */
    player->state = PLAYER_STATE_PLAYING;
    
    /* 重置播放进度 */
    player->progress = 0;
    
    /* 重置当前播放时间 */
    player->current_time = 0;
    
    /* 重置总时长 */
    player->total_time = 0;
    
    /* 设置管道读端为非阻塞模式 */
    /* 这样读取 mplayer 输出时不会阻塞 */
    fcntl(player->pipe_stdout[0], F_SETFL, O_NONBLOCK);
    
    /* 创建监控线程，用于检测 mplayer 进程状态和播放进度 */
    pthread_create(&player->monitor_thread, NULL, player_monitor_thread, player);
    
    /* 分离线程，使其结束后自动释放资源 */
    pthread_detach(player->monitor_thread);
    
    /* 打印当前播放的媒体标题 */
    printf("Now playing: %s\n", info->title);
    
    return SUCCESS;
}

/**
 * @brief 暂停播放
 * 
 * 向 mplayer 发送暂停命令，将播放状态切换为暂停。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_pause(MediaPlayer *player)
{
    /* 只有在播放状态下才能暂停 */
    if (player->state != PLAYER_STATE_PLAYING) {
        return FAILURE;
    }
    
    /* 向 mplayer 发送 pause 命令 */
    player_send_cmd(player, "pause\n");
    
    /* 更新状态为暂停 */
    player->state = PLAYER_STATE_PAUSED;
    
    return SUCCESS;
}

/**
 * @brief 停止播放
 * 
 * 终止 mplayer 进程，将播放状态切换为停止。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_stop(MediaPlayer *player)
{
    /* 如果已经是空闲状态，无需操作 */
    if (player->state == PLAYER_STATE_IDLE) {
        return SUCCESS;
    }
    
    /* 停止 mplayer 进程 */
    stop_mplayer_process(player);
    
    /* 更新状态为已停止 */
    player->state = PLAYER_STATE_STOPPED;
    
    /* 重置播放进度 */
    player->progress = 0;
    
    /* 重置当前播放时间 */
    player->current_time = 0;
    
    /* 打印调试信息 */
    printf("Playback stopped\n");
    
    return SUCCESS;
}

/**
 * @brief 播放下一个媒体
 * 
 * 根据播放模式切换到下一个媒体文件。
 * 支持顺序播放、随机播放、单曲循环等模式。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_next(MediaPlayer *player)
{
    /* 如果播放列表为空，无法切换 */
    if (player->playlist->count == 0) {
        return FAILURE;
    }
    
    /* 记录当前是否正在播放 */
    int was_playing = (player->state == PLAYER_STATE_PLAYING);
    
    /* 停止当前播放 */
    player_stop(player);
    
    /* 根据播放模式选择下一个媒体 */
    switch (player->mode) {
        case PLAY_MODE_RANDOM: {
            /* 随机播放模式：随机选择一个媒体 */
            /* 获取播放列表中的媒体总数 */
            int count = list_get_count(player->playlist);
            
            /* 生成随机索引 */
            int random_index = rand() % count;
            
            /* 循环变量 */
            int i;
            
            /* 从第一个节点开始遍历 */
            ListNode *node = list_get_first(player->playlist);
            
            /* 移动到随机索引位置 */
            for (i = 0; i < random_index && node != NULL; i++) {
                node = list_get_next(player->playlist, node);
            }
            
            /* 设置当前播放项 */
            player->current = node;
            break;
        }
        
        case PLAY_MODE_SINGLE:
            /* 单曲循环模式：保持当前媒体不变 */
            break;
            
        case PLAY_MODE_LOOP:
        case PLAY_MODE_SEQUENCE:
        default:
            /* 顺序播放/循环播放模式：切换到下一个媒体 */
            /* 获取下一个节点 */
            player->current = list_get_next(player->playlist, player->current);
            
            /* 如果到达列表末尾，循环回到第一个 */
            if (player->current == NULL) {
                player->current = list_get_first(player->playlist);
            }
            break;
    }
    
    /* 如果之前正在播放，自动开始播放新的媒体 */
    if (was_playing && player->current != NULL) {
        /* 等待 200 毫秒，确保前一个 mplayer 进程完全退出 */
        usleep(200000);
        
        /* 开始播放 */
        return player_play(player);
    }
    
    return SUCCESS;
}

/**
 * @brief 播放上一个媒体
 * 
 * 切换到播放列表中的上一个媒体文件。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_prev(MediaPlayer *player)
{
    /* 如果播放列表为空，无法切换 */
    if (player->playlist->count == 0) {
        return FAILURE;
    }
    
    /* 记录当前是否正在播放 */
    int was_playing = (player->state == PLAYER_STATE_PLAYING);
    
    /* 停止当前播放 */
    player_stop(player);
    
    /* 获取上一个节点 */
    player->current = list_get_prev(player->playlist, player->current);
    
    /* 如果到达列表开头，循环到最后一个 */
    if (player->current == NULL) {
        player->current = list_get_last(player->playlist);
    }
    
    /* 如果之前正在播放，自动开始播放新的媒体 */
    if (was_playing && player->current != NULL) {
        /* 等待 200 毫秒 */
        usleep(200000);
        
        /* 开始播放 */
        return player_play(player);
    }
    
    return SUCCESS;
}

/**
 * @brief 设置音量
 * 
 * 设置播放音量，并向 mplayer 发送音量命令。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @param vol 音量值（0-100）
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_set_volume(MediaPlayer *player, int vol)
{
    /* 限制音量在有效范围内 */
    if (vol < PLAYER_MIN_VOL) vol = PLAYER_MIN_VOL;
    if (vol > PLAYER_MAX_VOL) vol = PLAYER_MAX_VOL;
    
    /* 更新播放器音量值 */
    player->volume = vol;
    
    /* 构建音量命令字符串 */
    /* 格式：volume <value> 1 */
    /* 参数 1 表示绝对音量值，而不是相对变化 */
    char cmd[64];
    snprintf(cmd, sizeof(cmd), "volume %d 1\n", vol);
    
    /* 向 mplayer 发送音量命令 */
    return player_send_cmd(player, cmd);
}

/**
 * @brief 增加音量
 * 
 * 将音量增加 5%。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_volume_up(MediaPlayer *player)
{
    /* 音量增加 5 */
    return player_set_volume(player, player->volume + 5);
}

/**
 * @brief 降低音量
 * 
 * 将音量降低 5%。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_volume_down(MediaPlayer *player)
{
    /* 音量减少 5 */
    return player_set_volume(player, player->volume - 5);
}

/**
 * @brief 跳转到指定时间点
 * 
 * 向 mplayer 发送 seek 命令，跳转到相对或绝对时间点。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @param seconds 跳转的秒数（正数向后跳，负数向前跳）
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_seek(MediaPlayer *player, int seconds)
{
    /* 构建 seek 命令字符串 */
    char cmd[64];
    snprintf(cmd, sizeof(cmd), "seek %d\n", seconds);
    
    /* 向 mplayer 发送 seek 命令 */
    return player_send_cmd(player, cmd);
}

/**
 * @brief 设置播放模式
 * 
 * 设置播放器的播放模式（顺序、循环、单曲、随机）。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @param mode 播放模式
 * @return 成功返回 SUCCESS
 */
int player_set_mode(MediaPlayer *player, PlayMode mode)
{
    /* 更新播放模式 */
    player->mode = mode;
    
    return SUCCESS;
}

/**
 * @brief 向 mplayer 发送命令
 * 
 * 通过管道向 mplayer 进程发送控制命令。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @param cmd 命令字符串（以换行符结尾）
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_send_cmd(MediaPlayer *player, const char *cmd)
{
    /* 检查管道和进程是否有效 */
    if (player->pipe_stdin[1] < 0 || player->mplayer_pid <= 0) {
        return FAILURE;
    }
    
    /* 向管道写入命令 */
    ssize_t ret = write(player->pipe_stdin[1], cmd, strlen(cmd));
    
    /* 检查写入是否成功 */
    if (ret < 0) {
        perror("write to mplayer");
        return FAILURE;
    }
    
    return SUCCESS;
}

/**
 * @brief 获取当前播放项的索引
 * 
 * 遍历播放列表，找到当前播放项的位置。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 当前播放项的索引（从 0 开始），如果没有则返回 -1
 */
int player_get_current_index(MediaPlayer *player)
{
    /* 检查当前播放项和播放列表是否有效 */
    if (player->current == NULL || player->playlist->count == 0) {
        return -1;
    }
    
    /* 索引计数器 */
    int index = 0;
    
    /* 从第一个节点开始遍历 */
    ListNode *node = list_get_first(player->playlist);
    
    /* 遍历直到找到当前播放项或遍历完整个列表 */
    while (node != NULL && node != player->current) {
        node = list_get_next(player->playlist, node);
        index++;
    }
    
    /* 返回索引 */
    return index;
}

/**
 * @brief 跳转到指定索引的媒体
 * 
 * 停止当前播放，跳转到播放列表中指定位置的媒体并开始播放。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @param index 目标媒体的索引（从 0 开始）
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int player_jump_to_index(MediaPlayer *player, int index)
{
    /* 检查索引是否有效 */
    if (index < 0 || index >= player->playlist->count) {
        return FAILURE;
    }
    
    /* 停止当前播放 */
    player_stop(player);
    
    /* 从第一个节点开始遍历 */
    ListNode *node = list_get_first(player->playlist);
    
    /* 循环变量 */
    int i;
    
    /* 移动到指定索引位置 */
    for (i = 0; i < index && node != NULL; i++) {
        node = list_get_next(player->playlist, node);
    }
    
    /* 设置当前播放项 */
    player->current = node;
    
    /* 等待 200 毫秒，确保前一个 mplayer 进程完全退出 */
    usleep(200000);
    
    /* 开始播放 */
    return player_play(player);
}

/**
 * @brief 更新播放器界面显示
 * 
 * 绘制播放器的用户界面，包括标题、状态、进度条和控制按钮。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 */
void player_update_display(MediaPlayer *player)
{
    /* 检查帧缓冲区是否有效 */
    if (player->fb == NULL) return;
    
    /* 获取当前媒体信息 */
    MediaInfo *info = NULL;
    if (player->current != NULL) {
        info = (MediaInfo*)player->current->data;
    }
    
    /* 构建时间字符串（格式：分:秒） */
    char time_str[32];
    int min_cur = player->current_time / 60;  /* 计算分钟数 */
    int sec_cur = player->current_time % 60;  /* 计算秒数 */
    snprintf(time_str, sizeof(time_str), "%02d:%02d", min_cur, sec_cur);
    
    /* 构建状态字符串 */
    char status[128];
    snprintf(status, sizeof(status), "%s | %s | Vol:%d%%", 
             player_get_state_string(player), time_str, player->volume);
    
    /* 清屏，使用深蓝色背景 */
    fb_clear(player->fb, 0xFF1A1A2E);
    
    /* 绘制标题 */
    fb_draw_string_centered(player->fb, 20, "Media Player", 0xFFE94560);
    
    /* 绘制当前媒体标题 */
    if (info != NULL) {
        /* 显示媒体标题 */
        fb_draw_string_centered(player->fb, 100, info->title, 0xFFFFFFFF);
    } else {
        /* 没有加载媒体时显示提示 */
        fb_draw_string_centered(player->fb, 100, "No media loaded", 0xFF888888);
    }
    
    /* 绘制状态信息 */
    fb_draw_string_centered(player->fb, 140, status, 0xFFFFFFFF);
    
    /* 绘制进度条 */
    /* 参数：x, y, 宽度, 高度, 进度百分比, 背景色, 前景色 */
    fb_draw_progress_bar(player->fb, 80, 200, SCREEN_WIDTH - 160, 20, 
                         player->progress, 0xFF333333, 0xFFE94560);
    
    /* 构建播放模式字符串 */
    char mode_str[32];
    snprintf(mode_str, sizeof(mode_str), "Mode: %s", player_get_mode_string(player));
    
    /* 绘制播放模式 */
    fb_draw_string_centered(player->fb, 240, mode_str, 0xFFFFFFFF);
    
    /* 获取播放列表中的媒体数量 */
    int count = list_get_count(player->playlist);
    
    /* 构建播放列表计数字符串 */
    char count_str[32];
    snprintf(count_str, sizeof(count_str), "Playlist: %d files", count);
    
    /* 绘制播放列表计数 */
    fb_draw_string_centered(player->fb, 280, count_str, 0xFFAAAAAA);
    
    /* 计算按钮 Y 坐标（屏幕底部） */
    int btn_y = SCREEN_HEIGHT - 60;
    
    /* 绘制控制按钮 */
    /* 上一曲按钮 */
    fb_draw_button(player->fb, 50, btn_y, 80, 40, "Prev", 0xFF16213E, 0xFFE94560);
    
    /* 播放/暂停按钮（根据当前状态显示不同文本） */
    const char *play_btn_text = (player->state == PLAYER_STATE_PLAYING) ? "Pause" : "Play";
    fb_draw_button(player->fb, 140, btn_y, 80, 40, play_btn_text, 0xFF16213E, 0xFFE94560);
    
    /* 停止按钮 */
    fb_draw_button(player->fb, 230, btn_y, 80, 40, "Stop", 0xFF16213E, 0xFFE94560);
    
    /* 下一曲按钮 */
    fb_draw_button(player->fb, 320, btn_y, 80, 40, "Next", 0xFF16213E, 0xFFE94560);
    
    /* 返回按钮 */
    fb_draw_button(player->fb, 570, btn_y, 70, 40, "Back", 0xFFE94560, 0xFFFF6B6B);
}

/**
 * @brief 获取播放状态字符串
 * 
 * 将播放状态枚举值转换为可读的字符串。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 播放状态字符串
 */
const char* player_get_state_string(MediaPlayer *player)
{
    /* 根据状态枚举返回对应字符串 */
    switch (player->state) {
        case PLAYER_STATE_IDLE:     return "Idle";      /* 空闲 */
        case PLAYER_STATE_PLAYING:  return "Playing";   /* 播放中 */
        case PLAYER_STATE_PAUSED:   return "Paused";    /* 已暂停 */
        case PLAYER_STATE_STOPPED:  return "Stopped";   /* 已停止 */
        default:                    return "Unknown";   /* 未知 */
    }
}

/**
 * @brief 获取播放模式字符串
 * 
 * 将播放模式枚举值转换为可读的字符串。
 * 
 * @param player 指向 MediaPlayer 结构体的指针
 * @return 播放模式字符串
 */
const char* player_get_mode_string(MediaPlayer *player)
{
    /* 根据模式枚举返回对应字符串 */
    switch (player->mode) {
        case PLAY_MODE_SEQUENCE: return "Sequence";  /* 顺序播放 */
        case PLAY_MODE_LOOP:     return "Loop All";   /* 列表循环 */
        case PLAY_MODE_SINGLE:   return "Single";     /* 单曲循环 */
        case PLAY_MODE_RANDOM:   return "Random";     /* 随机播放 */
        default:                 return "Unknown";    /* 未知 */
    }
}

/**
 * @brief 播放器监控线程
 * 
 * 监控 mplayer 进程的运行状态，检测播放结束事件。
 * 使用 select() 实现非阻塞 I/O 读取 mplayer 的输出。
 * 
 * @param arg 指向 MediaPlayer 结构体的指针（void* 类型）
 * @return 线程返回值（NULL）
 */
void* player_monitor_thread(void *arg)
{
    /* 将参数转换为 MediaPlayer 指针 */
    MediaPlayer *player = (MediaPlayer*)arg;
    
    /* 接收缓冲区 */
    char buffer[512];
    
    /* 行缓冲区，用于按行处理输出 */
    char line_buffer[512];
    
    /* 行缓冲区当前位置 */
    int line_pos = 0;
    
    /* 主循环：持续监控直到播放器停止或进程退出 */
    while (player->running && player->mplayer_pid > 0) {
        /* 进程状态变量 */
        int status;
        
        /* 非阻塞检查 mplayer 进程是否已退出 */
        pid_t result = waitpid(player->mplayer_pid, &status, WNOHANG);
        
        /* 如果进程已退出 */
        if (result == player->mplayer_pid) {
            /* 打印调试信息 */
            printf("MPlayer process exited (status=%d)\n", status);
            
            /* 重置进程 ID */
            player->mplayer_pid = -1;
            
            /* 如果当前状态是播放中，更新为已停止 */
            if (player->state == PLAYER_STATE_PLAYING) {
                player->state = PLAYER_STATE_STOPPED;
            }
            
            /* 退出监控循环 */
            break;
        }
        
        /* 使用 select() 检查管道是否有数据可读 */
        fd_set fds;              /* 文件描述符集合 */
        struct timeval tv;       /* 超时时间结构体 */
        
        /* 清空文件描述符集合 */
        FD_ZERO(&fds);
        
        /* 将管道读端添加到集合 */
        FD_SET(player->pipe_stdout[0], &fds);
        
        /* 设置超时时间：0 秒 100 毫秒 */
        tv.tv_sec = 0;
        tv.tv_usec = 100000;
        
        /* 调用 select() 等待数据 */
        /* 参数：最大文件描述符 + 1，读集合，写集合，异常集合，超时 */
        int ret = select(player->pipe_stdout[0] + 1, &fds, NULL, NULL, &tv);
        
        /* 如果有数据可读 */
        if (ret > 0 && FD_ISSET(player->pipe_stdout[0], &fds)) {
            /* 临时缓冲区 */
            char tmp[256];
            
            /* 从管道读取数据 */
            ssize_t len = read(player->pipe_stdout[0], tmp, sizeof(tmp) - 1);
            
            /* 如果读取成功 */
            if (len > 0) {
                /* 添加字符串结束符 */
                tmp[len] = '\0';
                
                /* 逐字符处理，按行分割 */
                for (int i = 0; i < len; i++) {
                    /* 如果遇到换行符或缓冲区已满 */
                    if (tmp[i] == '\n' || line_pos >= (int)sizeof(line_buffer) - 1) {
                        /* 添加字符串结束符 */
                        line_buffer[line_pos] = '\0';
                        
                        /* 如果行不为空，检查是否包含播放结束标志 */
                        if (strlen(line_buffer) > 0) {
                            /* 检查是否包含播放结束的关键字 */
                            /* "EOF code:" - 文件结束 */
                            /* "Exiting..." - 正在退出 */
                            /* "IDLE" - 空闲状态 */
                            if (strstr(line_buffer, "EOF code:") || 
                                strstr(line_buffer, "Exiting...") ||
                                strstr(line_buffer, "IDLE")) {
                                /* 打印调试信息 */
                                printf("Playback finished: %s\n", line_buffer);
                                
                                /* 更新状态为已停止 */
                                player->state = PLAYER_STATE_STOPPED;
                            }
                        }
                        
                        /* 重置行缓冲区位置 */
                        line_pos = 0;
                    } else {
                        /* 将字符添加到行缓冲区 */
                        line_buffer[line_pos++] = tmp[i];
                    }
                }
            }
        }
        
        /* 短暂休眠，避免 CPU 占用过高 */
        usleep(50000);  /* 50 毫秒 */
    }
    
    /* 线程返回 */
    return NULL;
}
