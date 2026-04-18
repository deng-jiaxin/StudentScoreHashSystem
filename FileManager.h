#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include "StudentManager.h"

#include <string>
#include <vector>

namespace FileManager
{
    LoadResult LoadStudentsFromCsv(const std::string& filePath, StudentManager& manager);
    void ExportStatisticsReport(const std::string& filePath, const std::vector<SubjectStats>& stats);
}

#endif
