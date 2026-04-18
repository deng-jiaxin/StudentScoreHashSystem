#ifndef MODELS_H
#define MODELS_H

#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

enum class ScoreStatus
{
    Valid,
    Absent,
    Invalid
};

struct ScoreValue
{
    double value;
    ScoreStatus status;

    ScoreValue()
        : value(0.0), status(ScoreStatus::Absent)
    {
    }

    ScoreValue(double rawValue, ScoreStatus rawStatus)
        : value(rawValue), status(rawStatus)
    {
    }

    static ScoreValue Valid(double rawValue)
    {
        return ScoreValue(rawValue, ScoreStatus::Valid);
    }

    static ScoreValue Absent()
    {
        return ScoreValue(0.0, ScoreStatus::Absent);
    }

    static ScoreValue Invalid(double rawValue)
    {
        return ScoreValue(rawValue, ScoreStatus::Invalid);
    }

    std::string ToString() const
    {
        if (status == ScoreStatus::Absent)
        {
            return "ABSENT";
        }

        std::ostringstream builder;
        builder << std::fixed << std::setprecision(1) << value;
        if (status == ScoreStatus::Invalid)
        {
            return builder.str() + " (INVALID)";
        }

        return builder.str();
    }
};

struct Student
{
    std::string id;
    std::string name;
    std::vector<ScoreValue> scores;

    double TotalScore() const
    {
        double sum = 0.0;
        for (size_t index = 0; index < scores.size(); ++index)
        {
            if (scores[index].status == ScoreStatus::Valid)
            {
                sum += scores[index].value;
            }
        }
        return sum;
    }

    bool HasAbsentScore() const
    {
        for (size_t index = 0; index < scores.size(); ++index)
        {
            if (scores[index].status == ScoreStatus::Absent)
            {
                return true;
            }
        }
        return false;
    }

    bool HasInvalidScore() const
    {
        for (size_t index = 0; index < scores.size(); ++index)
        {
            if (scores[index].status == ScoreStatus::Invalid)
            {
                return true;
            }
        }
        return false;
    }

    bool CanJoinRanking() const
    {
        if (scores.empty())
        {
            return false;
        }

        for (size_t index = 0; index < scores.size(); ++index)
        {
            if (scores[index].status != ScoreStatus::Valid)
            {
                return false;
            }
        }
        return true;
    }
};

struct ScoreBuckets
{
    int range0To59 = 0;
    int range60To69 = 0;
    int range70To79 = 0;
    int range80To89 = 0;
    int range90To100 = 0;
};

struct SubjectStats
{
    std::string subjectName;
    double average = 0.0;
    double highest = 0.0;
    double lowest = 0.0;
    int validCount = 0;
    int absentCount = 0;
    int invalidCount = 0;
    ScoreBuckets buckets;
};

struct RankItem
{
    int rank = 0;
    std::string studentId;
    std::string studentName;
    double totalScore = 0.0;
};

struct AnomalyRecord
{
    std::string studentId;
    std::string studentName;
    std::string subjectName;
    std::string type;
    std::string detail;
};

struct BucketView
{
    size_t bucketIndex = 0;
    int chainLength = 0;
    int collisions = 0;
    std::vector<std::string> studentIds;
};

struct LoadResult
{
    int loadedCount = 0;
    int skippedCount = 0;
    std::vector<std::string> messages;
};

#endif
