#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "student.h"

typedef struct HashTable {
    Student *buckets[HASH_TABLE_SIZE];
    int size;
} HashTable;

/* 初始化哈希表 */
void init_hash_table(HashTable *table);

/* 释放哈希表全部节点 */
void destroy_hash_table(HashTable *table);

/* 计算字符串学号的哈希值 */
unsigned int hash_id(const char *id);

/* 向哈希表插入学生，成功返回1，学号重复返回0 */
int insert_student(HashTable *table, const char *id, const char *name,
                   const int scores[], const ScoreStatus status[]);

/* 按学号查找学生，找到返回结点指针，找不到返回NULL */
Student *find_student(HashTable *table, const char *id);

/* 修改学生成绩，成功返回1，失败返回0 */
int update_student_scores(HashTable *table, const char *id,
                          const int scores[], const ScoreStatus status[],
                          const int modify_flags[]);

/* 打印单个学生信息 */
void print_student(const Student *student);

/* 打印哈希表桶结构和冲突情况 */
void display_hash_table(HashTable *table);

/* 返回哈希表中学生总数 */
int get_student_count(HashTable *table);

/* 将哈希表中全部学生指针提取到数组中，返回实际数量 */
int collect_students(HashTable *table, Student *array[], int max_count);

/* 判断某个成绩状态是否异常 */
int is_abnormal_status(ScoreStatus status);

#endif
