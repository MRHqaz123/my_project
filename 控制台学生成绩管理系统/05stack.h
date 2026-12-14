#ifndef STACK_H
#define STACK_H

typedef enum
{
    OP_ADD = 1,
    OP_DEL = 2,
    OP_MOD = 3
}op_type_t;


typedef struct
{
    op_type_t type;
    student_t old_data;
    int index;
}undo_item_t;

typedef struct
{
    undo_item_t items[20];
    int top;
}undo_stack_t;

int undo_init(undo_stack_t *stack);
int undo_push(undo_stack_t *stack, op_type_t type, const student_t *data, int index);
int undo_pop(undo_stack_t *stack, undo_item_t *out);
int undo_peek(const undo_stack_t *stack, undo_item_t *out);
int undo_is_empty(const undo_stack_t *stack);
int undo_is_full(const undo_stack_t *stack);

#endif
















