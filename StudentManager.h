#ifndef STUDENT_MANAGER_H
#define STUDENT_MANAGER_H

#include "Exceptions.h"
#include "StudentHashTable.h"

#include <string>
#include <vector>

class StudentManager
{
public:
    explicit StudentManager(size_t bucketCount = 23);

    const std::vector<std::string>& GetSubjects() const;
    size_t StudentCount() const;

    void AddStudent(const std::string& studentId, const std::string& name, const std::vector<ScoreValue>& scores);
    void AddStudentFromImport(const Student& student);
    Student QueryStudent(const std::string& studentId) const;
    void UpdateSingleScore(const std::string& studentId, size_t subjectIndex, const ScoreValue& score);
    void UpdateMultipleScores(const std::string& studentId, const std::vector<ScoreValue>& scores);

    std::vector<SubjectStats> CalculateStatistics() const;
    std::vector<RankItem> BuildRanking() const;
    RankItem QueryRankById(const std::string& studentId) const;
    std::vector<RankItem> QueryRankByName(const std::string& name) const;
    std::vector<AnomalyRecord> DetectAnomalies() const;
    std::vector<BucketView> GetHashTableView() const;

    void Clear();

private:
    StudentHashTable table_;
    std::vector<std::string> subjects_;

    void ValidateBaseFields(const std::string& studentId, const std::string& name) const;
    void ValidateScoreListSize(const std::vector<ScoreValue>& scores) const;
    void ValidateInteractiveScore(const ScoreValue& score, const std::string& subjectName) const;
    Student GetMutableStudentOrThrow(const std::string& studentId);
    const Student* GetStudentPtrOrThrow(const std::string& studentId) const;
};

#endif
