#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

class AppException : public std::runtime_error
{
public:
    explicit AppException(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

class ValidationException : public AppException
{
public:
    explicit ValidationException(const std::string& message)
        : AppException(message)
    {
    }
};

class DuplicateStudentException : public AppException
{
public:
    explicit DuplicateStudentException(const std::string& message)
        : AppException(message)
    {
    }
};

class StudentNotFoundException : public AppException
{
public:
    explicit StudentNotFoundException(const std::string& message)
        : AppException(message)
    {
    }
};

class InvalidScoreException : public AppException
{
public:
    explicit InvalidScoreException(const std::string& message)
        : AppException(message)
    {
    }
};

class FileOperationException : public AppException
{
public:
    explicit FileOperationException(const std::string& message)
        : AppException(message)
    {
    }
};

#endif
