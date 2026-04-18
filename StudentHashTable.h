#ifndef STUDENT_HASH_TABLE_H
#define STUDENT_HASH_TABLE_H

#include "Models.h"

#include <cstddef>
#include <string>
#include <vector>

class StudentHashTable
{
public:
    explicit StudentHashTable(size_t bucketCount = 23);
    ~StudentHashTable();

    StudentHashTable(const StudentHashTable&) = delete;
    StudentHashTable& operator=(const StudentHashTable&) = delete;

    bool Insert(const Student& student);
    bool Contains(const std::string& studentId) const;
    Student* Find(const std::string& studentId);
    const Student* Find(const std::string& studentId) const;
    bool Update(const Student& student);
    void Clear();

    size_t Size() const;
    size_t BucketCount() const;
    size_t CollisionCount() const;
    std::vector<Student> GetAllStudents() const;
    std::vector<BucketView> GetBucketViews() const;

private:
    struct Node
    {
        Student data;
        Node* next;

        explicit Node(const Student& student)
            : data(student), next(nullptr)
        {
        }
    };

    std::vector<Node*> buckets_;
    size_t size_;

    size_t HashKey(const std::string& key) const;
    void DeleteChain(Node* head);
};

#endif
