#include "ds/EvidenceBST.h"

#include <cctype>

EvidenceBST::EvidenceBST()
    : root(nullptr), nodeCount(0)
{
}

EvidenceBST::~EvidenceBST()
{
    clear();
}

std::string EvidenceBST::toLower(const std::string& text)
{
    std::string result = text;
    for (char& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

int EvidenceBST::compare(const std::string& keyA, const std::string& idA, const std::string& keyB, const std::string& idB)
{
    if (keyA < keyB) {
        return -1;
    }
    if (keyA > keyB) {
        return 1;
    }
    if (idA < idB) {
        return -1;
    }
    if (idA > idB) {
        return 1;
    }
    return 0;
}

void EvidenceBST::addToList(std::string& list, const std::string& title)
{
    if (!list.empty()) {
        list += ", ";
    }
    list += title;
}

bool EvidenceBST::insert(const std::string& title, const std::string& evidenceId)
{
    bool inserted = false;
    root = insertNode(root, title, toLower(title), evidenceId, inserted);
    if (inserted) {
        nodeCount++;
    }
    return inserted;
}

EvidenceBST::Node* EvidenceBST::insertNode(Node* node, const std::string& title, const std::string& key, const std::string& evidenceId, bool& inserted)
{
    if (node == nullptr) {
        Node* newNode = new Node;
        newNode->title = title;
        newNode->key = key;
        newNode->evidenceId = evidenceId;
        newNode->left = nullptr;
        newNode->right = nullptr;
        inserted = true;
        return newNode;
    }

    int result = compare(key, evidenceId, node->key, node->evidenceId);
    if (result < 0) {
        node->left = insertNode(node->left, title, key, evidenceId, inserted);
    }
    else if (result > 0) {
        node->right = insertNode(node->right, title, key, evidenceId, inserted);
    }
    return node;
}

bool EvidenceBST::remove(const std::string& title, const std::string& evidenceId)
{
    bool removed = false;
    root = removeNode(root, toLower(title), evidenceId, removed);
    if (removed) {
        nodeCount--;
    }
    return removed;
}

EvidenceBST::Node* EvidenceBST::removeNode(Node* node, const std::string& key, const std::string& evidenceId, bool& removed)
{
    if (node == nullptr) {
        return nullptr;
    }

    int result = compare(key, evidenceId, node->key, node->evidenceId);
    if (result < 0) {
        node->left = removeNode(node->left, key, evidenceId, removed);
        return node;
    }
    if (result > 0) {
        node->right = removeNode(node->right, key, evidenceId, removed);
        return node;
    }

    removed = true;

    if (node->left == nullptr && node->right == nullptr) {
        delete node;
        return nullptr;
    }

    if (node->left == nullptr) {
        Node* child = node->right;
        delete node;
        return child;
    }

    if (node->right == nullptr) {
        Node* child = node->left;
        delete node;
        return child;
    }

    Node* successor = findMin(node->right);
    node->title = successor->title;
    node->key = successor->key;
    node->evidenceId = successor->evidenceId;

    bool unused = false;
    node->right = removeNode(node->right, successor->key, successor->evidenceId, unused);
    return node;
}

EvidenceBST::Node* EvidenceBST::findMin(Node* node) const
{
    while (node->left != nullptr) {
        node = node->left;
    }
    return node;
}

bool EvidenceBST::searchByTitle(const std::string& title, std::string& evidenceId) const
{
    std::string key = toLower(title);
    Node* node = root;
    while (node != nullptr) {
        if (key < node->key) {
            node = node->left;
        }
        else if (key > node->key) {
            node = node->right;
        }
        else {
            evidenceId = node->evidenceId;
            return true;
        }
    }
    return false;
}

bool EvidenceBST::contains(const std::string& title, const std::string& evidenceId) const
{
    std::string key = toLower(title);
    Node* node = root;
    while (node != nullptr) {
        int result = compare(key, evidenceId, node->key, node->evidenceId);
        if (result == 0) {
            return true;
        }
        if (result < 0) {
            node = node->left;
        }
        else {
            node = node->right;
        }
    }
    return false;
}

int EvidenceBST::count() const
{
    return nodeCount;
}

int EvidenceBST::height() const
{
    return heightOf(root);
}

int EvidenceBST::heightOf(Node* node) const
{
    if (node == nullptr) {
        return -1;
    }
    int leftHeight = heightOf(node->left);
    int rightHeight = heightOf(node->right);
    if (leftHeight > rightHeight) {
        return leftHeight + 1;
    }
    return rightHeight + 1;
}

bool EvidenceBST::isEmpty() const
{
    return root == nullptr;
}

void EvidenceBST::clear()
{
    destroy(root);
    root = nullptr;
    nodeCount = 0;
}

void EvidenceBST::destroy(Node* node)
{
    if (node == nullptr) {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;
}

bool EvidenceBST::inorderAt(int index, std::string& title, std::string& evidenceId) const
{
    if (index < 0 || index >= nodeCount) {
        return false;
    }
    int remaining = index;
    return findAt(root, remaining, title, evidenceId);
}

bool EvidenceBST::findAt(Node* node, int& remaining, std::string& title, std::string& evidenceId) const
{
    if (node == nullptr) {
        return false;
    }
    if (findAt(node->left, remaining, title, evidenceId)) {
        return true;
    }
    if (remaining == 0) {
        title = node->title;
        evidenceId = node->evidenceId;
        return true;
    }
    remaining--;
    return findAt(node->right, remaining, title, evidenceId);
}

std::string EvidenceBST::inorder() const
{
    std::string list;
    inorderWalk(root, list);
    return list;
}

std::string EvidenceBST::preorder() const
{
    std::string list;
    preorderWalk(root, list);
    return list;
}

std::string EvidenceBST::postorder() const
{
    std::string list;
    postorderWalk(root, list);
    return list;
}

void EvidenceBST::inorderWalk(Node* node, std::string& list) const
{
    if (node == nullptr) {
        return;
    }
    inorderWalk(node->left, list);
    addToList(list, node->title);
    inorderWalk(node->right, list);
}

void EvidenceBST::preorderWalk(Node* node, std::string& list) const
{
    if (node == nullptr) {
        return;
    }
    addToList(list, node->title);
    preorderWalk(node->left, list);
    preorderWalk(node->right, list);
}

void EvidenceBST::postorderWalk(Node* node, std::string& list) const
{
    if (node == nullptr) {
        return;
    }
    postorderWalk(node->left, list);
    postorderWalk(node->right, list);
    addToList(list, node->title);
}

void EvidenceBST::displayTree(std::ostream& out) const
{
    if (root == nullptr) {
        out << "(empty tree)\n";
        return;
    }
    printSideways(root, 0, out);
}

void EvidenceBST::printSideways(Node* node, int depth, std::ostream& out) const
{
    if (node == nullptr) {
        return;
    }
    printSideways(node->right, depth + 1, out);
    out << std::string(static_cast<std::size_t>(depth) * 4, ' ') << node->title << " (" << node->evidenceId << ")\n";
    printSideways(node->left, depth + 1, out);
}
