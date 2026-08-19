/**
 * @file album.c
 * @brief 电子相册模块实现
 * 
 * 本文件实现了电子相册功能，包括：
 * - 递归扫描目录中的图片文件
 * - 缩略图网格显示界面
 * - 全屏图片查看界面
 * - 图片删除功能
 * - 页面翻页功能
 * - 图片切换过渡动画
 * 
 * 技术要点：
 * - 使用双向循环链表存储图片信息和缩略图信息
 * - 使用多线程异步加载缩略图
 * - 使用互斥锁保护共享数据
 * - 支持 BMP 格式图片显示
 */

#include "album.h"  /* 电子相册头文件，包含数据结构定义和函数声明 */
#include "ui.h"     /* 用户界面头文件，包含界面绘制相关定义 */

/* 颜色宏定义 */
#define COLOR_BG        0xFF1A1A2E    /* 背景颜色：深蓝色 */
#define COLOR_THUMB_BG  0xFF333333    /* 缩略图背景颜色：深灰色 */
#define COLOR_SELECTED  0xFFE94560    /* 选中颜色：粉红色 */
#define COLOR_TEXT      0xFFFFFFFF    /* 文字颜色：白色 */

/**
 * @brief 判断文件是否为图片文件
 * 
 * 通过检查文件扩展名来判断文件是否为支持的图片格式。
 * 支持的图片格式包括：bmp、jpg、png、gif
 * 
 * @param filename 文件名（包含扩展名）
 * @return 1 表示是图片文件，0 表示不是图片文件
 */
static int is_image_file(const char *filename)
{
    /* 获取文件名长度 */
    int len = strlen(filename);
    
    /* 如果文件名长度小于4，不可能包含有效的扩展名，直接返回0 */
    if (len < 4) return 0;
    
    /* 计算扩展名起始位置（文件名末尾往前4个字符） */
    const char *ext = filename + len - 4;
    
    /* 检查扩展名是否为支持的图片格式（大小写不敏感） */
    /* bmp 格式 - Windows 位图，无压缩，本程序主要支持格式 */
    /* jpg 格式 - JPEG 压缩图片，常见格式 */
    /* png 格式 - PNG 无损压缩图片，支持透明 */
    /* gif 格式 - GIF 动画图片，支持多帧 */
    return (strcmp(ext, ".bmp") == 0 || strcmp(ext, ".BMP") == 0 ||
            strcmp(ext, ".jpg") == 0 || strcmp(ext, ".JPG") == 0 ||
            strcmp(ext, ".png") == 0 || strcmp(ext, ".PNG") == 0 ||
            strcmp(ext, ".gif") == 0 || strcmp(ext, ".GIF") == 0);
}

/**
 * @brief 递归扫描目录中的图片文件
 * 
 * 深度优先遍历指定目录及其子目录，查找所有图片文件，
 * 将图片信息和缩略图信息添加到链表中。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param dir 要扫描的目录路径
 */
static void scan_directory_recursive(AlbumManager *album, const char *dir)
{
    /* 目录流指针 */
    DIR *dp;
    
    /* 目录项结构体指针 */
    struct dirent *entry;
    
    /* 文件路径缓冲区 */
    char filepath[ALBUM_MAX_PATH];
    
    /* 打开目录 */
    dp = opendir(dir);
    
    /* 如果打开目录失败，直接返回 */
    if (dp == NULL) {
        return;
    }
    
    /* 遍历目录中的每个条目 */
    while ((entry = readdir(dp)) != NULL) {
        /* 跳过以点开头的文件和目录（隐藏文件和 . .. 目录） */
        if (entry->d_name[0] == '.') continue;
        
        /* 构建完整文件路径：目录路径 + "/" + 文件名 */
        snprintf(filepath, sizeof(filepath), "%s/%s", dir, entry->d_name);
        
        /* 文件状态结构体 */
        struct stat st;
        
        /* 获取文件状态信息 */
        if (stat(filepath, &st) == 0) {
            /* 如果是目录，递归扫描 */
            if (S_ISDIR(st.st_mode)) {
                /* 递归调用，扫描子目录 */
                scan_directory_recursive(album, filepath);
            } 
            /* 如果是普通文件且是图片文件 */
            else if (is_image_file(entry->d_name)) {
                /* 分配图片信息结构体内存 */
                ImageInfo *info = (ImageInfo*)malloc(sizeof(ImageInfo));
                
                /* 如果内存分配成功 */
                if (info == NULL) continue;
                
                /* 清零结构体 */
                memset(info, 0, sizeof(ImageInfo));
                
                /* 复制文件路径到结构体 */
                strncpy(info->filepath, filepath, sizeof(info->filepath) - 1);
                
                /* 确保字符串以 null 结尾 */
                info->filepath[sizeof(info->filepath) - 1] = '\0';
                
                /* 将图片信息插入到图片链表尾部 */
                list_insert_tail(album->images, info);
                
                /* 分配缩略图信息结构体内存 */
                ThumbnailInfo *thumb = (ThumbnailInfo*)malloc(sizeof(ThumbnailInfo));
                
                /* 如果缩略图结构体分配成功 */
                if (thumb != NULL) {
                    /* 清零结构体 */
                    memset(thumb, 0, sizeof(ThumbnailInfo));
                    
                    /* 生成缩略图缓存文件路径 */
                    /* 格式：缓存目录/thumb_原文件名.bmp */
                    snprintf(thumb->thumbpath, sizeof(thumb->thumbpath), 
                             "%s/thumb_%s.bmp", album->cache_dir, entry->d_name);
                    
                    /* 复制源图片路径 */
                    strncpy(thumb->source_path, filepath, sizeof(thumb->source_path) - 1);
                    
                    /* 确保字符串以 null 结尾 */
                    thumb->source_path[sizeof(thumb->source_path) - 1] = '\0';
                    
                    /* 设置缩略图尺寸 */
                    thumb->width = ALBUM_THUMB_WIDTH;   /* 缩略图宽度 */
                    thumb->height = ALBUM_THUMB_HEIGHT; /* 缩略图高度 */
                    
                    /* 将缩略图信息插入到缩略图链表尾部 */
                    list_insert_tail(album->thumbnails, thumb);
                }
                
                /* 增加图片总数计数 */
                album->total_images++;
            }
        }
    }
    
    /* 关闭目录流 */
    closedir(dp);
}

/**
 * @brief 初始化相册管理器
 * 
 * 初始化 AlbumManager 结构体的所有成员变量，
 * 创建图片链表和缩略图链表，初始化互斥锁。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param fb 指向 FrameBuffer 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_init(AlbumManager *album, FrameBuffer *fb)
{
    /* 将整个 AlbumManager 结构体清零 */
    memset(album, 0, sizeof(AlbumManager));
    
    /* 创建图片信息链表（带头节点的双向循环链表） */
    album->images = list_create();
    
    /* 如果链表创建失败，返回失败状态 */
    if (album->images == NULL) {
        return FAILURE;
    }
    
    /* 创建缩略图信息链表 */
    album->thumbnails = list_create();
    
    /* 如果缩略图链表创建失败，销毁已创建的图片链表并返回失败 */
    if (album->thumbnails == NULL) {
        list_destroy(album->images);
        return FAILURE;
    }
    
    /* 设置帧缓冲区指针 */
    album->fb = fb;
    
    /* 初始化页面索引为 0 */
    album->page_index = 0;
    
    /* 计算每页显示的图片数量：列数 × 行数 */
    album->images_per_page = ALBUM_COLS * ALBUM_ROWS;
    
    /* 设置加载状态为 FALSE（未在加载） */
    album->loading = FALSE;
    
    /* 设置运行标志为 TRUE */
    album->running = TRUE;
    
    /* 设置初始视图模式为缩略图视图 */
    album->view_mode = ALBUM_VIEW_THUMBNAIL;
    
    /* 初始化过渡动画帧数为 0 */
    album->transition_frame = 0;
    
    /* 初始化过渡动画方向为 0 */
    album->transition_direction = 0;
    
    /* 初始化图片总数为 0 */
    album->total_images = 0;
    
    /* 初始化互斥锁，用于保护缓存数据 */
    pthread_mutex_init(&album->cache_mutex, NULL);
    
    /* 设置缓存目录路径 */
    snprintf(album->cache_dir, sizeof(album->cache_dir), "/tmp/album_cache");
    
    /* 创建缓存目录，权限为 755（rwxr-xr-x） */
    mkdir(album->cache_dir, 0755);
    
    /* 返回成功状态 */
    return SUCCESS;
}

/**
 * @brief 销毁相册管理器
 * 
 * 停止加载线程，销毁互斥锁，释放链表内存。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 */
void album_destroy(AlbumManager *album)
{
    /* 设置运行标志为 FALSE，通知加载线程退出 */
    album->running = FALSE;
    
    /* 如果正在加载，等待加载线程结束 */
    if (album->loading) {
        pthread_join(album->load_thread, NULL);
    }
    
    /* 销毁互斥锁 */
    pthread_mutex_destroy(&album->cache_mutex);
    
    /* 如果缩略图链表存在，销毁它 */
    if (album->thumbnails != NULL) {
        list_destroy(album->thumbnails);
    }
    
    /* 如果图片链表存在，销毁它 */
    if (album->images != NULL) {
        list_destroy(album->images);
    }
}

/**
 * @brief 扫描目录加载图片
 * 
 * 清空现有数据，递归扫描指定目录，
 * 统计图片数量并计算总页数。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param dir 要扫描的目录路径
 * @return 找到的图片数量
 */
int album_scan_directory(AlbumManager *album, const char *dir)
{
    /* 如果正在加载，先停止加载线程 */
    if (album->loading) {
        /* 设置运行标志为 FALSE */
        album->running = FALSE;
        
        /* 等待加载线程结束 */
        pthread_join(album->load_thread, NULL);
        
        /* 重置加载状态 */
        album->loading = FALSE;
        
        /* 恢复运行标志 */
        album->running = TRUE;
    }
    
    /* 重置图片总数 */
    album->total_images = 0;
    
    /* 重置当前图片指针 */
    album->current = NULL;
    
    /* 重置当前缩略图指针 */
    album->current_thumb = NULL;
    
    /* 重置页面索引 */
    album->page_index = 0;
    
    /* 清空图片链表，释放所有节点和数据 */
    list_clear(album->images, free);
    
    /* 清空缩略图链表 */
    list_clear(album->thumbnails, free);
    
    /* 递归扫描目录，填充链表 */
    scan_directory_recursive(album, dir);
    
    /* 获取图片总数 */
    int count = list_get_count(album->images);
    
    /* 计算总页数：向上取整 (count + images_per_page - 1) / images_per_page */
    album->total_pages = (count + album->images_per_page - 1) / album->images_per_page;
    
    /* 确保至少有 1 页 */
    if (album->total_pages < 1) album->total_pages = 1;
    
    /* 打印扫描结果 */
    printf("Found %d images in %s\n", count, dir);
    
    /* 返回图片数量 */
    return count;
}

/**
 * @brief 启动缩略图加载线程
 * 
 * 创建后台线程异步加载缩略图。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @return 成功返回 SUCCESS
 */
int album_load_thumbnails(AlbumManager *album)
{
    /* 设置加载状态为 TRUE */
    album->loading = TRUE;
    
    /* 创建加载线程 */
    pthread_create(&album->load_thread, NULL, album_load_thread, album);
    
    return SUCCESS;
}

/**
 * @brief 绘制缩略图视图界面
 * 
 * 显示图片缩略图网格，包含标题、页码和控制按钮。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 */
void album_draw_thumbnail_view(AlbumManager *album)
{
    /* 清屏，使用背景色 */
    fb_clear(album->fb, COLOR_BG);
    
    /* 构建标题字符串 */
    char title[64];
    snprintf(title, sizeof(title), "Photo Album - %d images (Page %d/%d)", 
             album->total_images, album->page_index + 1, album->total_pages);
    
    /* 绘制标题 */
    fb_draw_string_centered(album->fb, 5, title, COLOR_SELECTED);
    
    /* 计算当前页起始图片的索引 */
    int start = album->page_index * album->images_per_page;
    
    /* 获取缩略图总数 */
    int total = list_get_count(album->thumbnails);
    
    /* 获取第一个缩略图节点 */
    ListNode *thumb_node = list_get_first(album->thumbnails);
    
    /* 循环变量 */
    int i;
    
    /* 移动到当前页起始位置 */
    for (i = 0; i < start && i < total && thumb_node != NULL; i++) {
        thumb_node = list_get_next(album->thumbnails, thumb_node);
    }
    
    /* 已绘制的缩略图数量 */
    int drawn = 0;
    
    /* 计算本页需要绘制的缩略图数量 */
    int max_draw = album->images_per_page;
    if (start + max_draw > total) {
        max_draw = total - start;
    }
    
    /* 当前列和行索引 */
    int col = 0, row = 0;
    
    /* 遍历绘制本页的缩略图 */
    for (i = 0; i < max_draw && thumb_node != NULL; i++) {
        /* 获取缩略图信息 */
        ThumbnailInfo *thumb = (ThumbnailInfo*)thumb_node->data;
        
        /* 计算缩略图的显示位置 */
        /* x 坐标 = 列索引 × (缩略图宽度 + 间距) + 左边距 */
        int x = col * (ALBUM_THUMB_WIDTH + 15) + 20;
        /* y 坐标 = 行索引 × (缩略图高度 + 间距) + 顶部边距 */
        int y = row * (ALBUM_THUMB_HEIGHT + 20) + 40;
        
        /* 绘制边框 */
        unsigned int border_color = COLOR_THUMB_BG;
        fb_draw_rect_fill(album->fb, x - 2, y - 2, ALBUM_THUMB_WIDTH + 4, ALBUM_THUMB_HEIGHT + 4, border_color);
        
        /* 绘制缩略图背景 */
        fb_draw_rect_fill(album->fb, x, y, ALBUM_THUMB_WIDTH, ALBUM_THUMB_HEIGHT, COLOR_THUMB_BG);
        
        /* 绘制缩略图（从源图片缩放显示） */
        fb_draw_bmp_region(album->fb, thumb->source_path, x, y, 
                           ALBUM_THUMB_WIDTH, ALBUM_THUMB_HEIGHT);
        
        /* 更新列索引 */
        col++;
        
        /* 如果一行已满，换行 */
        if (col >= ALBUM_COLS) {
            col = 0;  /* 重置列索引 */
            row++;    /* 行索引加 1 */
        }
        
        /* 移动到下一个缩略图节点 */
        thumb_node = list_get_next(album->thumbnails, thumb_node);
    }
    
    /* 绘制底部控制按钮 */
    /* 上一页按钮 */
    fb_draw_button(album->fb, 20, SCREEN_HEIGHT - 50, 80, 35, "Prev", COLOR_THUMB_BG, COLOR_SELECTED);
    
    /* 下一页按钮 */
    fb_draw_button(album->fb, SCREEN_WIDTH - 100, SCREEN_HEIGHT - 50, 80, 35, "Next", COLOR_THUMB_BG, COLOR_SELECTED);
    
    /* 返回按钮 */
    fb_draw_button(album->fb, SCREEN_WIDTH / 2 - 40, SCREEN_HEIGHT - 50, 80, 35, "Back", COLOR_SELECTED, 0xFFFF6B6B);
}

/**
 * @brief 绘制全屏图片查看界面
 * 
 * 全屏显示当前图片，包含图片信息和控制按钮。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 */
void album_draw_fullscreen_view(AlbumManager *album)
{
    /* 清屏，使用黑色背景 */
    fb_clear(album->fb, 0xFF000000);
    
    /* 如果有当前选中的图片 */
    if (album->current != NULL) {
        /* 获取图片信息 */
        ImageInfo *info = (ImageInfo*)album->current->data;
        
        /* 绘制图片，填满屏幕（保留底部控制栏空间） */
        fb_draw_bmp_region(album->fb, info->filepath, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT - 60);
        
        /* 绘制底部控制栏背景 */
        fb_draw_rect_fill(album->fb, 0, SCREEN_HEIGHT - 60, SCREEN_WIDTH, 60, 0xFF1A1A2E);
        
        /* 计算当前图片在列表中的索引 */
        int index = 0;
        int total = list_get_count(album->images);
        ListNode *node = list_get_first(album->images);
        
        /* 遍历查找当前图片的位置 */
        while (node != NULL && index < total) {
            if (node == album->current) {
                break;  /* 找到当前图片 */
            }
            index++;
            node = list_get_next(album->images, node);
        }
        
        /* 构建图片信息文本 */
        char info_text[64];
        snprintf(info_text, sizeof(info_text), "%d/%d - %s", 
                 index + 1, album->total_images, info->filepath);
        
        /* 绘制图片信息文本 */
        fb_draw_string(album->fb, 10, SCREEN_HEIGHT - 55, info_text, COLOR_TEXT);
        
        /* 绘制控制按钮 */
        /* 上一张按钮 */
        fb_draw_button(album->fb, 20, SCREEN_HEIGHT - 35, 50, 25, "Prev", COLOR_THUMB_BG, COLOR_SELECTED);
        
        /* 下一张按钮 */
        fb_draw_button(album->fb, 75, SCREEN_HEIGHT - 35, 50, 25, "Next", COLOR_THUMB_BG, COLOR_SELECTED);
        
        /* 删除按钮 */
        fb_draw_button(album->fb, SCREEN_WIDTH / 2 - 30, SCREEN_HEIGHT - 35, 60, 25, "Delete", 0xFFE94560, COLOR_TEXT);
        
        /* 返回按钮 */
        fb_draw_button(album->fb, SCREEN_WIDTH - 70, SCREEN_HEIGHT - 35, 60, 25, "Back", COLOR_SELECTED, 0xFFFF6B6B);
    }
}

/**
 * @brief 显示指定页面的缩略图
 * 
 * 切换到指定页面并显示缩略图视图。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param page 页面索引（从 0 开始）
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_show_page(AlbumManager *album, int page)
{
    /* 检查页面索引是否有效 */
    if (page < 0 || page >= album->total_pages) {
        return FAILURE;
    }
    
    /* 更新当前页面索引 */
    album->page_index = page;
    
    /* 设置视图模式为缩略图视图 */
    album->view_mode = ALBUM_VIEW_THUMBNAIL;
    
    /* 绘制缩略图视图 */
    album_draw_thumbnail_view(album);
    
    return SUCCESS;
}

/**
 * @brief 显示指定图片的全屏视图
 * 
 * 切换到全屏视图并显示指定图片。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param node 指向图片节点的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_show_image(AlbumManager *album, ListNode *node)
{
    /* 检查节点是否有效 */
    if (node == NULL) {
        return FAILURE;
    }
    
    /* 设置当前图片节点 */
    album->current = node;
    
    /* 设置视图模式为全屏视图 */
    album->view_mode = ALBUM_VIEW_FULLSCREEN;
    
    /* 绘制全屏视图 */
    album_draw_fullscreen_view(album);
    
    return SUCCESS;
}

/**
 * @brief 全屏显示指定图片
 * 
 * album_show_image 的别名函数。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param node 指向图片节点的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_show_image_fullscreen(AlbumManager *album, ListNode *node)
{
    /* 调用 album_show_image 函数 */
    return album_show_image(album, node);
}

/**
 * @brief 显示下一张图片
 * 
 * 切换到下一张图片，如果是最后一张则循环到第一张。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_next_image(AlbumManager *album)
{
    /* 如果没有当前图片，返回失败 */
    if (album->current == NULL) {
        return FAILURE;
    }
    
    /* 获取图片总数 */
    int total = list_get_count(album->images);
    
    /* 计算当前图片的索引 */
    int index = 0;
    ListNode *node = list_get_first(album->images);
    
    /* 遍历查找当前图片的位置 */
    while (node != NULL && index < total) {
        if (node == album->current) {
            break;
        }
        index++;
        node = list_get_next(album->images, node);
    }
    
    /* 如果是最后一张图片，循环到第一张 */
    if (index >= total - 1) {
        album->current = list_get_first(album->images);
    } else {
        /* 否则切换到下一张 */
        album->current = list_get_next(album->images, album->current);
    }
    
    /* 如果是全屏视图模式，启动过渡动画 */
    if (album->view_mode == ALBUM_VIEW_FULLSCREEN) {
        album_start_transition(album, 1);  /* 方向 1 表示向右切换 */
    }
    
    return SUCCESS;
}

/**
 * @brief 显示上一张图片
 * 
 * 切换到上一张图片，如果是第一张则循环到最后一张。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_prev_image(AlbumManager *album)
{
    /* 如果没有当前图片，返回失败 */
    if (album->current == NULL) {
        return FAILURE;
    }
    
    /* 获取第一张图片节点 */
    ListNode *first = list_get_first(album->images);
    
    /* 如果当前是第一张图片，循环到最后一张 */
    if (album->current == first) {
        album->current = list_get_last(album->images);
    } else {
        /* 否则切换到上一张 */
        album->current = list_get_prev(album->images, album->current);
    }
    
    /* 如果是全屏视图模式，启动过渡动画 */
    if (album->view_mode == ALBUM_VIEW_FULLSCREEN) {
        album_start_transition(album, -1);  /* 方向 -1 表示向左切换 */
    }
    
    return SUCCESS;
}

/**
 * @brief 删除指定图片
 * 
 * 从文件系统删除图片文件，并从链表中移除相关信息。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param node 指向要删除的图片节点的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_delete_image(AlbumManager *album, ListNode *node)
{
    /* 检查节点是否有效 */
    if (node == NULL) {
        return FAILURE;
    }
    
    /* 获取图片信息 */
    ImageInfo *info = (ImageInfo*)node->data;
    
    /* 从文件系统删除图片文件 */
    if (remove(info->filepath) != 0) {
        /* 删除失败，打印错误信息 */
        perror("remove image");
        return FAILURE;
    }
    
    /* 查找图片在链表中的索引 */
    int index = 0;
    ListNode *temp = list_get_first(album->images);
    while (temp != NULL && temp != node) {
        index++;
        temp = list_get_next(album->images, temp);
    }
    
    /* 找到对应的缩略图节点 */
    ListNode *thumb_node = list_get_first(album->thumbnails);
    int i;
    for (i = 0; i < index && thumb_node != NULL; i++) {
        thumb_node = list_get_next(album->thumbnails, thumb_node);
    }
    
    /* 如果找到了缩略图节点 */
    if (thumb_node != NULL) {
        /* 获取缩略图信息 */
        ThumbnailInfo *thumb = (ThumbnailInfo*)thumb_node->data;
        
        /* 如果缩略图缓存文件存在，删除它 */
        if (thumb->thumbpath[0] != '\0') {
            remove(thumb->thumbpath);
        }
        
        /* 从缩略图链表中移除节点 */
        list_remove(album->thumbnails, thumb_node);
    }
    
    /* 如果删除的是当前图片，切换到下一张 */
    if (album->current == node) {
        album->current = list_get_next(album->images, node);
    }
    
    /* 从图片链表中移除节点 */
    list_remove(album->images, node);
    
    /* 更新图片总数 */
    album->total_images = list_get_count(album->images);
    
    /* 重新计算总页数 */
    album->total_pages = (album->total_images + album->images_per_page - 1) / album->images_per_page;
    if (album->total_pages < 1) album->total_pages = 1;
    
    /* 如果当前页索引超出范围，调整到最后一页 */
    if (album->page_index >= album->total_pages) {
        album->page_index = album->total_pages - 1;
    }
    
    return SUCCESS;
}

/**
 * @brief 创建缩略图
 * 
 * 从源图片创建指定尺寸的缩略图文件。
 * 目前仅实现了基本的 BMP 文件格式检测。
 * 
 * @param src 源图片路径
 * @param dst 缩略图保存路径
 * @param w 缩略图宽度
 * @param h 缩略图高度
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_create_thumbnail(const char *src, const char *dst, int w, int h)
{
    /* 打开源图片文件 */
    FILE *fp = fopen(src, "rb");
    
    /* 如果打开失败，返回失败状态 */
    if (fp == NULL) {
        return FAILURE;
    }
    
    /* 读取 BMP 文件头（54 字节） */
    unsigned char header[54];
    if (fread(header, 1, 54, fp) != 54) {
        /* 读取失败，关闭文件并返回失败 */
        fclose(fp);
        return FAILURE;
    }
    
    /* 从文件头提取位深度（每像素位数） */
    /* BMP 文件头偏移 28 字节处存储位深度 */
    int bpp = *(short*)&header[28];
    
    /* 只支持 24 位和 32 位 BMP */
    if (bpp != 24 && bpp != 32) {
        fclose(fp);
        return FAILURE;
    }
    
    /* 关闭文件 */
    fclose(fp);
    
    /* 暂时忽略这些参数（未实现完整缩略图生成） */
    (void)w;
    (void)h;
    (void)dst;
    
    return SUCCESS;
}

/**
 * @brief 缩略图加载线程
 * 
 * 后台线程，异步加载图片和缩略图信息。
 * 
 * @param arg 指向 AlbumManager 结构体的指针（void* 类型）
 * @return 线程返回值（NULL）
 */
void* album_load_thread(void *arg)
{
    /* 将参数转换为 AlbumManager 指针 */
    AlbumManager *album = (AlbumManager*)arg;
    
    /* 获取图片链表和缩略图链表的第一个节点 */
    ListNode *img_node = list_get_first(album->images);
    ListNode *thumb_node = list_get_first(album->thumbnails);
    
    /* 遍历链表，标记图片和缩略图为已加载 */
    while (img_node != NULL && thumb_node != NULL && album->running) {
        /* 获取图片信息 */
        ImageInfo *info = (ImageInfo*)img_node->data;
        
        /* 获取缩略图信息 */
        ThumbnailInfo *thumb = (ThumbnailInfo*)thumb_node->data;
        
        /* 标记图片为已加载 */
        info->loaded = 1;
        
        /* 标记缩略图为已加载 */
        thumb->loaded = 1;
        
        /* 移动到下一个图片节点 */
        img_node = list_get_next(album->images, img_node);
        
        /* 移动到下一个缩略图节点 */
        thumb_node = list_get_next(album->thumbnails, thumb_node);
        
        /* 短暂休眠，避免 CPU 占用过高 */
        usleep(1000);  /* 1 毫秒 */
    }
    
    /* 设置加载状态为 FALSE */
    album->loading = FALSE;
    
    /* 线程返回 */
    return NULL;
}

/**
 * @brief 处理触摸事件
 * 
 * 根据触摸位置和视图模式处理相应的操作。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param x 触摸点 X 坐标
 * @param y 触摸点 Y 坐标
 * @param pressed 是否按下
 * @param released 是否释放
 * @return 返回 1 表示事件已处理，-1 表示返回主菜单，0 表示未处理
 */
int album_handle_touch(AlbumManager *album, int x, int y, int pressed, int released)
{
    /* 只在释放时处理触摸事件 */
    if (!released) {
        return 0;
    }
    
    /* 如果是缩略图视图模式 */
    if (album->view_mode == ALBUM_VIEW_THUMBNAIL) {
        /* 检查是否点击了底部按钮区域 */
        if (y >= SCREEN_HEIGHT - 50 && y <= SCREEN_HEIGHT - 15) {
            /* 检查是否点击了 Prev 按钮 */
            if (x >= 20 && x <= 100) {
                album_page_prev(album);
                return 1;
            }
            
            /* 检查是否点击了 Next 按钮 */
            if (x >= SCREEN_WIDTH - 100 && x <= SCREEN_WIDTH - 20) {
                album_page_next(album);
                return 1;
            }
            
            /* 检查是否点击了 Back 按钮 */
            if (x >= SCREEN_WIDTH / 2 - 40 && x <= SCREEN_WIDTH / 2 + 40) {
                return -1;  /* 返回主菜单 */
            }
        }
        
        /* 获取点击的缩略图索引 */
        int selected = album_get_selected_index(album, x, y);
        
        /* 如果点击了有效的缩略图 */
        if (selected >= 0) {
            /* 获取图片总数 */
            int total = list_get_count(album->images);
            
            /* 获取第一个图片节点 */
            ListNode *node = list_get_first(album->images);
            
            /* 循环变量 */
            int i;
            
            /* 移动到选中的图片节点 */
            for (i = 0; i < selected && i < total && node != NULL; i++) {
                node = list_get_next(album->images, node);
            }
            
            /* 如果节点有效，显示全屏图片 */
            if (node != NULL && i < total) {
                album_show_image(album, node);
            }
            
            return 1;
        }
    } else {
        /* 全屏视图模式 */
        
        /* 检查是否点击了底部控制栏 */
        if (y >= SCREEN_HEIGHT - 60) {
            /* 检查是否点击了 Prev 按钮 */
            if (x >= 20 && x <= 70) {
                album_prev_image(album);
                album_draw_fullscreen_view(album);
                return 1;
            }
            
            /* 检查是否点击了 Next 按钮 */
            if (x >= 75 && x <= 125) {
                album_next_image(album);
                album_draw_fullscreen_view(album);
                return 1;
            }
            
            /* 检查是否点击了 Delete 按钮 */
            if (x >= SCREEN_WIDTH / 2 - 30 && x <= SCREEN_WIDTH / 2 + 30) {
                /* 如果有当前图片 */
                if (album->current != NULL) {
                    /* 保存要删除的节点 */
                    ListNode *to_delete = album->current;
                    
                    /* 先切换到下一张图片 */
                    album_next_image(album);
                    
                    /* 删除图片 */
                    if (album_delete_image(album, to_delete) == SUCCESS) {
                        /* 打印调试信息 */
                        printf("Image deleted successfully\n");
                        
                        /* 如果没有图片了，返回缩略图视图 */
                        if (album->total_images == 0) {
                            album->view_mode = ALBUM_VIEW_THUMBNAIL;
                            album_draw_thumbnail_view(album);
                        } else {
                            /* 否则更新全屏视图 */
                            album_draw_fullscreen_view(album);
                        }
                    }
                }
                return 1;
            }
            
            /* 检查是否点击了 Back 按钮 */
            if (x >= SCREEN_WIDTH - 70 && x <= SCREEN_WIDTH - 10) {
                /* 切换回缩略图视图 */
                album->view_mode = ALBUM_VIEW_THUMBNAIL;
                album_draw_thumbnail_view(album);
                return 1;
            }
        }
        
        return 0;
    }
    
    return 0;
}

/**
 * @brief 显示下一页缩略图
 * 
 * 切换到下一页并刷新显示。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_page_next(AlbumManager *album)
{
    /* 如果不是最后一页 */
    if (album->page_index < album->total_pages - 1) {
        /* 页面索引加 1 */
        album->page_index++;
        
        /* 重绘缩略图视图 */
        album_draw_thumbnail_view(album);
        
        return SUCCESS;
    }
    
    return FAILURE;
}

/**
 * @brief 显示上一页缩略图
 * 
 * 切换到上一页并刷新显示。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int album_page_prev(AlbumManager *album)
{
    /* 如果不是第一页 */
    if (album->page_index > 0) {
        /* 页面索引减 1 */
        album->page_index--;
        
        /* 重绘缩略图视图 */
        album_draw_thumbnail_view(album);
        
        return SUCCESS;
    }
    
    return FAILURE;
}

/**
 * @brief 启动图片切换过渡动画
 * 
 * 设置过渡动画的方向和帧数。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param direction 过渡方向（1: 向右，-1: 向左）
 */
void album_start_transition(AlbumManager *album, int direction)
{
    /* 设置过渡方向 */
    album->transition_direction = direction;
    
    /* 设置过渡帧数（动画持续帧数） */
    album->transition_frame = 10;
    
    /* 重绘全屏视图 */
    album_draw_fullscreen_view(album);
}

/**
 * @brief 更新过渡动画
 * 
 * 递减过渡帧数并重绘界面。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 */
void album_update_transition(AlbumManager *album)
{
    /* 如果还有过渡帧 */
    if (album->transition_frame > 0) {
        /* 帧数减 1 */
        album->transition_frame--;
        
        /* 重绘全屏视图 */
        album_draw_fullscreen_view(album);
    }
}

/**
 * @brief 根据触摸坐标获取选中的缩略图索引
 * 
 * 计算触摸点对应的缩略图位置，返回全局索引。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 * @param x 触摸点 X 坐标
 * @param y 触摸点 Y 坐标
 * @return 选中的缩略图索引，无效返回 -1
 */
int album_get_selected_index(AlbumManager *album, int x, int y)
{
    /* 检查是否在缩略图显示区域内 */
    /* 顶部 40 像素是标题区域，底部 50 像素是按钮区域 */
    if (y < 40 || y > SCREEN_HEIGHT - 50) {
        return -1;
    }
    
    /* 计算点击的列索引 */
    /* x 坐标减去左边距 20，除以（缩略图宽度 + 间距 15） */
    int col = (x - 20) / (ALBUM_THUMB_WIDTH + 15);
    
    /* 计算点击的行索引 */
    /* y 坐标减去顶部边距 40，除以（缩略图高度 + 间距 20） */
    int row = (y - 40) / (ALBUM_THUMB_HEIGHT + 20);
    
    /* 检查列和行索引是否有效 */
    if (col < 0 || col >= ALBUM_COLS || row < 0 || row >= ALBUM_ROWS) {
        return -1;
    }
    
    /* 计算全局索引：当前页起始索引 + 行 × 列数 + 列 */
    int index = album->page_index * album->images_per_page + row * ALBUM_COLS + col;
    
    /* 检查索引是否超出图片总数 */
    if (index >= album->total_images) {
        return -1;
    }
    
    /* 返回有效索引 */
    return index;
}

/**
 * @brief 切换视图模式
 * 
 * 在缩略图视图和全屏视图之间切换。
 * 
 * @param album 指向 AlbumManager 结构体的指针
 */
void album_toggle_view_mode(AlbumManager *album)
{
    /* 如果当前是缩略图视图 */
    if (album->view_mode == ALBUM_VIEW_THUMBNAIL) {
        /* 如果有当前选中的图片，切换到全屏视图 */
        if (album->current != NULL) {
            album->view_mode = ALBUM_VIEW_FULLSCREEN;
            album_draw_fullscreen_view(album);
        }
    } else {
        /* 当前是全屏视图，切换到缩略图视图 */
        album->view_mode = ALBUM_VIEW_THUMBNAIL;
        album_draw_thumbnail_view(album);
    }
}
