template <typename T>
Queue<T>::Queue()
    : frontNode(nullptr), rearNode(nullptr), count(0)
{
}

template <typename T>
Queue<T>::~Queue()
{
    clear();
}

template <typename T>
void Queue<T>::enqueue(const T& value)
{
    Node* newNode = new Node;
    newNode->data = value;
    newNode->next = nullptr;

    if (rearNode == nullptr) {
        frontNode = newNode;
        rearNode = newNode;
    } else {
        rearNode->next = newNode;
        rearNode = newNode;
    }
    count++;
}

template <typename T>
bool Queue<T>::dequeue(T& value)
{
    if (frontNode == nullptr) {
        return false;
    }

    Node* oldFront = frontNode;
    value = oldFront->data;
    frontNode = oldFront->next;

    if (frontNode == nullptr) {
        rearNode = nullptr;
    }

    delete oldFront;
    count--;
    return true;
}

template <typename T>
bool Queue<T>::front(T& value) const
{
    if (frontNode == nullptr) {
        return false;
    }

    value = frontNode->data;
    return true;
}

template <typename T>
bool Queue<T>::getAt(int index, T& value) const
{
    if (index < 0 || index >= count) {
        return false;
    }

    Node* current = frontNode;
    for (int i = 0; i < index; i++) {
        current = current->next;
    }

    value = current->data;
    return true;
}

template <typename T>
bool Queue<T>::contains(const T& value) const
{
    Node* current = frontNode;
    while (current != nullptr) {
        if (current->data == value) {
            return true;
        }
        current = current->next;
    }
    return false;
}

template <typename T>
bool Queue<T>::isEmpty() const
{
    return frontNode == nullptr;
}

template <typename T>
int Queue<T>::size() const
{
    return count;
}

template <typename T>
void Queue<T>::clear()
{
    while (frontNode != nullptr) {
        Node* oldFront = frontNode;
        frontNode = frontNode->next;
        delete oldFront;
    }
    rearNode = nullptr;
    count = 0;
}