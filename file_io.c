#include "hash_table.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* 来自 analysis.c 的导出接口声明 */
void export_full_report(HashTable *table, FILE *out);

/* 删除字符串中的换行符 */
static void trim_newline(char *text) {
    size_t len;
    if (text == NULL) {
        return;
    }
    len = strlen(text);
    while (len > 0 &&
           (text[len - 1] == '\n' || text[len - 1] == '\r')) {
        text[len - 1] = '\0';
        len--;
    }
}

/* 删除字符串首尾空白字符 */
static void trim_spaces(char *text) {
    char *start;
    char *end;
    if (text == NULL) {
        return;
    }

    start = text;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }

    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }

    end = text + strlen(text);
    while (end > text && isspace((unsigned char)*(end - 1))) {
        end--;
    }
    *end = '\0';
}

/* 解析单个成绩字符串，支持缺考和非法成绩标记 */
static void parse_score_token(const char *token, int *score, ScoreStatus *status) {
    char *end_ptr;
    long value;
    char temp[INPUT_BUFFER_SIZE];

    if (token == NULL || score == NULL || status == NULL) {
        return;
    }

    strncpy(temp, token, INPUT_BUFFER_SIZE - 1);
    temp[INPUT_BUFFER_SIZE - 1] = '\0';
    trim_spaces(temp);

    if (temp[0] == '\0') {
        *score = -1;
        *status = SCORE_ABSENT;
        return;
    }

    value = strtol(temp, &end_ptr, 10);
    if (*end_ptr != '\0') {
        *score = -9999;
        *status = SCORE_ILLEGAL;
        return;
    }

    if (value == -1) {
        *score = -1;
        *status = SCORE_ABSENT;
    } else if (value < 0 || value > 100) {
        *score = (int)value;
        *status = SCORE_ILLEGAL;
    } else {
        *score = (int)value;
        *status = SCORE_VALID;
    }
}

/* 从文本行中按逗号分割字段 */
static int split_csv_line(char *line, char *fields[], int max_fields) {
    int count = 0;
    char *start = line;
    char *comma;

    while (count < max_fields) {
        comma = strchr(start, ',');
        if (comma != NULL) {
            *comma = '\0';
            fields[count++] = start;
            start = comma + 1;
        } else {
            fields[count++] = start;
            break;
        }
    }

    return count;
}

/* 从 students.txt 读入学生数据 */
int import_students_from_file(HashTable *table, const char *filename) {
    FILE *fp;
    char line[INPUT_BUFFER_SIZE];
    int line_no = 0;
    int success_count = 0;

    if (table == NULL || filename == NULL) {
        return 0;
    }

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("文件打开失败: %s\n", filename);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *fields[2 + SUBJECT_COUNT];
        int field_count;
        int scores[SUBJECT_COUNT];
        ScoreStatus status[SUBJECT_COUNT];
        int i;
        char id[MAX_ID_LEN + 1];
        char name[MAX_NAME_LEN + 1];

        line_no++;
        trim_newline(line);
        trim_spaces(line);

        if (line[0] == '\0') {
            continue;
        }

        field_count = split_csv_line(line, fields, 2 + SUBJECT_COUNT);
        if (field_count < 2 + SUBJECT_COUNT) {
            printf("第 %d 行格式错误，已跳过。\n", line_no);
            continue;
        }

        trim_spaces(fields[0]);
        trim_spaces(fields[1]);
        if (fields[0][0] == '\0' || fields[1][0] == '\0') {
            printf("第 %d 行学号或姓名为空，已跳过。\n", line_no);
            continue;
        }

        strncpy(id, fields[0], MAX_ID_LEN);
        id[MAX_ID_LEN] = '\0';
        strncpy(name, fields[1], MAX_NAME_LEN);
        name[MAX_NAME_LEN] = '\0';

        for (i = 0; i < SUBJECT_COUNT; ++i) {
            parse_score_token(fields[2 + i], &scores[i], &status[i]);
        }

        if (!insert_student(table, id, name, scores, status)) {
            printf("第 %d 行插入失败，可能是学号重复或内存不足。\n", line_no);
        } else {
            success_count++;
        }
    }

    fclose(fp);
    printf("文件导入完成，成功导入 %d 条学生记录。\n", success_count);
    return success_count;
}

/* 将统计结果导出到 report.txt */
int export_report_to_file(HashTable *table, const char *filename) {
    FILE *fp;
    if (table == NULL || filename == NULL) {
        return 0;
    }

    fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("文件打开失败: %s\n", filename);
        return 0;
    }

    export_full_report(table, fp);
    fclose(fp);
    printf("报告已成功导出到 %s\n", filename);
    return 1;
}
