#pragma once

#include <QString>
#include <QWidget>
#include "core/CaseManager.h"

const int MAX_BST_NODES = 64;

class BstDiagram : public QWidget
{
public:
    explicit BstDiagram(const CaseManager& manager, QWidget* parent = nullptr);

    void rebuild();
    void setHighlight(const QString& evidenceId);
    int nodeCount() const;
    int treeHeight() const;
    bool isBalanced() const;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QRectF boxFor(int index) const;

    const CaseManager& manager;
    QString titles[MAX_BST_NODES];
    QString ids[MAX_BST_NODES];
    int depths[MAX_BST_NODES];
    int parents[MAX_BST_NODES];
    int count;
    int deepest;
    QString highlight;
};
