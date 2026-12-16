#pragma once

template <typename T>
class Queue
{
public:
    Queue();
    ~Queue();

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& value);
    bool dequeue(T& value);
    bool front(T& value) const;
    bool getAt(int index, T& value) const;
    bool contains(const T& value) const;
    bool isEmpty() const;
    int size() const;
    void clear();

private:
    struct Node
    {
        T data;
        Node* next;
    };

    Node* frontNode;
    Node* rearNode;
    int count;
};

#include "Queue.tpp"