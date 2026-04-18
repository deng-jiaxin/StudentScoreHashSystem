#include "TestModule.h"

#include "FileManager.h"

#include <fstream>
#include <iostream>

namespace
{
    bool TestAddStudent()
    {
        StudentManager manager(7);
        manager.AddStudent("2023001", "Alice",
        {
            ScoreValue::Valid(90),
            ScoreValue::Valid(91),
            ScoreValue::Valid(92),
            ScoreValue::Valid(93)
        });

        return manager.StudentCount() == 1;
    }

    bool TestDuplicateStudent()
    {
        StudentManager manager(7);
        manager.AddStudent("2023001", "Alice",
        {
            ScoreValue::Valid(90),
            ScoreValue::Valid(91),
            ScoreValue::Valid(92),
            ScoreValue::Valid(93)
        });

        try
        {
            manager.AddStudent("2023001", "Bob",
            {
                ScoreValue::Valid(80),
                ScoreValue::Valid(81),
                ScoreValue::Valid(82),
                ScoreValue::Valid(83)
            });
        }
        catch (const DuplicateStudentException&)
        {
            return true;
        }

        return false;
    }

    bool TestQueryAndUpdate()
    {
        StudentManager manager(7);
        manager.AddStudent("2023001", "Alice",
        {
            ScoreValue::Valid(60),
            ScoreValue::Valid(61),
            ScoreValue::Valid(62),
            ScoreValue::Valid(63)
        });

        manager.UpdateSingleScore("2023001", 1, ScoreValue::Valid(95));
        Student student = manager.QueryStudent("2023001");
        return student.scores[1].value == 95.0;
    }

    bool TestStatistics()
    {
        StudentManager manager(7);
        manager.AddStudent("2023001", "Alice",
        {
            ScoreValue::Valid(80),
            ScoreValue::Valid(90),
            ScoreValue::Valid(70),
            ScoreValue::Valid(60)
        });
        manager.AddStudent("2023002", "Bob",
        {
            ScoreValue::Valid(100),
            ScoreValue::Absent(),
            ScoreValue::Valid(60),
            ScoreValue::Valid(70)
        });

        std::vector<SubjectStats> stats = manager.CalculateStatistics();
        return stats[0].highest == 100.0 && stats[1].absentCount == 1;
    }

    bool TestRanking()
    {
        StudentManager manager(7);
        manager.AddStudent("2023001", "Alice",
        {
            ScoreValue::Valid(90),
            ScoreValue::Valid(90),
            ScoreValue::Valid(90),
            ScoreValue::Valid(90)
        });
        manager.AddStudent("2023002", "Bob",
        {
            ScoreValue::Valid(80),
            ScoreValue::Valid(80),
            ScoreValue::Valid(80),
            ScoreValue::Valid(80)
        });

        RankItem top = manager.QueryRankById("2023001");
        return top.rank == 1;
    }

    bool TestAnomalyDetection()
    {
        StudentManager manager(7);
        Student student;
        student.id = "2023001";
        student.name = "Alice";
        student.scores.push_back(ScoreValue::Valid(90));
        student.scores.push_back(ScoreValue::Absent());
        student.scores.push_back(ScoreValue::Invalid(120));
        student.scores.push_back(ScoreValue::Valid(95));
        manager.AddStudentFromImport(student);

        std::vector<AnomalyRecord> anomalies = manager.DetectAnomalies();
        return anomalies.size() == 2;
    }

    bool TestHashView()
    {
        StudentManager manager(3);
        manager.AddStudent("2023001", "Alice",
        {
            ScoreValue::Valid(90),
            ScoreValue::Valid(91),
            ScoreValue::Valid(92),
            ScoreValue::Valid(93)
        });
        manager.AddStudent("2023004", "Bob",
        {
            ScoreValue::Valid(80),
            ScoreValue::Valid(81),
            ScoreValue::Valid(82),
            ScoreValue::Valid(83)
        });

        std::vector<BucketView> buckets = manager.GetHashTableView();
        return !buckets.empty();
    }

    bool TestFileReadWrite(const std::string& workspacePath)
    {
        const std::string inputPath = workspacePath + "\\test_input.csv";
        const std::string outputPath = workspacePath + "\\test_output.txt";

        {
            std::ofstream input(inputPath.c_str());
            input << "student_id,name,Chinese,Math,English,Cpp\n";
            input << "2023001,Alice,88,92,90,95\n";
            input << "2023002,Bob,76,NA,79,84\n";
        }

        StudentManager manager(7);
        LoadResult result = FileManager::LoadStudentsFromCsv(inputPath, manager);
        FileManager::ExportStatisticsReport(outputPath, manager.CalculateStatistics());

        std::ifstream output(outputPath.c_str());
        return result.loadedCount == 2 && output.good();
    }

    void PrintResult(const std::string& testName, bool passed)
    {
        std::cout << "[" << (passed ? "PASS" : "FAIL") << "] " << testName << "\n";
    }
}

void TestModule::RunAllTests(const std::string& workspacePath)
{
    std::cout << "\n=== Module Test Start ===\n";
    PrintResult("Add Student", TestAddStudent());
    PrintResult("Duplicate Student Check", TestDuplicateStudent());
    PrintResult("Query And Update", TestQueryAndUpdate());
    PrintResult("Statistics", TestStatistics());
    PrintResult("Ranking", TestRanking());
    PrintResult("Anomaly Detection", TestAnomalyDetection());
    PrintResult("Hash Table View", TestHashView());
    PrintResult("File Read And Write", TestFileReadWrite(workspacePath));
    std::cout << "=== Module Test End ===\n\n";
}
