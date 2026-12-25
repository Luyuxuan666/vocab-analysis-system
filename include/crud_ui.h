#ifndef CRUD_UI_H
#define CRUD_UI_H

#include <stdio.h>

#include "record.h"

/* CRUD 交互函数的执行结果；负数表示调用参数有误，0 表示输入已结束。 */
typedef enum CrudStatus {
    CRUD_STATUS_OK = 1,
    CRUD_STATUS_NOT_FOUND = 2,
    CRUD_STATUS_CANCELLED = 3,
    CRUD_STATUS_INPUT_CLOSED = 0,
    CRUD_STATUS_INVALID_ARGUMENT = -1,
    CRUD_STATUS_OUT_OF_MEMORY = -2,
    CRUD_STATUS_IO_ERROR = -3,
    CRUD_STATUS_ID_EXHAUSTED = -4
} CrudStatus;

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

/*
 * 交互式按编号查询一条记录。
 * 输入 0 取消；空白或非法编号会提示并重新输入；输入结束返回 INPUT_CLOSED。
 * 空表或编号不存在时返回 NOT_FOUND 并输出明确提示。
 */
CrudStatus crud_query_by_id(const Record *head, FILE *in, FILE *out);

/*
 * 交互式新增一条记录：自动分配下一个编号，读取一整行原文（可为空），
 * 计算三项指标并尾插到链表末尾。成功返回 OK；输入结束、内存不足或
 * 编号耗尽时返回相应状态，失败时不改变链表。
 */
CrudStatus crud_add_record(Record **head, FILE *in, FILE *out);

/*
 * 交互式按编号删除记录。
 * 空表或编号不存在时返回 NOT_FOUND；输入 0 取消，输入 y/Y 确认删除，
 * 输入 n/N 或非法确认后重新选择则保留原数据；输入结束返回 INPUT_CLOSED。
 * 只有确认后才调用单链表删除并释放结点。
 */
CrudStatus crud_delete_by_id(Record **head, FILE *in, FILE *out);

/*
 * 交互式修改指定编号记录的原文，允许把原文改为空行。
 * 找到记录后先显示旧内容，成功替换后立即重新计算三项指标；
 * 输入结束、查找失败或替换失败时保留原记录，不留下部分更新。
 */
CrudStatus crud_modify_record(Record *head, FILE *in, FILE *out);

#endif
