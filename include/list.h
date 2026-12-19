#ifndef LIST_H
#define LIST_H

#include "record.h"

/* 创建结点并复制原文；失败返回 NULL。 */
Record *record_create(int id, const char *text);

/* 释放结点及其独占的原文内存。 */
void record_destroy(Record *record);

#endif
