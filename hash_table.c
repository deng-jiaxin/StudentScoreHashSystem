#include "hash_table.h"

#include <stdlib.h>
#include <string.h>

/* 复制学生信息到新节点 */
static Student *create_student_node(const char *id, const char *name,
                                    const int scores[],
                                    const ScoreStatus status[]) {
    int i;
    Student *node = (Student *)malloc(sizeof(Student));
    if (node == NULL) {
        return NULL;
    }

    strncpy(node->id, id, MAX_ID_LEN);
    node->id[MAX_ID_LEN] = '\0';
    strncpy(node->name, name, MAX_NAME_LEN);
    node->name[MAX_NAME_LEN] = '\0';

    for (i = 0; i < SUBJECT_COUNT; ++i) {
        node->scores[i] = scores[i];
        node->status[i] = status[i];
    }

    node->next = NULL;
    return node;
}

/* 初始化哈希表 */
void init_hash_table(HashTable *table) {
    int i;
    if (table == NULL) {
        return;
    }

    for (i = 0; i < HASH_TABLE_SIZE; ++i) {
        table->buckets[i] = NULL;
    }
    table->size = 0;
}

/* 释放哈希表全部节点 */
void destroy_hash_table(HashTable *table) {
    int i;
    if (table == NULL) {
        return;
    }

    for (i = 0; i < HASH_TABLE_SIZE; ++i) {
        Student *current = table->buckets[i];
        while (current != NULL) {
            Student *next = current->next;
            free(current);
            current = next;
        }
        table->buckets[i] = NULL;
    }
    table->size = 0;
}

/* 使用乘法累加方式计算字符串哈希值 */
unsigned int hash_id(const char *id) {
    unsigned int hash = 0;
    while (*id != '\0') {
        hash = hash * 131u + (unsigned char)(*id);
        ++id;
    }
    return hash % HASH_TABLE_SIZE;
}

/* 按学号查找学生 */
Student *find_student(HashTable *table, const char *id) {
    unsigned int index;
    Student *current;

    if (table == NULL || id == NULL) {
        return NULL;
    }

    index = hash_id(id);
    current = table->buckets[index];

    while (current != NULL) {
        if (strcmp(current->id, id) == 0) {
            return current;
        }
        current = current->next;
    }

    return NULL;
}

/* 向哈希表插入学生结点 */
int insert_student(HashTable *table, const char *id, const char *name,
                   const int scores[], const ScoreStatus status[]) {
    unsigned int index;
    Student *node;

    if (table == NULL || id == NULL || name == NULL || scores == NULL ||
        status == NULL) {
        return 0;
    }

    if (find_student(table, id) != NULL) {
        return 0;
    }

    node = create_student_node(id, name, scores, status);
    if (node == NULL) {
        return 0;
    }

    index = hash_id(id);
    node->next = table->buckets[index];
    table->buckets[index] = node;
    table->size++;

    return 1;
}

/* 修改一个学生的指定科目成绩 */
int update_student_scores(HashTable *table, const char *id,
                          const int scores[], const ScoreStatus status[],
                          const int modify_flags[]) {
    int i;
    Student *student = find_student(table, id);

    if (student == NULL || scores == NULL || status == NULL ||
        modify_flags == NULL) {
        return 0;
    }

    for (i = 0; i < SUBJECT_COUNT; ++i) {
        if (modify_flags[i]) {
            student->scores[i] = scores[i];
            student->status[i] = status[i];
        }
    }

    return 1;
}

/* 判断成绩状态是否异常 */
int is_abnormal_status(ScoreStatus status) {
    return status == SCORE_ABSENT || status == SCORE_ILLEGAL;
}

/* 打印成绩状态和值 */
static void print_score_item(int score, ScoreStatus status) {
    if (status == SCORE_VALID) {
        printf("%d", score);
    } else if (status == SCORE_ABSENT) {
        printf("缺考");
    } else {
        printf("非法(%d)", score);
    }
}

/* 打印单个学生详细信息 */
void print_student(const Student *student) {
    int i;
    if (student == NULL) {
        printf("学生信息不存在。\n");
        return;
    }

    printf("学号: %s\n", student->id);
    printf("姓名: %s\n", student->name);
    for (i = 0; i < SUBJECT_COUNT; ++i) {
        printf("科目%d: ", i + 1);
        print_score_item(student->scores[i], student->status[i]);
        printf("\n");
    }
}

/* 打印单个桶内的链表结构 */
static void print_bucket_chain(Student *head) {
    Student *current = head;
    while (current != NULL) {
        printf("[%s,%s]", current->id, current->name);
        if (current->next != NULL) {
            printf(" -> ");
        }
        current = current->next;
    }
}

/* 可视化展示哈希表各桶内容 */
void display_hash_table(HashTable *table) {
    int i;
    int conflict_buckets = 0;
    int max_chain = 0;

    if (table == NULL) {
        return;
    }

    printf("========== 哈希表可视化 ==========\n");
    for (i = 0; i < HASH_TABLE_SIZE; ++i) {
        int chain_len = 0;
        Student *current = table->buckets[i];
        printf("桶[%02d]: ", i);
        if (current == NULL) {
            printf("NULL");
        } else {
            print_bucket_chain(current);
            while (current != NULL) {
                chain_len++;
                current = current->next;
            }
        }
        if (chain_len > 1) {
            conflict_buckets++;
        }
        if (chain_len > max_chain) {
            max_chain = chain_len;
        }
        printf("  (链长=%d)\n", chain_len);
    }
    printf("总学生数: %d\n", table->size);
    printf("发生冲突的桶数: %d\n", conflict_buckets);
    printf("最大链长: %d\n", max_chain);
}

/* 返回哈希表中的学生数 */
int get_student_count(HashTable *table) {
    if (table == NULL) {
        return 0;
    }
    return table->size;
}

/* 收集所有学生指针，供排序和统计使用 */
int collect_students(HashTable *table, Student *array[], int max_count) {
    int i;
    int count = 0;
    if (table == NULL || array == NULL || max_count <= 0) {
        return 0;
    }

    for (i = 0; i < HASH_TABLE_SIZE; ++i) {
        Student *current = table->buckets[i];
        while (current != NULL && count < max_count) {
            array[count++] = current;
            current = current->next;
        }
    }
    return count;
}
