#include "FileManager.h"
#include "TestModule.h"

#include <cctype>
#include <filesystem>
#include <iomanip>
#include <iostream>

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

    std::string ReadLine(const std::string& prompt)
    {
        std::cout << prompt;
        std::string value;
        std::getline(std::cin, value);
        return Trim(value);
    }

    int ReadInt(const std::string& prompt)
    {
        while (true)
        {
            const std::string input = ReadLine(prompt);
            try
            {
                size_t position = 0;
                int value = std::stoi(input, &position);
                if (position != input.size())
                {
                    throw std::invalid_argument("extra");
                }
                return value;
            }
            catch (const std::exception&)
            {
                std::cout << "Invalid integer input. Please try again.\n";
            }
        }
    }

    ScoreValue ReadScore(const std::string& subjectName)
    {
        while (true)
        {
            const std::string input = ReadLine("Input score for " + subjectName + " (0-100 or NA): ");
            if (input.empty() || input == "NA" || input == "na" || input == "Absent" || input == "absent")
            {
                return ScoreValue::Absent();
            }

            try
            {
                size_t position = 0;
                double value = std::stod(input, &position);
                if (position != input.size())
                {
                    throw std::invalid_argument("extra");
                }
                if (value < 0.0 || value > 100.0)
                {
                    throw InvalidScoreException("Score must be between 0 and 100.");
                }
                return ScoreValue::Valid(value);
            }
            catch (const InvalidScoreException&)
            {
                std::cout << "Score must be between 0 and 100.\n";
            }
            catch (const std::exception&)
            {
                std::cout << "Invalid score format. Please try again.\n";
            }
        }
    }

    std::vector<ScoreValue> ReadAllScores(const std::vector<std::string>& subjects)
    {
        std::vector<ScoreValue> scores;
        scores.reserve(subjects.size());
        for (size_t index = 0; index < subjects.size(); ++index)
        {
            scores.push_back(ReadScore(subjects[index]));
        }
        return scores;
    }

    void PrintStudent(const Student& student, const std::vector<std::string>& subjects)
    {
        std::cout << "\nStudent ID: " << student.id << "\n";
        std::cout << "Name: " << student.name << "\n";
        for (size_t index = 0; index < subjects.size(); ++index)
        {
            std::cout << subjects[index] << ": " << student.scores[index].ToString() << "\n";
        }
        std::cout << "Total(valid only): " << std::fixed << std::setprecision(1) << student.TotalScore() << "\n";
        std::cout << "Rank Eligible: " << (student.CanJoinRanking() ? "YES" : "NO") << "\n\n";
    }

    void PrintStatistics(const std::vector<SubjectStats>& stats)
    {
        std::cout << "\n=== Subject Statistics ===\n";
        for (size_t index = 0; index < stats.size(); ++index)
        {
            const SubjectStats& item = stats[index];
            std::cout << "\nSubject: " << item.subjectName << "\n";
            std::cout << std::fixed << std::setprecision(2);
            std::cout << "Average: " << item.average << "\n";
            std::cout << "Highest: " << item.highest << "\n";
            std::cout << "Lowest: " << item.lowest << "\n";
            std::cout << "Valid: " << item.validCount
                      << ", Absent: " << item.absentCount
                      << ", Invalid: " << item.invalidCount << "\n";
            std::cout << "Buckets -> "
                      << "0-59: " << item.buckets.range0To59 << ", "
                      << "60-69: " << item.buckets.range60To69 << ", "
                      << "70-79: " << item.buckets.range70To79 << ", "
                      << "80-89: " << item.buckets.range80To89 << ", "
                      << "90-100: " << item.buckets.range90To100 << "\n";
        }
        std::cout << "\n";
    }

    void PrintRanking(const std::vector<RankItem>& ranking)
    {
        std::cout << "\n=== Ranking List ===\n";
        if (ranking.empty())
        {
            std::cout << "No student is eligible for ranking.\n\n";
            return;
        }

        for (size_t index = 0; index < ranking.size(); ++index)
        {
            std::cout << ranking[index].rank << ". "
                      << ranking[index].studentId << " - "
                      << ranking[index].studentName << " - Total: "
                      << std::fixed << std::setprecision(1) << ranking[index].totalScore << "\n";
        }
        std::cout << "\n";
    }

    void PrintAnomalies(const std::vector<AnomalyRecord>& anomalies)
    {
        std::cout << "\n=== Anomaly Detection ===\n";
        if (anomalies.empty())
        {
            std::cout << "No anomaly found.\n\n";
            return;
        }

        for (size_t index = 0; index < anomalies.size(); ++index)
        {
            std::cout << anomalies[index].studentId << " - "
                      << anomalies[index].studentName << " - "
                      << anomalies[index].subjectName << " - "
                      << anomalies[index].type << " - "
                      << anomalies[index].detail << "\n";
        }
        std::cout << "\n";
    }

    void PrintHashView(const std::vector<BucketView>& views)
    {
        std::cout << "\n=== Hash Table Buckets ===\n";
        int totalCollisions = 0;
        for (size_t index = 0; index < views.size(); ++index)
        {
            std::cout << "Bucket[" << views[index].bucketIndex << "] "
                      << "Length=" << views[index].chainLength
                      << ", Collisions=" << views[index].collisions
                      << " -> ";

            if (views[index].studentIds.empty())
            {
                std::cout << "EMPTY";
            }
            else
            {
                for (size_t idIndex = 0; idIndex < views[index].studentIds.size(); ++idIndex)
                {
                    if (idIndex > 0)
                    {
                        std::cout << " -> ";
                    }
                    std::cout << views[index].studentIds[idIndex];
                }
            }
            std::cout << "\n";
            totalCollisions += views[index].collisions;
        }
        std::cout << "Total collisions: " << totalCollisions << "\n\n";
    }

    void PrintMenu()
    {
        std::cout << "=============================\n";
        std::cout << " Student Score Hash System\n";
        std::cout << "=============================\n";
        std::cout << "1. Add student\n";
        std::cout << "2. Query student by ID\n";
        std::cout << "3. Modify score\n";
        std::cout << "4. Statistics analysis\n";
        std::cout << "5. Ranking system\n";
        std::cout << "6. Anomaly detection\n";
        std::cout << "7. Load students from file\n";
        std::cout << "8. Export statistics to file\n";
        std::cout << "9. Visualize hash table\n";
        std::cout << "10. Run module tests\n";
        std::cout << "0. Exit\n";
        std::cout << "=============================\n";
    }

    void HandleAddStudent(StudentManager& manager)
    {
        const std::string studentId = ReadLine("Input student ID: ");
        const std::string name = ReadLine("Input student name: ");
        manager.AddStudent(studentId, name, ReadAllScores(manager.GetSubjects()));
        std::cout << "Student added successfully.\n\n";
    }

    void HandleQueryStudent(StudentManager& manager)
    {
        const std::string studentId = ReadLine("Input student ID to query: ");
        PrintStudent(manager.QueryStudent(studentId), manager.GetSubjects());
    }

    void HandleModifyScore(StudentManager& manager)
    {
        const std::string studentId = ReadLine("Input student ID to modify: ");
        const std::vector<std::string>& subjects = manager.GetSubjects();

        std::cout << "1. Modify one subject\n";
        std::cout << "2. Modify all subjects\n";
        const int mode = ReadInt("Choose mode: ");

        if (mode == 1)
        {
            for (size_t index = 0; index < subjects.size(); ++index)
            {
                std::cout << index + 1 << ". " << subjects[index] << "\n";
            }
            const int selected = ReadInt("Choose subject index: ");
            if (selected < 1 || selected > static_cast<int>(subjects.size()))
            {
                throw ValidationException("Invalid subject index.");
            }
            manager.UpdateSingleScore(studentId, static_cast<size_t>(selected - 1), ReadScore(subjects[selected - 1]));
        }
        else if (mode == 2)
        {
            manager.UpdateMultipleScores(studentId, ReadAllScores(subjects));
        }
        else
        {
            throw ValidationException("Invalid modify mode.");
        }

        std::cout << "Score updated successfully.\n\n";
    }

    void HandleRanking(StudentManager& manager)
    {
        PrintRanking(manager.BuildRanking());
        std::cout << "1. Query rank by ID\n";
        std::cout << "2. Query rank by name\n";
        std::cout << "0. Back\n";
        const int mode = ReadInt("Choose mode: ");

        if (mode == 1)
        {
            RankItem item = manager.QueryRankById(ReadLine("Input student ID: "));
            std::cout << "Rank: " << item.rank << ", " << item.studentId
                      << ", " << item.studentName << ", total="
                      << std::fixed << std::setprecision(1) << item.totalScore << "\n\n";
        }
        else if (mode == 2)
        {
            std::vector<RankItem> results = manager.QueryRankByName(ReadLine("Input student name: "));
            for (size_t index = 0; index < results.size(); ++index)
            {
                std::cout << "Rank: " << results[index].rank << ", " << results[index].studentId
                          << ", " << results[index].studentName << ", total="
                          << std::fixed << std::setprecision(1) << results[index].totalScore << "\n";
            }
            std::cout << "\n";
        }
    }

    void HandleLoadFromFile(StudentManager& manager)
    {
        LoadResult result = FileManager::LoadStudentsFromCsv(ReadLine("Input CSV file path: "), manager);
        std::cout << "Loaded: " << result.loadedCount << ", Skipped: " << result.skippedCount << "\n";
        for (size_t index = 0; index < result.messages.size(); ++index)
        {
            std::cout << result.messages[index] << "\n";
        }
        std::cout << "\n";
    }

    void HandleExportStatistics(StudentManager& manager)
    {
        FileManager::ExportStatisticsReport(ReadLine("Input output file path: "), manager.CalculateStatistics());
        std::cout << "Statistics exported successfully.\n\n";
    }
}

int main()
{
    StudentManager manager(4);

    try
    {
        const std::filesystem::path samplePath = std::filesystem::current_path() / "data" / "sample_students.csv";
        if (std::filesystem::exists(samplePath))
        {
            FileManager::LoadStudentsFromCsv(samplePath.string(), manager);
            std::cout << "Sample data loaded from: " << samplePath.string() << "\n\n";
        }
    }
    catch (const std::exception& ex)
    {
        std::cout << "Sample data loading warning: " << ex.what() << "\n\n";
    }

    while (true)
    {
        PrintMenu();
        try
        {
            const int choice = ReadInt("Input your choice: ");
            switch (choice)
            {
            case 1:
                HandleAddStudent(manager);
                break;
            case 2:
                HandleQueryStudent(manager);
                break;
            case 3:
                HandleModifyScore(manager);
                break;
            case 4:
                PrintStatistics(manager.CalculateStatistics());
                break;
            case 5:
                HandleRanking(manager);
                break;
            case 6:
                PrintAnomalies(manager.DetectAnomalies());
                break;
            case 7:
                HandleLoadFromFile(manager);
                break;
            case 8:
                HandleExportStatistics(manager);
                break;
            case 9:
                PrintHashView(manager.GetHashTableView());
                break;
            case 10:
                TestModule::RunAllTests(std::filesystem::current_path().string());
                break;
            case 0:
                std::cout << "Bye.\n";
                return 0;
            default:
                std::cout << "Unknown menu option.\n\n";
                break;
            }
        }
        catch (const AppException& ex)
        {
            std::cout << "Application error: " << ex.what() << "\n\n";
        }
        catch (const std::exception& ex)
        {
            std::cout << "Unexpected error: " << ex.what() << "\n\n";
        }
    }
}
