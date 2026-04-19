#include "hash_table.h"

#include <stdlib.h>
#include <string.h>

/* 返回某科成绩所在分数段下标 */
static int get_range_index(int score) {
    if (score < 60) {
        return 0;
    }
    if (score < 70) {
        return 1;
    }
    if (score < 80) {
        return 2;
    }
    if (score < 90) {
        return 3;
    }
    return 4;
}

/* 将统计结果写入输出流 */
static void write_statistics_output(HashTable *table, FILE *out) {
    int i;
    int j;
    int count = get_student_count(table);
    Student **students;
    const char *range_labels[5] = {"0-59", "60-69", "70-79", "80-89", "90-100"};

    if (count == 0) {
        fprintf(out, "当前没有学生数据，无法统计。\n");
        return;
    }

    students = (Student **)malloc(sizeof(Student *) * count);
    if (students == NULL) {
        fprintf(out, "内存分配失败，无法完成统计。\n");
        return;
    }

    count = collect_students(table, students, count);
    fprintf(out, "========== 成绩统计分析 ==========\n");

    for (i = 0; i < SUBJECT_COUNT; ++i) {
        SubjectStats stats;
        int sum = 0;

        stats.average = 0.0;
        stats.highest = -1;
        stats.lowest = 101;
        stats.valid_count = 0;
        stats.absent_count = 0;
        stats.illegal_count = 0;
        for (j = 0; j < 5; ++j) {
            stats.ranges[j] = 0;
        }

        for (j = 0; j < count; ++j) {
            int score = students[j]->scores[i];
            ScoreStatus status = students[j]->status[i];
            if (status == SCORE_VALID) {
                sum += score;
                stats.valid_count++;
                if (score > stats.highest) {
                    stats.highest = score;
                }
                if (score < stats.lowest) {
                    stats.lowest = score;
                }
                stats.ranges[get_range_index(score)]++;
            } else if (status == SCORE_ABSENT) {
                stats.absent_count++;
            } else {
                stats.illegal_count++;
            }
        }

        if (stats.valid_count > 0) {
            stats.average = (double)sum / stats.valid_count;
        } else {
            stats.highest = 0;
            stats.lowest = 0;
        }

        fprintf(out, "科目%d:\n", i + 1);
        fprintf(out, "平均分: %.2f\n", stats.average);
        fprintf(out, "最高分: %d\n", stats.highest);
        fprintf(out, "最低分: %d\n", stats.lowest);
        fprintf(out, "有效成绩人数: %d\n", stats.valid_count);
        fprintf(out, "缺考人数: %d\n", stats.absent_count);
        fprintf(out, "非法成绩人数: %d\n", stats.illegal_count);
        fprintf(out, "分数段统计:\n");
        for (j = 0; j < 5; ++j) {
            fprintf(out, "  %s: %d\n", range_labels[j], stats.ranges[j]);
        }
        fprintf(out, "\n");
    }

    free(students);
}

/* 计算学生总分，异常科目按0分处理 */
int calculate_student_total(const Student *student) {
    int i;
    int total = 0;
    if (student == NULL) {
        return 0;
    }

    for (i = 0; i < SUBJECT_COUNT; ++i) {
        if (student->status[i] == SCORE_VALID) {
            total += student->scores[i];
        }
    }
    return total;
}

/* 比较两个排名条目，用于总分降序排序 */
static int compare_rank_entry(const void *a, const void *b) {
    const RankEntry *ra = (const RankEntry *)a;
    const RankEntry *rb = (const RankEntry *)b;
    if (rb->total_score != ra->total_score) {
        return rb->total_score - ra->total_score;
    }
    return strcmp(ra->student->id, rb->student->id);
}

/* 构建排序后的排名数组 */
static RankEntry *build_rankings(HashTable *table, int *count_ptr) {
    int i;
    int count = get_student_count(table);
    Student **students;
    RankEntry *ranks;

    *count_ptr = 0;
    if (count <= 0) {
        return NULL;
    }

    students = (Student **)malloc(sizeof(Student *) * count);
    ranks = (RankEntry *)malloc(sizeof(RankEntry) * count);
    if (students == NULL || ranks == NULL) {
        free(students);
        free(ranks);
        return NULL;
    }

    count = collect_students(table, students, count);
    for (i = 0; i < count; ++i) {
        ranks[i].student = students[i];
        ranks[i].total_score = calculate_student_total(students[i]);
    }
    qsort(ranks, count, sizeof(RankEntry), compare_rank_entry);

    free(students);
    *count_ptr = count;
    return ranks;
}

/* 将完整排名写入输出流 */
static void write_ranking_output(HashTable *table, FILE *out) {
    int i;
    int count = 0;
    RankEntry *ranks = build_rankings(table, &count);

    if (count == 0 || ranks == NULL) {
        fprintf(out, "当前没有学生数据，无法排名。\n");
        return;
    }

    fprintf(out, "========== 学生成绩排名 ==========\n");
    fprintf(out, "%-6s %-12s %-12s %-8s\n", "名次", "学号", "姓名", "总分");
    for (i = 0; i < count; ++i) {
        fprintf(out, "%-6d %-12s %-12s %-8d\n", i + 1, ranks[i].student->id,
                ranks[i].student->name, ranks[i].total_score);
    }

    free(ranks);
}

/* 将异常学生信息写入输出流 */
static void write_anomaly_output(HashTable *table, FILE *out) {
    int i;
    int j;
    int count = get_student_count(table);
    int has_abnormal = 0;
    Student **students;

    if (count == 0) {
        fprintf(out, "当前没有学生数据，无法进行异常分析。\n");
        return;
    }

    students = (Student **)malloc(sizeof(Student *) * count);
    if (students == NULL) {
        fprintf(out, "内存分配失败，无法完成异常分析。\n");
        return;
    }

    count = collect_students(table, students, count);
    fprintf(out, "========== 异常学生列表 ==========\n");
    for (i = 0; i < count; ++i) {
        int printed_head = 0;
        for (j = 0; j < SUBJECT_COUNT; ++j) {
            if (is_abnormal_status(students[i]->status[j])) {
                if (!printed_head) {
                    fprintf(out, "学号: %s  姓名: %s\n", students[i]->id,
                            students[i]->name);
                    printed_head = 1;
                    has_abnormal = 1;
                }
                if (students[i]->status[j] == SCORE_ABSENT) {
                    fprintf(out, "  科目%d: 缺考\n", j + 1);
                } else {
                    fprintf(out, "  科目%d: 非法成绩(%d)\n", j + 1,
                            students[i]->scores[j]);
                }
            }
        }
    }

    if (!has_abnormal) {
        fprintf(out, "未发现异常学生。\n");
    }

    free(students);
}

/* 在控制台输出成绩统计 */
void show_statistics(HashTable *table) {
    write_statistics_output(table, stdout);
}

/* 在控制台输出完整排名 */
void show_ranking(HashTable *table) {
    write_ranking_output(table, stdout);
}

/* 根据学号查询某个学生排名 */
void query_student_rank(HashTable *table, const char *id) {
    int i;
    int count = 0;
    RankEntry *ranks = build_rankings(table, &count);

    if (count == 0 || ranks == NULL) {
        printf("当前没有学生数据，无法查询排名。\n");
        return;
    }

    for (i = 0; i < count; ++i) {
        if (strcmp(ranks[i].student->id, id) == 0) {
            printf("学号 %s 的学生当前排名为: 第 %d 名，总分: %d\n", id, i + 1,
                   ranks[i].total_score);
            free(ranks);
            return;
        }
    }

    printf("未找到学号为 %s 的学生，无法查询排名。\n", id);
    free(ranks);
}

/* 在控制台输出异常学生列表 */
void show_anomaly_students(HashTable *table) {
    write_anomaly_output(table, stdout);
}

/* 将完整统计报告导出到文件 */
void export_full_report(HashTable *table, FILE *out) {
    if (out == NULL) {
        return;
    }

    write_statistics_output(table, out);
    fprintf(out, "\n");
    write_ranking_output(table, out);
    fprintf(out, "\n");
    write_anomaly_output(table, out);
}
