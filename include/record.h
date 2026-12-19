#ifndef RECORD_H
#define RECORD_H

/* 单链表结点：保存一条文本记录及其统计指标。 */
typedef struct Record {
    int id;
    char *text;
    int upper_count;
    int lower_count;
    int word_count;
    struct Record *next;
} Record;

#endif
