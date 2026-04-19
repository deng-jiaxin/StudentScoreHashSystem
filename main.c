#include "hash_table.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* analysis.c 提供的功能接口声明 */
void show_statistics(HashTable *table);
void show_ranking(HashTable *table);
void query_student_rank(HashTable *table, const char *id);
void show_anomaly_students(HashTable *table);

/* file_io.c 提供的功能接口声明 */
int import_students_from_file(HashTable *table, const char *filename);
int export_report_to_file(HashTable *table, const char *filename);

/* 读取一整行输入 */
static int read_line(char *buffer, int size) {
    size_t len;
    if (fgets(buffer, size, stdin) == NULL) {
        return 0;
    }
    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    }
    return 1;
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

/* 读取整数菜单输入，防止字母输入导致程序异常 */
static int read_int_value(const char *prompt, int *value) {
    char buffer[INPUT_BUFFER_SIZE];
    char *end_ptr;
    long temp;

    printf("%s", prompt);
    if (!read_line(buffer, sizeof(buffer))) {
        return 0;
    }
    trim_spaces(buffer);
    if (buffer[0] == '\0') {
        return 0;
    }

    temp = strtol(buffer, &end_ptr, 10);
    if (*end_ptr != '\0') {
        return 0;
    }

    *value = (int)temp;
    return 1;
}

/* 读取字符串字段 */
static int read_string_value(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    if (!read_line(buffer, size)) {
        return 0;
    }
    trim_spaces(buffer);
    return buffer[0] != '\0';
}

/* 从用户输入中解析一个成绩，交互录入时限制为0到100 */
static int read_valid_score(const char *prompt, int *score, ScoreStatus *status) {
    int value;
    if (!read_int_value(prompt, &value)) {
        return 0;
    }

    if (value < 0 || value > 100) {
        return 0;
    }

    *score = value;
    *status = SCORE_VALID;
    return 1;
}

/* 输出菜单 */
static void print_menu(void) {
    printf("\n");
    printf("========== 学生成绩统计分析系统 ==========\n");
    printf("1. 添加学生\n");
    printf("2. 查询学生\n");
    printf("3. 修改成绩\n");
    printf("4. 成绩统计\n");
    printf("5. 排名查询\n");
    printf("6. 异常分析\n");
    printf("7. 导入文件\n");
    printf("8. 导出报告\n");
    printf("9. 显示哈希表\n");
    printf("0. 退出\n");
}

/* 执行添加学生功能 */
static void handle_add_student(HashTable *table) {
    char id[MAX_ID_LEN + 1];
    char name[MAX_NAME_LEN + 1];
    int scores[SUBJECT_COUNT];
    ScoreStatus status[SUBJECT_COUNT];
    int i;

    if (!read_string_value("请输入学号: ", id, sizeof(id))) {
        printf("输入错误，学号不能为空。\n");
        return;
    }

    if (find_student(table, id) != NULL) {
        printf("学号重复，添加失败。\n");
        return;
    }

    if (!read_string_value("请输入姓名: ", name, sizeof(name))) {
        printf("输入错误，姓名不能为空。\n");
        return;
    }

    for (i = 0; i < SUBJECT_COUNT; ++i) {
        char prompt[64];
        sprintf(prompt, "请输入科目%d成绩(0-100): ", i + 1);
        if (!read_valid_score(prompt, &scores[i], &status[i])) {
            printf("成绩非法，添加失败。\n");
            return;
        }
    }

    if (insert_student(table, id, name, scores, status)) {
        printf("学生信息添加成功。\n");
    } else {
        printf("添加失败，可能是内存不足。\n");
    }
}

/* 执行查询学生功能 */
static void handle_query_student(HashTable *table) {
    char id[MAX_ID_LEN + 1];
    Student *student;

    if (!read_string_value("请输入要查询的学号: ", id, sizeof(id))) {
        printf("输入错误，学号不能为空。\n");
        return;
    }

    student = find_student(table, id);
    if (student == NULL) {
        printf("学生不存在。\n");
        return;
    }

    print_student(student);
}

/* 读取可选修改成绩，支持回车跳过 */
static int read_optional_score(int subject_index, int *score,
                               ScoreStatus *status, int *modify_flag) {
    char buffer[INPUT_BUFFER_SIZE];
    char *end_ptr;
    long value;
    char prompt[128];

    snprintf(prompt, sizeof(prompt),
             "请输入科目%d新成绩(0-100，直接回车表示不修改): ",
             subject_index + 1);
    printf("%s", prompt);
    if (!read_line(buffer, sizeof(buffer))) {
        return 0;
    }
    trim_spaces(buffer);

    if (buffer[0] == '\0') {
        *modify_flag = 0;
        return 1;
    }

    value = strtol(buffer, &end_ptr, 10);
    if (*end_ptr != '\0' || value < 0 || value > 100) {
        return 0;
    }

    *score = (int)value;
    *status = SCORE_VALID;
    *modify_flag = 1;
    return 1;
}

/* 执行成绩修改功能 */
static void handle_modify_student(HashTable *table) {
    char id[MAX_ID_LEN + 1];
    int scores[SUBJECT_COUNT] = {0};
    ScoreStatus status[SUBJECT_COUNT] = {SCORE_VALID};
    int modify_flags[SUBJECT_COUNT] = {0};
    int i;
    Student *student;

    if (!read_string_value("请输入要修改的学号: ", id, sizeof(id))) {
        printf("输入错误，学号不能为空。\n");
        return;
    }

    student = find_student(table, id);
    if (student == NULL) {
        printf("学生不存在，无法修改。\n");
        return;
    }

    printf("当前学生信息如下:\n");
    print_student(student);

    for (i = 0; i < SUBJECT_COUNT; ++i) {
        if (!read_optional_score(i, &scores[i], &status[i], &modify_flags[i])) {
            printf("输入错误，修改失败。\n");
            return;
        }
    }

    if (!modify_flags[0] && !modify_flags[1] && !modify_flags[2]) {
        printf("未选择任何科目修改。\n");
        return;
    }

    if (update_student_scores(table, id, scores, status, modify_flags)) {
        printf("成绩修改成功。\n");
        print_student(find_student(table, id));
    } else {
        printf("修改失败。\n");
    }
}

/* 执行排名相关操作 */
static void handle_ranking(HashTable *table) {
    int choice;
    char id[MAX_ID_LEN + 1];

    printf("1. 查看完整排名\n");
    printf("2. 按学号查询排名\n");
    if (!read_int_value("请选择: ", &choice)) {
        printf("输入错误，请输入数字。\n");
        return;
    }

    if (choice == 1) {
        show_ranking(table);
    } else if (choice == 2) {
        if (!read_string_value("请输入学号: ", id, sizeof(id))) {
            printf("输入错误，学号不能为空。\n");
            return;
        }
        query_student_rank(table, id);
    } else {
        printf("无效菜单选项。\n");
    }
}

/* 执行文件导入 */
static void handle_import(HashTable *table) {
    char filename[INPUT_BUFFER_SIZE];
    if (!read_string_value("请输入导入文件名(例如 students.txt): ", filename,
                           sizeof(filename))) {
        printf("输入错误，文件名不能为空。\n");
        return;
    }
    import_students_from_file(table, filename);
}

/* 执行报告导出 */
static void handle_export(HashTable *table) {
    char filename[INPUT_BUFFER_SIZE];
    if (!read_string_value("请输入导出文件名(例如 report.txt): ", filename,
                           sizeof(filename))) {
        printf("输入错误，文件名不能为空。\n");
        return;
    }
    export_report_to_file(table, filename);
}

/* 程序入口，驱动整个菜单系统 */
int main(void) {
    int choice;
    HashTable table;

    init_hash_table(&table);

    while (1) {
        print_menu();
        if (!read_int_value("请选择功能: ", &choice)) {
            printf("输入错误，请输入数字菜单编号。\n");
            continue;
        }

        switch (choice) {
            case 1:
                handle_add_student(&table);
                break;
            case 2:
                handle_query_student(&table);
                break;
            case 3:
                handle_modify_student(&table);
                break;
            case 4:
                show_statistics(&table);
                break;
            case 5:
                handle_ranking(&table);
                break;
            case 6:
                show_anomaly_students(&table);
                break;
            case 7:
                handle_import(&table);
                break;
            case 8:
                handle_export(&table);
                break;
            case 9:
                display_hash_table(&table);
                break;
            case 0:
                destroy_hash_table(&table);
                printf("程序已退出。\n");
                return 0;
            default:
                printf("无效菜单选项，请重新输入。\n");
                break;
        }
    }
}
