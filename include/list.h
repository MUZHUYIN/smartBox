/**
 * @file list.h
 * @brief 双向循环链表模块头文件
 * 
 * 本文件定义了带头节点的双向循环链表数据结构和函数接口。
 * 
 * 数据结构特点：
 * - 带头节点：简化边界条件处理
 * - 双向：支持前向和后向遍历
 * - 循环：尾节点的 next 指向头节点
 * - 通用：使用 void* 存储任意类型数据
 * 
 * 使用方法：
 * 1. 调用 list_create() 创建链表
 * 2. 使用 list_insert_head/tail() 插入数据
 * 3. 使用 list_get_first/next/prev() 遍历
 * 4. 使用完毕后调用 list_destroy() 销毁
 */

#ifndef _LIST_H_
#define _LIST_H_

#include "common.h"

/* ==============================================================================
 * 数据结构定义
 * ============================================================================== */

/**
 * @brief 链表节点结构体
 * 
 * 双向链表的节点结构，包含数据指针和前后指针。
 */
typedef struct ListNode {
    void *data;             /* 数据指针 */
                            /* 指向用户数据，由用户管理内存 */
    
    struct ListNode *prev;  /* 前驱节点指针 */
                            /* 指向前一个节点，头节点的 prev 指向尾节点 */
    
    struct ListNode *next;  /* 后继节点指针 */
                            /* 指向后一个节点，尾节点的 next 指向头节点 */
} ListNode;

/**
 * @brief 双向循环链表结构体
 * 
 * 带头节点的双向循环链表，包含头节点指针和节点计数。
 */
typedef struct {
    ListNode *head;     /* 头节点指针 */
                        /* 头节点不存储有效数据，仅作为链表入口 */
                        /* 空链表时：head->prev = head->next = head */
    
    int count;          /* 节点计数（不包括头节点） */
} DoubleList;

/* ==============================================================================
 * 创建和销毁函数
 * ============================================================================== */

/**
 * @brief 创建链表
 * 
 * 创建一个带头节点的空双向循环链表。
 * 
 * @return 成功返回链表指针，失败返回 NULL
 */
DoubleList* list_create(void);

/**
 * @brief 销毁链表
 * 
 * 释放链表所有节点和链表结构体本身。
 * 注意：不会释放节点中存储的数据，需要用户自行管理。
 * 
 * @param list 指向 DoubleList 结构体的指针
 */
void list_destroy(DoubleList *list);

/**
 * @brief 清空链表
 * 
 * 删除链表中所有数据节点，保留头节点。
 * 如果提供 free_func，会调用它来释放数据内存。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @param free_func 释放数据的函数指针，NULL 表示不释放数据
 */
void list_clear(DoubleList *list, void (*free_func)(void*));

/* ==============================================================================
 * 插入和删除函数
 * ============================================================================== */

/**
 * @brief 在链表头部插入节点
 * 
 * 在头节点之后插入新节点，新节点成为第一个数据节点。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @param data 要插入的数据指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int list_insert_head(DoubleList *list, void *data);

/**
 * @brief 在链表尾部插入节点
 * 
 * 在链表末尾插入新节点，新节点成为最后一个数据节点。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @param data 要插入的数据指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int list_insert_tail(DoubleList *list, void *data);

/**
 * @brief 删除指定节点
 * 
 * 从链表中删除指定节点，释放节点内存。
 * 注意：不会释放节点中存储的数据。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @param node 要删除的节点指针
 * @return 成功返回 SUCCESS，失败返回 FAILURE
 */
int list_remove(DoubleList *list, ListNode *node);

/* ==============================================================================
 * 遍历函数
 * ============================================================================== */

/**
 * @brief 获取第一个数据节点
 * 
 * 返回链表中第一个数据节点（头节点的下一个）。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @return 第一个数据节点指针，空链表返回 NULL
 */
ListNode* list_get_first(DoubleList *list);

/**
 * @brief 获取最后一个数据节点
 * 
 * 返回链表中最后一个数据节点（头节点的前一个）。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @return 最后一个数据节点指针，空链表返回 NULL
 */
ListNode* list_get_last(DoubleList *list);

/**
 * @brief 获取下一个节点
 * 
 * 返回指定节点的下一个节点。
 * 如果当前节点是最后一个数据节点，返回 NULL（而不是头节点）。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @param node 当前节点指针
 * @return 下一个数据节点指针，没有下一个返回 NULL
 */
ListNode* list_get_next(DoubleList *list, ListNode *node);

/**
 * @brief 获取上一个节点
 * 
 * 返回指定节点的上一个节点。
 * 如果当前节点是第一个数据节点，返回 NULL（而不是头节点）。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @param node 当前节点指针
 * @return 上一个数据节点指针，没有上一个返回 NULL
 */
ListNode* list_get_prev(DoubleList *list, ListNode *node);

/* ==============================================================================
 * 查询函数
 * ============================================================================== */

/**
 * @brief 获取节点数量
 * 
 * 返回链表中数据节点的数量。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @return 节点数量
 */
int list_get_count(DoubleList *list);

/**
 * @brief 检查链表是否为空
 * 
 * 判断链表中是否有数据节点。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @return 空链表返回 TRUE，非空返回 FALSE
 */
int list_is_empty(DoubleList *list);

/**
 * @brief 查找节点
 * 
 * 使用比较函数在链表中查找匹配的数据。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @param data 要查找的数据
 * @param compare 比较函数，返回 0 表示匹配
 * @return 匹配的节点指针，未找到返回 NULL
 */
ListNode* list_find(DoubleList *list, void *data, int (*compare)(void*, void*));

/* ==============================================================================
 * 排序和反转函数
 * ============================================================================== */

/**
 * @brief 链表排序
 * 
 * 使用比较函数对链表进行排序（升序）。
 * 
 * @param list 指向 DoubleList 结构体的指针
 * @param compare 比较函数，返回负数表示 a < b
 */
void list_sort(DoubleList *list, int (*compare)(void*, void*));

/**
 * @brief 反转链表
 * 
 * 将链表中的节点顺序反转。
 * 
 * @param list 指向 DoubleList 结构体的指针
 */
void list_reverse(DoubleList *list);

#endif /* _LIST_H_ */
