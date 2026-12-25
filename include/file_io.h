#ifndef FILE_IO_H
#define FILE_IO_H

#include <stddef.h>
#include <stdio.h>

#include "record.h"

/* 文件操作返回状态：0成功，正数表示用户取消或输入结束，负数表示错误。 */
typedef enum FileIoStatus {
    FILE_IO_OK = 0,
    FILE_IO_CANCELLED = 1,
    FILE_IO_INPUT_CLOSED = 2,
    FILE_IO_ERR_ARGUMENT = -1,
    FILE_IO_ERR_OPEN = -2,
    FILE_IO_ERR_MEMORY = -3,
    FILE_IO_ERR_FORMAT = -4,
    FILE_IO_ERR_DUPLICATE_ID = -5,
    FILE_IO_ERR_READ = -6,
    FILE_IO_ERR_WRITE = -7
} FileIoStatus;

/*
 * 从 in 动态读取一行（不含换行符），返回以'\0'结尾的缓冲区，调用者free。
 * 正常读到EOF且没有字节时返回NULL、*error=0；内存分配失败返回NULL、*error=1。
 * *length 返回字节数（可为NULL）；同时保留可能嵌入的NUL以便文件格式校验。
 */
char *file_read_line(FILE *in, size_t *length, int *error);

/* 把文件状态码转换为简短英文说明。 */
const char *file_status_message(FileIoStatus status);

/*
 * 数据文件格式：每行一条记录，十进制正整数编号 + 一个TAB + 任意正文。
 * 读取兼容CRLF和末行无换行，保存统一写LF；重复编号、格式错误报告行号。
 * 加载成功后才释放旧链表并替换为 loaded_head；任何失败都不改动原链表。
 * loaded_count返回新记录的条数，error_line返回出错物理行号（从1开始）。
 */
FileIoStatus file_load_records(const char *path, Record **head,
                               int *loaded_count, int *error_line);

/* 按链表当前顺序规范保存；saved_count返回写出的记录条数。 */
FileIoStatus file_save_records(const char *path, const Record *head,
                               int *saved_count);

/*
 * 菜单1：向 out 提示并读取输入文件路径，调用 file_load_records。
 * 空行取消并返回 FILE_IO_CANCELLED；路径处输入结束返回 FILE_IO_INPUT_CLOSED。
 */
FileIoStatus file_load_command(Record **head, FILE *in, FILE *out);

/*
 * 菜单10：向 out 提示并读取输出文件路径，调用 file_save_records。
 * 空行取消；在路径提示处输入结束返回 FILE_IO_INPUT_CLOSED。
 */
FileIoStatus file_save_command(const Record *head, FILE *in, FILE *out);

#endif
