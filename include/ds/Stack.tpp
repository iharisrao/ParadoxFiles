template <typename T>
Stack<T>::Stack()
    : topNode(nullptr), count(0)
{
}

template <typename T>
Stack<T>::~Stack()
{
    clear();
}

template <typename T>
void Stack<T>::push(const T& value)
{
    Node* newNode = new Node;
    newNode->data = value;
    newNode->next = topNode;
    topNode = newNode;
    count++;
}

template <typename T>
bool Stack<T>::pop(T& value)
{
    if (topNode == nullptr) {
        return false;
    }

    Node* oldTop = topNode;
    value = oldTop->data;
    topNode = oldTop->next;
    delete oldTop;
    count--;
    return true;
}

template <typename T>
bool Stack<T>::peek(T& value) const
{
    if (topNode == nullptr) {
        return false;
    }

    value = topNode->data;
    return true;
}

template <typename T>
bool Stack<T>::isEmpty() const
{
    return topNode == nullptr;
}

template <typename T>
int Stack<T>::size() const
{
    return count;
}

template <typename T>
void Stack<T>::clear()
{
    while (topNode != nullptr) {
        Node* oldTop = topNode;
        topNode = topNode->next;
        delete oldTop;
    }
    count = 0;
}