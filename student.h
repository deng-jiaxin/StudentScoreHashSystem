#ifndef STUDENT_H
#define STUDENT_H

#include <stdio.h>

#define SUBJECT_COUNT 3
#define MAX_ID_LEN 31
#define MAX_NAME_LEN 31
#define HASH_TABLE_SIZE 31
#define INPUT_BUFFER_SIZE 256

typedef enum ScoreStatus {
    SCORE_VALID = 0,
    SCORE_ABSENT = 1,
    SCORE_ILLEGAL = 2
} ScoreStatus;

typedef struct Student {
    char id[MAX_ID_LEN + 1];
    char name[MAX_NAME_LEN + 1];
    int scores[SUBJECT_COUNT];
    ScoreStatus status[SUBJECT_COUNT];
    struct Student *next;
} Student;

typedef struct SubjectStats {
    double average;
    int highest;
    int lowest;
    int valid_count;
    int absent_count;
    int illegal_count;
    int ranges[5];
} SubjectStats;

typedef struct RankEntry {
    Student *student;
    int total_score;
} RankEntry;

#endif
