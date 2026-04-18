#include "FileManager.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace
{
    std::string Trim(const std::string& input)
    {
        size_t begin = 0;
        while (begin < input.size() && std::isspace(static_cast<unsigned char>(input[begin])) != 0)
        {
            ++begin;
        }

        size_t end = input.size();
        while (end > begin && std::isspace(static_cast<unsigned char>(input[end - 1])) != 0)
        {
            --end;
        }

        return input.substr(begin, end - begin);
    }

    std::string ToLower(const std::string& input)
    {
        std::string output = input;
        std::transform(output.begin(), output.end(), output.begin(), [](unsigned char ch)
        {
            return static_cast<char>(std::tolower(ch));
        });
        return output;
    }

    std::vector<std::string> SplitCsvLine(const std::string& line)
    {
        std::vector<std::string> parts;
        std::stringstream stream(line);
        std::string item;

        while (std::getline(stream, item, ','))
        {
            parts.push_back(Trim(item));
        }

        if (!line.empty() && line[line.size() - 1] == ',')
        {
            parts.push_back("");
        }

        return parts;
    }

    ScoreValue ParseScoreToken(const std::string& token)
    {
        const std::string lowered = ToLower(Trim(token));
        if (lowered.empty() || lowered == "na" || lowered == "absent")
        {
            return ScoreValue::Absent();
        }

        size_t position = 0;
        double score = 0.0;
        try
        {
            score = std::stod(lowered, &position);
        }
        catch (const std::exception&)
        {
            return ScoreValue::Invalid(-1.0);
        }

        if (position != lowered.size())
        {
            return ScoreValue::Invalid(score);
        }

        if (score < 0.0 || score > 100.0)
        {
            return ScoreValue::Invalid(score);
        }

        return ScoreValue::Valid(score);
    }
}

LoadResult FileManager::LoadStudentsFromCsv(const std::string& filePath, StudentManager& manager)
{
    std::ifstream input(filePath.c_str());
    if (!input.is_open())
    {
        throw FileOperationException("Cannot open input file: " + filePath);
    }

    LoadResult result;
    const std::vector<std::string>& subjects = manager.GetSubjects();

    std::string line;
    int lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        if (Trim(line).empty())
        {
            continue;
        }

        std::vector<std::string> columns = SplitCsvLine(line);
        if (!columns.empty())
        {
            const std::string firstColumn = ToLower(columns[0]);
            if (lineNumber == 1 && (firstColumn == "student_id" || firstColumn == "id"))
            {
                continue;
            }
        }

        try
        {
            if (columns.size() != 2 + subjects.size())
            {
                throw ValidationException("Column count mismatch.");
            }

            Student student;
            student.id = columns[0];
            student.name = columns[1];
            student.scores.reserve(subjects.size());

            for (size_t subjectIndex = 0; subjectIndex < subjects.size(); ++subjectIndex)
            {
                student.scores.push_back(ParseScoreToken(columns[subjectIndex + 2]));
            }

            manager.AddStudentFromImport(student);
            ++result.loadedCount;
        }
        catch (const std::exception& ex)
        {
            ++result.skippedCount;
            std::ostringstream builder;
            builder << "Line " << lineNumber << " skipped: " << ex.what();
            result.messages.push_back(builder.str());
        }
    }

    return result;
}

void FileManager::ExportStatisticsReport(const std::string& filePath, const std::vector<SubjectStats>& stats)
{
    std::ofstream output(filePath.c_str());
    if (!output.is_open())
    {
        throw FileOperationException("Cannot create output file: " + filePath);
    }

    output << "Student Score Statistics Report" << "\n";
    output << "========================================" << "\n";

    for (size_t index = 0; index < stats.size(); ++index)
    {
        const SubjectStats& item = stats[index];
        output << "Subject: " << item.subjectName << "\n";
        output << std::fixed << std::setprecision(2);
        output << "Average Score: " << item.average << "\n";
        output << "Highest Score: " << item.highest << "\n";
        output << "Lowest Score: " << item.lowest << "\n";
        output << "Valid Count: " << item.validCount << "\n";
        output << "Absent Count: " << item.absentCount << "\n";
        output << "Invalid Count: " << item.invalidCount << "\n";
        output << "0-59: " << item.buckets.range0To59 << "\n";
        output << "60-69: " << item.buckets.range60To69 << "\n";
        output << "70-79: " << item.buckets.range70To79 << "\n";
        output << "80-89: " << item.buckets.range80To89 << "\n";
        output << "90-100: " << item.buckets.range90To100 << "\n";
        output << "----------------------------------------" << "\n";
    }
}
