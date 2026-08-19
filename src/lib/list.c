/**
 * @file list.c
 * @brief 双向循环链表实现文件
 * 
 * 本文件实现了带头节点的双向循环链表数据结构，
 * 用于存储和管理应用程序中的各类资源数据。
 * 
 * 主要特点：
 * 1. 双向：每个节点包含前驱和后继指针
 * 2. 循环：尾节点的next指向头节点，头节点的prev指向尾节点
 * 3. 带头节点：通过head指针访问链表
 */

#include "list.h"

/**
 * @brief 创建一个新的空链表
 * 
 * 分配内存空间并初始化链表结构
 * 
 * @return DoubleList* 返回新创建的链表指针，失败返回NULL
 */
DoubleList* list_create(void)
{
    /* 分配链表结构体内存 */
    DoubleList *list = (DoubleList*)malloc(sizeof(DoubleList));
    
    /* 检查内存分配是否成功 */
    if (list == NULL) {
        return NULL;  /* 内存分配失败，返回空指针 */
    }
    
    /* 初始化链表属性 */
    list->head = NULL;  /* 头指针置空，表示空链表 */
    list->count = 0;    /* 节点计数器初始化为0 */
    
    return list;  /* 返回创建好的链表指针 */
}

/**
 * @brief 销毁链表并释放所有内存
 * 
 * 先清空链表中所有节点，然后释放链表结构体本身
 * 
 * @param list 要销毁的链表指针
 */
void list_destroy(DoubleList *list)
{
    /* 检查链表指针是否有效 */
    if (list == NULL) {
        return;  /* 空指针，直接返回 */
    }
    
    /* 清空链表中的所有节点和数据 */
    list_clear(list, free);
    
    /* 释放链表结构体本身的内存 */
    free(list);
}

/**
 * @brief 清空链表中的所有节点
 * 
 * 遍历链表，释放每个节点的数据和节点本身
 * 
 * @param list 要清空的链表指针
 * @param free_func 用于释放节点数据的回调函数
 */
void list_clear(DoubleList *list, void (*free_func)(void*))
{
    /* 检查链表指针和头节点是否有效 */
    if (list == NULL || list->head == NULL) {
        return;  /* 空链表，无需清空 */
    }
    
    /* 从头节点开始遍历 */
    ListNode *current = list->head;
    int i;  /* 循环计数器 */
    
    /* 遍历链表中的所有节点 */
    for (i = 0; i < list->count; i++) {
        /* 保存下一个节点的指针，因为当前节点即将被释放 */
        ListNode *next = current->next;
        
        /* 如果提供了释放函数且节点有数据，则释放数据内存 */
        if (free_func != NULL && current->data != NULL) {
            free_func(current->data);  /* 调用回调函数释放数据 */
        }
        
        /* 释放节点结构体内存 */
        free(current);
        
        /* 移动到下一个节点 */
        current = next;
    }
    
    /* 重置链表属性 */
    list->head = NULL;  /* 头指针置空 */
    list->count = 0;    /* 计数器归零 */
}

/**
 * @brief 在链表头部插入新节点
 * 
 * 创建新节点并将其插入到链表的头部位置
 * 
 * @param list 目标链表指针
 * @param data 要存储的数据指针
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
int list_insert_head(DoubleList *list, void *data)
{
    /* 检查链表指针是否有效 */
    if (list == NULL) {
        return FAILURE;  /* 空链表指针，插入失败 */
    }
    
    /* 为新节点分配内存 */
    ListNode *node = (ListNode*)malloc(sizeof(ListNode));
    
    /* 检查内存分配是否成功 */
    if (node == NULL) {
        return FAILURE;  /* 内存分配失败 */
    }
    
    /* 设置节点的数据指针 */
    node->data = data;
    
    /* 判断链表是否为空 */
    if (list->head == NULL) {
        /* 链表为空，新节点自循环 */
        node->prev = node;  /* 前驱指针指向自己 */
        node->next = node;  /* 后继指针指向自己 */
        list->head = node;  /* 设置为头节点 */
    } else {
        /* 链表不为空，将新节点插入到头部 */
        node->prev = list->head->prev;  /* 新节点的前驱指向原尾节点 */
        node->next = list->head;        /* 新节点的后继指向原头节点 */
        list->head->prev->next = node;  /* 原尾节点的后继指向新节点 */
        list->head->prev = node;        /* 原头节点的前驱指向新节点 */
        list->head = node;              /* 更新头指针指向新节点 */
    }
    
    /* 增加节点计数 */
    list->count++;
    
    return SUCCESS;  /* 插入成功 */
}

/**
 * @brief 在链表尾部插入新节点
 * 
 * 创建新节点并将其插入到链表的尾部位置
 * 由于是循环链表，实际上是在头节点之前插入
 * 
 * @param list 目标链表指针
 * @param data 要存储的数据指针
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
int list_insert_tail(DoubleList *list, void *data)
{
    /* 检查链表指针是否有效 */
    if (list == NULL) {
        return FAILURE;  /* 空链表指针，插入失败 */
    }
    
    /* 为新节点分配内存 */
    ListNode *node = (ListNode*)malloc(sizeof(ListNode));
    
    /* 检查内存分配是否成功 */
    if (node == NULL) {
        return FAILURE;  /* 内存分配失败 */
    }
    
    /* 设置节点的数据指针 */
    node->data = data;
    
    /* 判断链表是否为空 */
    if (list->head == NULL) {
        /* 链表为空，新节点自循环 */
        node->prev = node;  /* 前驱指针指向自己 */
        node->next = node;  /* 后继指针指向自己 */
        list->head = node;  /* 设置为头节点 */
    } else {
        /* 链表不为空，将新节点插入到尾部（头节点之前） */
        node->prev = list->head->prev;  /* 新节点的前驱指向原尾节点 */
        node->next = list->head;        /* 新节点的后继指向头节点 */
        list->head->prev->next = node;  /* 原尾节点的后继指向新节点 */
        list->head->prev = node;        /* 头节点的前驱指向新节点 */
        /* 注意：这里不更新head指针，因为是尾部插入 */
    }
    
    /* 增加节点计数 */
    list->count++;
    
    return SUCCESS;  /* 插入成功 */
}

/**
 * @brief 从链表中移除指定节点
 * 
 * 将指定节点从链表中删除，并释放其内存
 * 
 * @param list 目标链表指针
 * @param node 要移除的节点指针
 * @return int 成功返回SUCCESS，失败返回FAILURE
 */
int list_remove(DoubleList *list, ListNode *node)
{
    /* 检查参数有效性 */
    if (list == NULL || node == NULL || list->count == 0) {
        return FAILURE;  /* 参数无效或链表为空 */
    }
    
    /* 判断是否为链表中唯一的节点 */
    if (list->count == 1 && node == list->head) {
        /* 只有一个节点，直接置空头指针 */
        list->head = NULL;
    } else {
        /* 多个节点，调整前后节点的指针 */
        node->prev->next = node->next;  /* 前节点的后继指向后节点 */
        node->next->prev = node->prev;  /* 后节点的前驱指向前节点 */
        
        /* 如果删除的是头节点，需要更新头指针 */
        if (node == list->head) {
            list->head = node->next;  /* 头指针指向下一个节点 */
        }
    }
    
    /* 释放节点数据内存 */
    if (node->data != NULL) {
        free(node->data);  /* 释放数据 */
    }
    
    /* 释放节点结构体内存 */
    free(node);
    
    /* 减少节点计数 */
    list->count--;
    
    return SUCCESS;  /* 移除成功 */
}

/**
 * @brief 获取链表的第一个节点（头节点）
 * 
 * @param list 目标链表指针
 * @return ListNode* 返回头节点指针，空链表返回NULL
 */
ListNode* list_get_first(DoubleList *list)
{
    /* 检查链表指针和头节点是否有效 */
    if (list == NULL || list->head == NULL) {
        return NULL;  /* 空链表，返回NULL */
    }
    
    return list->head;  /* 返回头节点 */
}

/**
 * @brief 获取链表的最后一个节点（尾节点）
 * 
 * 在循环链表中，尾节点是头节点的前驱节点
 * 
 * @param list 目标链表指针
 * @return ListNode* 返回尾节点指针，空链表返回NULL
 */
ListNode* list_get_last(DoubleList *list)
{
    /* 检查链表指针和头节点是否有效 */
    if (list == NULL || list->head == NULL) {
        return NULL;  /* 空链表，返回NULL */
    }
    
    /* 在循环链表中，头节点的前驱就是尾节点 */
    return list->head->prev;
}

/**
 * @brief 获取指定节点的下一个节点
 * 
 * @param list 目标链表指针
 * @param node 当前节点指针
 * @return ListNode* 返回下一个节点指针
 */
ListNode* list_get_next(DoubleList *list, ListNode *node)
{
    /* 检查参数有效性 */
    if (list == NULL || node == NULL || list->head == NULL) {
        return NULL;  /* 参数无效，返回NULL */
    }
    
    return node->next;  /* 返回后继节点 */
}

/**
 * @brief 获取指定节点的上一个节点
 * 
 * @param list 目标链表指针
 * @param node 当前节点指针
 * @return ListNode* 返回上一个节点指针
 */
ListNode* list_get_prev(DoubleList *list, ListNode *node)
{
    /* 检查参数有效性 */
    if (list == NULL || node == NULL || list->head == NULL) {
        return NULL;  /* 参数无效，返回NULL */
    }
    
    return node->prev;  /* 返回前驱节点 */
}

/**
 * @brief 获取链表中的节点数量
 * 
 * @param list 目标链表指针
 * @return int 返回节点数量，空链表返回0
 */
int list_get_count(DoubleList *list)
{
    /* 检查链表指针是否有效 */
    if (list == NULL) {
        return 0;  /* 空指针，返回0 */
    }
    
    return list->count;  /* 返回节点计数 */
}

/**
 * @brief 判断链表是否为空
 * 
 * @param list 目标链表指针
 * @return int 空链表返回TRUE，非空返回FALSE
 */
int list_is_empty(DoubleList *list)
{
    /* 检查链表指针和头节点 */
    if (list == NULL || list->head == NULL) {
        return TRUE;  /* 空链表 */
    }
    
    return FALSE;  /* 非空链表 */
}

/**
 * @brief 在链表中查找指定数据
 * 
 * 使用比较函数遍历链表查找匹配的节点
 * 
 * @param list 目标链表指针
 * @param data 要查找的数据指针
 * @param compare 比较函数指针，返回0表示匹配
 * @return ListNode* 返回找到的节点指针，未找到返回NULL
 */
ListNode* list_find(DoubleList *list, void *data, int (*compare)(void*, void*))
{
    /* 检查参数有效性 */
    if (list == NULL || list->head == NULL || compare == NULL) {
        return NULL;  /* 参数无效，返回NULL */
    }
    
    /* 从头节点开始遍历 */
    ListNode *current = list->head;
    int i;  /* 循环计数器 */
    
    /* 遍历链表中的所有节点 */
    for (i = 0; i < list->count; i++) {
        /* 使用比较函数检查是否匹配 */
        if (compare(current->data, data) == 0) {
            return current;  /* 找到匹配节点，返回节点指针 */
        }
        /* 移动到下一个节点 */
        current = current->next;
    }
    
    return NULL;  /* 未找到匹配节点 */
}

/**
 * @brief 对链表进行排序
 * 
 * 使用冒泡排序算法对链表数据进行排序
 * 
 * @param list 目标链表指针
 * @param compare 比较函数指针，返回正数表示a>b
 */
void list_sort(DoubleList *list, int (*compare)(void*, void*))
{
    /* 检查参数有效性，少于2个节点无需排序 */
    if (list == NULL || list->head == NULL || compare == NULL || list->count < 2) {
        return;  /* 无需排序 */
    }
    
    int swapped;      /* 交换标志，用于判断是否发生交换 */
    ListNode *ptr1;   /* 当前比较的节点指针 */
    ListNode *lptr = NULL;  /* 最后一个已排序节点的指针 */
    
    /* 使用冒泡排序算法 */
    do {
        swapped = 0;        /* 重置交换标志 */
        ptr1 = list->head;  /* 从头节点开始 */
        
        int i;  /* 循环计数器 */
        
        /* 遍历未排序部分的节点 */
        for (i = 0; i < list->count - 1; i++) {
            /* 比较相邻节点的数据 */
            if (compare(ptr1->data, ptr1->next->data) > 0) {
                /* 前一个节点大于后一个节点，交换数据指针 */
                void *temp = ptr1->data;
                ptr1->data = ptr1->next->data;
                ptr1->next->data = temp;
                swapped = 1;  /* 标记发生了交换 */
            }
            /* 移动到下一个节点 */
            ptr1 = ptr1->next;
        }
        
        /* 更新最后一个已排序节点 */
        lptr = ptr1;
        
    } while (swapped);  /* 如果发生了交换，继续排序 */
}

/**
 * @brief 反转链表
 * 
 * 将链表中所有节点的顺序反转
 * 
 * @param list 目标链表指针
 */
void list_reverse(DoubleList *list)
{
    /* 检查参数有效性，少于2个节点无需反转 */
    if (list == NULL || list->head == NULL || list->count < 2) {
        return;  /* 无需反转 */
    }
    
    /* 从头节点开始遍历 */
    ListNode *current = list->head;
    int i;  /* 循环计数器 */
    
    /* 遍历所有节点，交换每个节点的前驱和后继指针 */
    for (i = 0; i < list->count; i++) {
        /* 保存当前节点的后继指针 */
        ListNode *temp = current->next;
        
        /* 交换前驱和后继指针 */
        current->next = current->prev;  /* 后继指针改为指向原前驱 */
        current->prev = temp;           /* 前驱指针改为指向原后继 */
        
        /* 移动到原后继节点（现在是前驱） */
        current = temp;
    }
    
    /* 更新头指针，指向原来的第二个节点 */
    list->head = list->head->next;
}
