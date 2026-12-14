#ifndef STUDENT_LINK_H
#define STUDENT_LINK_H

typedef struct fail_node
{
    int student_id;
    struct fail_node *next;
}fail_node_t;

typedef struct
{
    fail_node_t *head;
    int count;
}fail_list_t;

int fail_init(fail_list_t *list);
int fail_destroy(fail_list_t *list);
int fail_add(fail_list_t *list, int student_id);
int fail_remove(fail_list_t *list, int student_id);
int fail_find(const fail_list_t *list, int student_id);
void fail_display(const fail_list_t *list);

#endif












