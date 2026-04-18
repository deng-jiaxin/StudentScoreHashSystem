#include "StudentHashTable.h"

StudentHashTable::StudentHashTable(size_t bucketCount)
    : buckets_(bucketCount, nullptr), size_(0)
{
}

StudentHashTable::~StudentHashTable()
{
    Clear();
}

bool StudentHashTable::Insert(const Student& student)
{
    const size_t index = HashKey(student.id);
    Node* current = buckets_[index];

    while (current != nullptr)
    {
        if (current->data.id == student.id)
        {
            return false;
        }
        current = current->next;
    }

    Node* inserted = new Node(student);
    inserted->next = buckets_[index];
    buckets_[index] = inserted;
    ++size_;
    return true;
}

bool StudentHashTable::Contains(const std::string& studentId) const
{
    return Find(studentId) != nullptr;
}

Student* StudentHashTable::Find(const std::string& studentId)
{
    const size_t index = HashKey(studentId);
    Node* current = buckets_[index];
    while (current != nullptr)
    {
        if (current->data.id == studentId)
        {
            return &(current->data);
        }
        current = current->next;
    }
    return nullptr;
}

const Student* StudentHashTable::Find(const std::string& studentId) const
{
    const size_t index = HashKey(studentId);
    Node* current = buckets_[index];
    while (current != nullptr)
    {
        if (current->data.id == studentId)
        {
            return &(current->data);
        }
        current = current->next;
    }
    return nullptr;
}

bool StudentHashTable::Update(const Student& student)
{
    Student* target = Find(student.id);
    if (target == nullptr)
    {
        return false;
    }

    *target = student;
    return true;
}

void StudentHashTable::Clear()
{
    for (size_t index = 0; index < buckets_.size(); ++index)
    {
        DeleteChain(buckets_[index]);
        buckets_[index] = nullptr;
    }
    size_ = 0;
}

size_t StudentHashTable::Size() const
{
    return size_;
}

size_t StudentHashTable::BucketCount() const
{
    return buckets_.size();
}

size_t StudentHashTable::CollisionCount() const
{
    size_t totalCollisions = 0;
    for (size_t index = 0; index < buckets_.size(); ++index)
    {
        int chainLength = 0;
        Node* current = buckets_[index];
        while (current != nullptr)
        {
            ++chainLength;
            current = current->next;
        }

        if (chainLength > 1)
        {
            totalCollisions += static_cast<size_t>(chainLength - 1);
        }
    }
    return totalCollisions;
}

std::vector<Student> StudentHashTable::GetAllStudents() const
{
    std::vector<Student> students;
    students.reserve(size_);

    for (size_t index = 0; index < buckets_.size(); ++index)
    {
        Node* current = buckets_[index];
        while (current != nullptr)
        {
            students.push_back(current->data);
            current = current->next;
        }
    }

    return students;
}

std::vector<BucketView> StudentHashTable::GetBucketViews() const
{
    std::vector<BucketView> views;
    views.reserve(buckets_.size());

    for (size_t index = 0; index < buckets_.size(); ++index)
    {
        BucketView view;
        view.bucketIndex = index;

        Node* current = buckets_[index];
        while (current != nullptr)
        {
            ++view.chainLength;
            view.studentIds.push_back(current->data.id);
            current = current->next;
        }

        view.collisions = view.chainLength > 0 ? view.chainLength - 1 : 0;
        views.push_back(view);
    }

    return views;
}

size_t StudentHashTable::HashKey(const std::string& key) const
{
    size_t hashValue = 0;
    for (size_t index = 0; index < key.size(); ++index)
    {
        hashValue = (hashValue * 131u + static_cast<unsigned char>(key[index])) % buckets_.size();
    }
    return hashValue;
}

void StudentHashTable::DeleteChain(Node* head)
{
    while (head != nullptr)
    {
        Node* next = head->next;
        delete head;
        head = next;
    }
}
