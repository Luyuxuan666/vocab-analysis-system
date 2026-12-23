#ifndef CRUD_UI_H
#define CRUD_UI_H

#include <stdio.h>

#include "record.h"

/*
 * 按统一格式向 out 输出一条记录的全部字段。
 * out 或 record 为空时不做任何输出。
 */
void crud_print_record(FILE *out, const Record *record);

/*
 * 按链表原有顺序输出全部记录。
 * 返回显示的记录条数；空表返回 0 并给出提示；out 为空返回 -1。
 */
int crud_show_all(const Record *head, FILE *out);

#endif
