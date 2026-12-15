#pragma once

template <typename T>
class Stack
{
public:
    Stack();
    ~Stack();

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& value);
    bool pop(T& value);
    bool peek(T& value) const;
    bool isEmpty() const;
    int size() const;
    void clear();

private:
    struct Node
    {
        T data;
        Node* next;
    };

    Node* topNode;
    int count;
};

#include "Stack.tpp"