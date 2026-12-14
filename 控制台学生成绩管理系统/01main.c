#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "02seq_list.h"
#include "03student_link.h"
#include "04student.h"
#include "05stack.h"
#include "06common.h"

//  seq_list
// 初始化顺序表  容量为10
int seq_init(seq_list_t *list)
{
    if(list == NULL)   // 传入的是一个结构体指针，不必再分配内存
    {
        return -ENOMEM;
    }
    
    list->length = 0;     // 初始化长度为0
    list->capacity = 10;  // 默认初始容量为10

    // 为data分配内存，大小为 capacity 个 student_t 类型的大小
    list->data = (student_t *)malloc(list->capacity * sizeof(student_t)); 

    if(list->data != NULL)
    {
        return 0;
    }

    free(list->data);
    return -ENOMEM;
}

// 销毁顺序表
int seq_destroy(seq_list_t *list)
{
    if(list != NULL)
    {
        free(list->data);
        list->data = NULL;
        list->length = 0;
        list->capacity = 0;
        return 0;
    }
    // 释放data的内存后，要重置结构体的成员
    
    return -ENOMEM;
}

/* realloc 会将原内存中的数据自动复制到扩容后的内存，如果原本的内存后
 有足够的空间扩展，那么会在原内存上直接扩展，新的指针和原指针指向同一块内存
 如果不够会自动寻找一块足够大的内存空间，将原有数据复制到新扩容的空间
 并且会自动将原内存释放，不需要手动释放内存空间*/

// 按学号升序插入
int seq_insert(seq_list_t *list, const student_t *stu)
{
    if(list == NULL || stu == NULL)
        return -ENOMEM;

    // 判断 长度是否大于等于容量，如果成立则说明内存已满。需要realloc进行扩容
    if(list->length >= list->capacity)
    {
        int new_capacity = list->capacity * 2;
        student_t *newdata = (student_t *)realloc(list->data, 
                                          sizeof(student_t) * new_capacity);
        if(newdata == NULL)
        {
            return -ENOMEM;
        }
        list->data = newdata; 
        list->capacity = new_capacity;    
    }  

    student_t temp;
    if(!seq_find_by_id(list, stu->id, &temp))
    {
        printf("重复插入！\n");
        return -ENOMEM;
    }

    int i = list->length - 1;

    // 只要比id大的数，就往后移一位，碰到比id小的数，id补上空出来的位置
    // 如果输入的id是最大的数就补充到最后data[i+1]
    while(i >= 0 && list->data[i].id >= stu->id)
    {
        list->data[i+1] = list->data[i];
        
        i--;
    }

    list->data[i+1] = *stu;
    list->length++;
    
    return 0;
}

// 按学号删除
int seq_delete(seq_list_t *list, int id, student_t *out)
{
    if(list == NULL || id < 0 || out == NULL) return -ENOMEM;

    for(int i=0; i<list->length; i++)
    {
        if(list->data[i].id == id)
        {
            *out = list->data[i];

            for(int j=i; j<list->length-1; j++)
            {
                list->data[j] = list->data[j+1];
            }
            list->length--;
            return 0;
        }
    }
    return -ENOMEM;
}

// 修改学生信息
int seq_update(seq_list_t *list, int id, const student_t *new)
{
    if(list != NULL && id >= 0 && new != NULL)
    {
        for(int i=0; i<list->length; i++)
        {
            if(list->data[i].id == id)
            {
                list->data[i] = *new;
                return 0;
            }
        }
    }
    return -ENOMEM;
}

// 生成平均分降序副本，主存储保持学号升序
int seq_sort_by_avg(const seq_list_t *list, seq_list_t *sorted_out)
{
    if(list == NULL || sorted_out == NULL) return -ENOMEM;

    // sorted_out是被传入的，说明已经分配内存了，需要分配内存的是里面的data，因为不清楚capacity的大小
    sorted_out->data = (student_t *)malloc(sizeof(student_t) * list->capacity);

    if(sorted_out->data == NULL) return -ENOMEM;

    sorted_out->length = list->length;
    sorted_out->capacity = list->capacity;

    for(int i=0; i<sorted_out->length; i++)
    {
        sorted_out->data[i] = list->data[i];
    }
    
    for(int i=0; i<list->length-1; i++)
    {
        for(int j=0; j<list->length-1-i; j++)
        {
            if(sorted_out->data[j].avg < sorted_out->data[j+1].avg)
            {
                student_t temp = sorted_out->data[j];
                sorted_out->data[j] = sorted_out->data[j+1];
                sorted_out->data[j+1] = temp;
            } 
        }
    }
    return 0;
}

// 根据ID二分法查找
int seq_find_by_id(const seq_list_t *list, int id, student_t *out)
{
    if(list == NULL || out == NULL)
    {
        return -ENOMEM;
    }

    int left = 0;
    int right = list->length - 1;
    while(left <= right)
    {
        int mid = (left + right) / 2;
        if(list->data[mid].id == id)
        {
            *out = list->data[mid];
            return 0;
        }
        else if(list->data[mid].id < id)
        {
            left = mid + 1;
        }
        else
        {
            right = mid - 1;
        }
    }

    return -ENOMEM;
}

// 判断顺序表是否为空
int seq_is_empty(const seq_list_t *list)
{
    if(list->length == 0)
        return 0;
    else
        return -EFULL;
}

// 打印所有学生
void seq_display(const seq_list_t *list)
{
    for(int i=0; i<list->length; i++)
    {
        printf("ID: %d\n", list->data[i].id);
        printf("姓名：%s\n", list->data[i].name);
        printf("各科成绩为：\n");
        printf("语文 数学 英语 物理 化学\n");
        for(int j=0; j<5; j++)
        {
            printf("%d ", list->data[i].scores[j]);
        }
        printf("\n");
        printf("平均成绩为：%.2f\n", list->data[i].avg);
        printf("\n");
    }
}

// seq_list

// student
student_t student_init(int id, const char name[], int scores[])
{
    student_t student;
    student.id = id;
    strcpy(student.name, name);
    
    int sum = 0;
    for(int i= 0; i<5; i++)
    {
        student.scores[i] = scores[i];  // 通过循环给数组元素赋值
        sum += student.scores[i];
    }
    student.avg = sum / 5.0f;

    return student;
}


// student

// student_link
// 初始化链表
int fail_init(fail_list_t *list)
{
    if(list != NULL)
    {
        list->count = 0;
        list->head = (fail_node_t *)malloc(sizeof(fail_node_t));
        if(list->head == NULL)
            return -ENOMEM;
        
        list->head->student_id = 0;
        list->head->next =NULL;
        return 0;
    }
    return -ENOMEM;
}

// 销毁链表
int fail_destroy(fail_list_t *list)
{
    if(list != NULL)
    {
        while(list->head->next != NULL)
        {
            fail_node_t *temp = list->head->next;
            list->head->next = temp->next;
            free(temp);
        }
        list->count = 0;
        free(list->head);
        list->head = NULL;  // 释放内存后要将指针置空
        return 0;
    }
    return -ENOMEM;
}

// 添加补考学生节点  头插
int fail_add(fail_list_t *list, int student_id)
{
    if(list == NULL || student_id < 0) return -1;
    fail_node_t *new_node = (fail_node_t *)malloc(sizeof(fail_node_t));
    if(new_node == NULL) 
    {
        free(new_node);
        return -ENOMEM;
    }
    new_node->student_id = student_id;
    new_node->next = list->head->next;
    list->head->next = new_node;

    list->count++;
    return 0;
}

// 移除目标节点
int fail_remove(fail_list_t *list, int student_id)
{
    if(list != NULL && student_id >= 0)
    {
        fail_node_t *prev = list->head;
        fail_node_t *curr = list->head->next;
        while(curr != NULL)
        {
            if(curr->student_id == student_id)
            {
                prev->next = curr->next;
                free(curr);
                list->count--;
                return 0;
            }
            prev = curr;
            curr = curr->next;
        }
    }
    return -ENOMEM;
}

// 寻找补考链表中的目标节点
int fail_find(const fail_list_t *list, int student_id)
{
    if(list != NULL && student_id >= 0)
    {
        fail_node_t *temp = list->head->next;

        while(temp != NULL)
        {
            if(temp->student_id == student_id)
            {
                return 0;
            }
            
            temp = temp->next;
        }
    }
    return -ENOMEM;
} 

// 打印补考链表学生
void fail_display(const fail_list_t *list)
{
    if(list != NULL)
    {
        fail_node_t *temp = list->head->next;
        
        int i = 1;
        
        printf("补考学生学号如下：\n");
        
        while(temp != NULL)
        {
            printf("%d. %d\n", i, temp->student_id);
            
            i++;
            temp = temp->next;
        }
        return ;
    }
    return ;
}

//student_link


// stack
// 初始化 撤销栈
int undo_init(undo_stack_t *stack)
{
    if(stack != NULL)
    {
        stack->top = -1;
        for(int i=0; i<20; i++)
        {
            stack->items[i].type = 0;
            memset(&stack->items[i].old_data, 0, sizeof(student_t));          
            stack->items[i].index = 0;            
        }
        return 0;
    }

    return -ENOMEM;
}

// 判断栈是否为空
int undo_is_empty(const undo_stack_t *stack)
{
    if(stack->top == -1)
        return 0;
    else
        return -EFULL;
}

// 判断栈是否已满
int undo_is_full(const undo_stack_t *stack)
{
    if(stack->top == 19)
        return 0;
    else
        return -EFULL;
}

// 入栈
int undo_push(undo_stack_t *stack, op_type_t type, const student_t *data, int index)
{
    if(stack != NULL && data != NULL )
    {
        if(!undo_is_full(stack)) return -ENOMEM; // 判断是否栈满

        stack->top++;

        stack->items[stack->top].type = type;
        stack->items[stack->top].old_data = *data;
        stack->items[stack->top].index = index;

        return 0;
    }   
    return -ENOMEM;
}

// 出栈
int undo_pop(undo_stack_t *stack, undo_item_t *out)
{
    if(stack != NULL && out != NULL)
    {
        if(!undo_is_empty(stack)) return -1;

        out->type = stack->items[stack->top].type;
        out->old_data = stack->items[stack->top].old_data;
        out->index = stack->items[stack->top].index;

        stack->top--;
        return 0;
    }
    return -ENOMEM;
}

// peek 只查看栈顶，不出栈
int undo_peek(const undo_stack_t *stack, undo_item_t *out)
{
if(stack != NULL && out != NULL)
    {
        if(!undo_is_empty(stack)) return -ENOMEM;

        out->type = stack->items[stack->top].type;
        out->old_data = stack->items[stack->top].old_data;
        out->index = stack->items[stack->top].index;

        return 0;
    }
    return -ENOMEM;
}

// stack


void print_menu(void)
{
    printf("1. 添加学生（输入学号、姓名、5门成绩，自动计算平均分）\n");
    printf("2. 删除学生（输入学号，删除后自动加入补考名单）\n");
    printf("3. 修改学生信息（输入学号，修改姓名或成绩，重新计算平均分）\n");
    printf("4. 查找学生（按学号，显示完整信息）\n");
    printf("5. 显示所有学生（按平均分降序排列，基于副本排序，不改动主存储）\n");
    printf("6. 显示补考名单（仅学号列表）\n");
    printf("7. 撤销上一步操作（撤销添加/删除/修改，最多20步）\n");
    printf("8. 退出\n");
}


int main()
{
    seq_list_t list;
    fail_list_t link;
    undo_stack_t stack;

    seq_init(&list);
    fail_init(&link);
    undo_init(&stack);

    int choice;
    
    while(1)
    {
        printf("\n\n");
        print_menu();
        printf("请选择功能：");

        if((scanf("%d", &choice) != 1))
        {
            while(getchar() != '\n');
            printf("输入错误，请重新输入:");
        
            continue;
        }

        if(choice == 1)  // 添加学生
        {
            student_t stu;
            
            printf("请输入添加学生学号：");
            int ID = 0;
            scanf("%d", &ID);
            
            printf("请输入学生名字：");
            char name[100];
            scanf("%s", name);

            printf("请输入学生5门成绩(用空格隔开):");
            int scores[5] = {0};
            for(int i=0; i<5; i++)
                {
                    scanf("%d", &scores[i]);
                }
         
            stu = student_init(ID, name, scores);

            if(seq_insert(&list, &stu) == 0)
            {
                undo_push(&stack, OP_ADD, &stu, ID);
                printf("学生 %s 添加成功", stu.name);

                while(getchar() != '\n');

                continue;
            }
            else
            {
                printf("添加失败，学号重复或容量不足");
                
                while(getchar() != '\n');

                continue;
            }
        }

        else if(choice == 2) // 删除学生
        {
            int ID;
            printf("请输入删除学生ID: ");
            scanf("%d", &ID);
            while(getchar() != '\n');

            student_t delete_stu;
            if(seq_find_by_id(&list, ID, &delete_stu) == 0)
            {
                if(seq_delete(&list, ID, &delete_stu) == 0)
                {
                    int hasfail = 0;
                
                    for(int i=0; i<5; i++)
                    {
                        if(delete_stu.scores[i] < 60)
                        {
                            hasfail = 1;
                            break;
                        }
                    }

                    if(hasfail == 1)
                    {
                        fail_add(&link, ID);
                    }
                    undo_push(&stack, OP_DEL, &delete_stu, ID);
                    printf("学号 %d 学生删除成功\n", ID);
                    
                    while(getchar() != '\n');

                    continue;
                }
                else
                {
                    while(getchar() != '\n');

                    printf("删除失败！\n");
                }
            }
            else
            {
                while(getchar() != '\n');
                printf("学号不存在!\n");
            }
            continue;
        }

        else if(choice == 3) // 修改学生信息
        {
            int ID;
            printf("请输入要修改的学生ID：");
            scanf("%d", &ID);

            student_t modify_stu;

            if(seq_find_by_id(&list, ID, &modify_stu) == 0)
            {
                undo_push(&stack, OP_MOD, &modify_stu, ID);

                if(seq_delete(&list, ID, &modify_stu) == 0)
                {
                    char name[100];
                    int scores[5];

                    printf("请输入要修改的姓名：");
                    scanf("%s", name);

                    printf("请输入5门成绩: ");
                    for(int i=0; i<5; i++)
                    {
                        scanf("%d", &scores[i]);
                    }

                    modify_stu = student_init(ID, name, scores);

                    if(seq_insert(&list, &modify_stu) == 0)
                    {
                        printf("修改成功!\n");
                     
                        while(getchar() != '\n');
                     
                        continue;
                    }
                    else
                    {
                        printf("修改失败!请重试\n");
                       
                        while(getchar() != '\n');

                        continue;
                    }

                }
                else
                {
                    printf("删除失败，请重试\n");
                    
                    while(getchar() != '\n');
                    
                    continue;
                }
                
            }
            else
            {
                printf("未找到该学号\n");

                while(getchar() != '\n');
               
                continue;
            }
        
        
        }

        else if(choice == 4) // 查找学生
        {
            int ID = 0;
            printf("请输入要查找学生学号：");
            scanf("%d", &ID);

            student_t stu;

            if(seq_find_by_id(&list, ID, &stu) == 0)
            {
                printf("该学生信息如下：\n");

                printf("学号：%d\n", ID);

                printf("姓名：%s\n", stu.name);

                printf("5门成绩：");
                for(int i=0; i<5; i++)
                {
                    printf("%d ", stu.scores[i]);
                }
                printf("\n");

                while(getchar() != '\n');

                continue;

            }
            else
            {
                printf("该学号学生不存在！请重试");

                while(getchar() != '\n');

                continue;
            }
        }

        else if(choice == 5) // 显示所有学生
        {
            seq_list_t sort_stu;

            if(seq_sort_by_avg(&list, &sort_stu) == 0)
            {
                seq_display(&sort_stu);
                seq_destroy(&sort_stu);
                continue;
            }
            else
            {
                printf("失败，请重试！\n");

                while(getchar() != '\n');

                continue;
            }

        }

        else if(choice == 6) // 显示补考名单
        {
            fail_display(&link);

            while(getchar() != '\n');

            continue;
        }

        else if(choice == 7) // 撤销上一步操作
        {
            undo_item_t item;

            if(undo_pop(&stack, &item) == 0)
            {
                if(item.type == OP_ADD)
                {
                    seq_delete(&list, item.old_data.id, &item.old_data);
                }
                else if(item.type == OP_DEL)
                {
                    seq_insert(&list, &item.old_data);
                    fail_remove(&link, item.old_data.id);
                }
                else if(item.type == OP_MOD)
                {
                    seq_update(&list, item.old_data.id,&item.old_data);
                }

                while(getchar() != '\n');

                continue;

            }
            else
            {
                printf("操作失败，请重试!\n");

                while(getchar() != '\n');

                continue;
            }
        }

        else if(choice == 8) // 退出
        {
            break;
        }

    }
 
    seq_destroy(&list);
    fail_destroy(&link);
    return 0;
}
