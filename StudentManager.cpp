#include "StudentManager.h"

#include <algorithm>
#include <limits>

StudentManager::StudentManager(size_t bucketCount)
    : table_(bucketCount), subjects_({"Chinese", "Math", "English", "Cpp"})
{
}

const std::vector<std::string>& StudentManager::GetSubjects() const
{
    return subjects_;
}

size_t StudentManager::StudentCount() const
{
    return table_.Size();
}

void StudentManager::AddStudent(const std::string& studentId, const std::string& name, const std::vector<ScoreValue>& scores)
{
    ValidateBaseFields(studentId, name);
    ValidateScoreListSize(scores);

    for (size_t index = 0; index < scores.size(); ++index)
    {
        ValidateInteractiveScore(scores[index], subjects_[index]);
    }

    Student student;
    student.id = studentId;
    student.name = name;
    student.scores = scores;

    if (!table_.Insert(student))
    {
        throw DuplicateStudentException("Student ID already exists: " + studentId);
    }
}

void StudentManager::AddStudentFromImport(const Student& student)
{
    ValidateBaseFields(student.id, student.name);
    ValidateScoreListSize(student.scores);

    if (!table_.Insert(student))
    {
        throw DuplicateStudentException("Duplicate ID found when importing: " + student.id);
    }
}

Student StudentManager::QueryStudent(const std::string& studentId) const
{
    const Student* student = GetStudentPtrOrThrow(studentId);
    return *student;
}

void StudentManager::UpdateSingleScore(const std::string& studentId, size_t subjectIndex, const ScoreValue& score)
{
    if (subjectIndex >= subjects_.size())
    {
        throw ValidationException("Subject index out of range.");
    }

    ValidateInteractiveScore(score, subjects_[subjectIndex]);
    Student student = GetMutableStudentOrThrow(studentId);
    student.scores[subjectIndex] = score;
    table_.Update(student);
}

void StudentManager::UpdateMultipleScores(const std::string& studentId, const std::vector<ScoreValue>& scores)
{
    ValidateScoreListSize(scores);
    for (size_t index = 0; index < scores.size(); ++index)
    {
        ValidateInteractiveScore(scores[index], subjects_[index]);
    }

    Student student = GetMutableStudentOrThrow(studentId);
    student.scores = scores;
    table_.Update(student);
}

std::vector<SubjectStats> StudentManager::CalculateStatistics() const
{
    std::vector<SubjectStats> results(subjects_.size());
    std::vector<Student> students = table_.GetAllStudents();

    for (size_t subjectIndex = 0; subjectIndex < subjects_.size(); ++subjectIndex)
    {
        SubjectStats stats;
        stats.subjectName = subjects_[subjectIndex];
        double sum = 0.0;
        double minValue = std::numeric_limits<double>::max();
        double maxValue = std::numeric_limits<double>::lowest();

        for (size_t studentIndex = 0; studentIndex < students.size(); ++studentIndex)
        {
            const ScoreValue& score = students[studentIndex].scores[subjectIndex];
            if (score.status == ScoreStatus::Valid)
            {
                sum += score.value;
                ++stats.validCount;

                if (score.value < minValue)
                {
                    minValue = score.value;
                }
                if (score.value > maxValue)
                {
                    maxValue = score.value;
                }

                if (score.value < 60.0)
                {
                    ++stats.buckets.range0To59;
                }
                else if (score.value < 70.0)
                {
                    ++stats.buckets.range60To69;
                }
                else if (score.value < 80.0)
                {
                    ++stats.buckets.range70To79;
                }
                else if (score.value < 90.0)
                {
                    ++stats.buckets.range80To89;
                }
                else
                {
                    ++stats.buckets.range90To100;
                }
            }
            else if (score.status == ScoreStatus::Absent)
            {
                ++stats.absentCount;
            }
            else
            {
                ++stats.invalidCount;
            }
        }

        if (stats.validCount > 0)
        {
            stats.average = sum / static_cast<double>(stats.validCount);
            stats.lowest = minValue;
            stats.highest = maxValue;
        }

        results[subjectIndex] = stats;
    }

    return results;
}

std::vector<RankItem> StudentManager::BuildRanking() const
{
    std::vector<Student> students = table_.GetAllStudents();
    std::vector<Student> validStudents;
    validStudents.reserve(students.size());

    for (size_t index = 0; index < students.size(); ++index)
    {
        if (students[index].CanJoinRanking())
        {
            validStudents.push_back(students[index]);
        }
    }

    std::sort(validStudents.begin(), validStudents.end(), [](const Student& left, const Student& right)
    {
        if (left.TotalScore() != right.TotalScore())
        {
            return left.TotalScore() > right.TotalScore();
        }
        return left.id < right.id;
    });

    std::vector<RankItem> ranking;
    ranking.reserve(validStudents.size());

    for (size_t index = 0; index < validStudents.size(); ++index)
    {
        RankItem item;
        item.rank = static_cast<int>(index + 1);
        item.studentId = validStudents[index].id;
        item.studentName = validStudents[index].name;
        item.totalScore = validStudents[index].TotalScore();
        ranking.push_back(item);
    }

    return ranking;
}

RankItem StudentManager::QueryRankById(const std::string& studentId) const
{
    const Student* target = GetStudentPtrOrThrow(studentId);
    if (!target->CanJoinRanking())
    {
        throw ValidationException("The student cannot join ranking because scores are absent or invalid.");
    }

    std::vector<RankItem> ranking = BuildRanking();
    for (size_t index = 0; index < ranking.size(); ++index)
    {
        if (ranking[index].studentId == studentId)
        {
            return ranking[index];
        }
    }

    throw StudentNotFoundException("Rank information not found for student ID: " + studentId);
}

std::vector<RankItem> StudentManager::QueryRankByName(const std::string& name) const
{
    if (name.empty())
    {
        throw ValidationException("Name cannot be empty.");
    }

    std::vector<RankItem> ranking = BuildRanking();
    std::vector<RankItem> result;

    for (size_t index = 0; index < ranking.size(); ++index)
    {
        if (ranking[index].studentName == name)
        {
            result.push_back(ranking[index]);
        }
    }

    if (result.empty())
    {
        throw StudentNotFoundException("No ranking result found for name: " + name);
    }

    return result;
}

std::vector<AnomalyRecord> StudentManager::DetectAnomalies() const
{
    std::vector<Student> students = table_.GetAllStudents();
    std::vector<AnomalyRecord> anomalies;

    for (size_t studentIndex = 0; studentIndex < students.size(); ++studentIndex)
    {
        const Student& student = students[studentIndex];
        for (size_t subjectIndex = 0; subjectIndex < student.scores.size(); ++subjectIndex)
        {
            const ScoreValue& score = student.scores[subjectIndex];
            if (score.status == ScoreStatus::Absent)
            {
                AnomalyRecord record;
                record.studentId = student.id;
                record.studentName = student.name;
                record.subjectName = subjects_[subjectIndex];
                record.type = "ABSENT";
                record.detail = "Score is empty or marked as NA.";
                anomalies.push_back(record);
            }
            else if (score.status == ScoreStatus::Invalid)
            {
                AnomalyRecord record;
                record.studentId = student.id;
                record.studentName = student.name;
                record.subjectName = subjects_[subjectIndex];
                record.type = "INVALID";
                record.detail = "Score is outside 0-100: " + score.ToString();
                anomalies.push_back(record);
            }
        }
    }

    return anomalies;
}

std::vector<BucketView> StudentManager::GetHashTableView() const
{
    return table_.GetBucketViews();
}

void StudentManager::Clear()
{
    table_.Clear();
}

void StudentManager::ValidateBaseFields(const std::string& studentId, const std::string& name) const
{
    if (studentId.empty())
    {
        throw ValidationException("Student ID cannot be empty.");
    }
    if (name.empty())
    {
        throw ValidationException("Student name cannot be empty.");
    }
}

void StudentManager::ValidateScoreListSize(const std::vector<ScoreValue>& scores) const
{
    if (scores.size() != subjects_.size())
    {
        throw ValidationException("Subject count does not match the system configuration.");
    }
}

void StudentManager::ValidateInteractiveScore(const ScoreValue& score, const std::string& subjectName) const
{
    if (score.status == ScoreStatus::Invalid)
    {
        throw InvalidScoreException("Manual input score is invalid for subject: " + subjectName);
    }
    if (score.status == ScoreStatus::Valid && (score.value < 0.0 || score.value > 100.0))
    {
        throw InvalidScoreException("Score must be in range 0-100 for subject: " + subjectName);
    }
}

Student StudentManager::GetMutableStudentOrThrow(const std::string& studentId)
{
    Student* student = table_.Find(studentId);
    if (student == nullptr)
    {
        throw StudentNotFoundException("Student ID does not exist: " + studentId);
    }
    return *student;
}

const Student* StudentManager::GetStudentPtrOrThrow(const std::string& studentId) const
{
    const Student* student = table_.Find(studentId);
    if (student == nullptr)
    {
        throw StudentNotFoundException("Student ID does not exist: " + studentId);
    }
    return student;
}
