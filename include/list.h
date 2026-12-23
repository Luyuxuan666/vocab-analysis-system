#ifndef LIST_H
#define LIST_H

#include "record.h"

/* 创建结点并复制原文；失败返回 NULL。 */
Record *record_create(int id, const char *text);

/* 释放结点及其独占的原文内存。 */
void record_destroy(Record *record);

/* 安全替换结点正文；成功返回1，失败返回0并保留旧正文。 */
int record_set_text(Record *record, const char *new_text);

/* 把一个已创建的结点接到链表尾部；成功返回1，参数不合法返回0。 */
int list_append(Record **head, Record *node);

/* 按编号查找；找到返回结点地址，找不到返回NULL。 */
Record *list_find_by_id(Record *head, int id);

/* 返回链表中结点的个数。 */
int list_count(const Record *head);

/* 释放整条链表并把头指针置为NULL。 */
void list_free(Record **head);

/* 按编号删除结点；成功返回1，未找到或参数不合法返回0。 */
int list_delete_by_id(Record **head, int id);

/* 返回下一个可用编号（最大编号加1）；空表返回1，编号耗尽返回-1。 */
int list_next_id(const Record *head);

#endif
