#pragma once
#include <QAbstractItemModel>
#include <QStringList>
#include <QVector>
#include <QHash>
#include <memory>
#include <vector>

class VirtualFileTreeModel : public QAbstractItemModel
{
    Q_OBJECT
    Q_PROPERTY(QStringList filePaths READ filePaths WRITE setFilePaths NOTIFY filePathsChanged)

public:
    explicit VirtualFileTreeModel(QObject *parent = nullptr);

    QStringList filePaths() const;
    void setFilePaths(const QStringList &paths);

    Q_INVOKABLE void loadFromPaths(const QStringList &paths);

    // QAbstractItemModel interface
    QModelIndex index(int row, int column, const QModelIndex &parent) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent) const override;
    int columnCount(const QModelIndex &parent) const override;
    QVariant data(const QModelIndex &index, int role) const override;

signals:
    void filePathsChanged();

private:
    struct Node {
        QString name;
        bool isFile = false;
        Node *parent = nullptr;
        // Узлы хранятся в стабильных кучевых ячейках (unique_ptr), поэтому
        // добавление детей не инвалидирует указатели из internalPointer.
        std::vector<std::unique_ptr<Node>> children;
    };

    std::unique_ptr<Node> m_root;
    void buildTree(const QStringList &paths);
    QModelIndex indexForNode(const Node *node, int column) const;
    Node *nodeFromIndex(const QModelIndex &index) const;

    QStringList m_filePaths;
};

