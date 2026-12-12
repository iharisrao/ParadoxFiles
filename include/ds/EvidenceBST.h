#pragma once

#include <ostream>
#include <string>

class EvidenceBST
{
public:
    EvidenceBST();
    ~EvidenceBST();

    EvidenceBST(const EvidenceBST&) = delete;
    EvidenceBST& operator=(const EvidenceBST&) = delete;

    bool insert(const std::string& title, const std::string& evidenceId);
    bool remove(const std::string& title, const std::string& evidenceId);
    bool searchByTitle(const std::string& title, std::string& evidenceId) const;
    bool contains(const std::string& title, const std::string& evidenceId) const;

    int count() const;
    int height() const;
    bool isEmpty() const;
    void clear();

    bool inorderAt(int index, std::string& title, std::string& evidenceId) const;
    std::string inorder() const;
    std::string preorder() const;
    std::string postorder() const;
    void displayTree(std::ostream& out) const;

private:
    struct Node
    {
        std::string title;
        std::string key;
        std::string evidenceId;
        Node* left;
        Node* right;
    };

    static std::string toLower(const std::string& text);
    static int compare(const std::string& keyA, const std::string& idA, const std::string& keyB, const std::string& idB);
    static void addToList(std::string& list, const std::string& title);

    Node* insertNode(Node* node, const std::string& title, const std::string& key, const std::string& evidenceId, bool& inserted);
    Node* removeNode(Node* node, const std::string& key, const std::string& evidenceId, bool& removed);
    Node* findMin(Node* node) const;
    int heightOf(Node* node) const;
    void destroy(Node* node);
    bool findAt(Node* node, int& remaining, std::string& title, std::string& evidenceId) const;
    void inorderWalk(Node* node, std::string& list) const;
    void preorderWalk(Node* node, std::string& list) const;
    void postorderWalk(Node* node, std::string& list) const;
    void printSideways(Node* node, int depth, std::ostream& out) const;

    Node* root;
    int nodeCount;
};
