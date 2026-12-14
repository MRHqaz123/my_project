#ifndef SEQ_LIST_H
#define SEQ_LIST_H

#include "04student.h"

typedef struct 
{
    student_t *data;
    int length;
    int capacity;
}seq_list_t;

int seq_init(seq_list_t *list);
int seq_destroy(seq_list_t *list);
int seq_insert(seq_list_t *list, const student_t *stu);
int seq_delete(seq_list_t *list, int id, student_t *out);
int seq_update(seq_list_t *list, int id, const student_t *new);
int seq_find_by_id(const seq_list_t *list, int id, student_t *out);
int seq_sort_by_avg(const seq_list_t *list, seq_list_t *sorted_out);
void seq_display(const seq_list_t *list);
int seq_is_empty(const seq_list_t *list);


#endif











