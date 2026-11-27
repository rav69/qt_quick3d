#include "VirtualFileTreeModel.h"
#include <QDebug>

VirtualFileTreeModel::VirtualFileTreeModel(QObject *parent)
    : QAbstractItemModel(parent)
    , m_root(new Node)
{
    m_root->name = "/";
    m_root->isFile = false;
}

QStringList VirtualFileTreeModel::filePaths() const { return m_filePaths; }

void VirtualFileTreeModel::setFilePaths(const QStringList &paths)
{
    qDebug() << "groupingFilesReceived F:" << paths;

    if (m_filePaths == paths) return;
    m_filePaths = paths;
    buildTree(paths);
    emit filePathsChanged();
}

void VirtualFileTreeModel::loadFromPaths(const QStringList &paths)
{
    setFilePaths(paths);
}

void VirtualFileTreeModel::buildTree(const QStringList &paths)
{
    beginResetModel();
    m_root.reset(new Node);
    m_root->name = "/";
    m_root->isFile = false;

    for (const QString &fullPath : paths) {
        QStringList parts = fullPath.split('/', Qt::SkipEmptyParts);
        Node *current = m_root.get();

        for (int i = 0; i < parts.size(); ++i) {
            const QString &part = parts[i];
            bool isFile = (i == parts.size() - 1);

            // ищем дочерний узел с таким именем
            Node *next = nullptr;
            for (const auto &child : current->children) {
                if (child->name == part) {
                    next = child.get();
                    break;
                }
            }
            if (!next) {
                auto newNode = std::make_unique<Node>();
                newNode->name = part;
                newNode->isFile = isFile;
                newNode->parent = current;
                next = newNode.get();
                current->children.push_back(std::move(newNode));
            }
            current = next;
        }
    }
    endResetModel();
}

QModelIndex VirtualFileTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent)) return QModelIndex();
    Node *parentNode = nodeFromIndex(parent);
    if (!parentNode) parentNode = m_root.get();
    if (row < 0 || row >= static_cast<int>(parentNode->children.size())) return QModelIndex();
    return createIndex(row, column, parentNode->children[row].get());
}

QModelIndex VirtualFileTreeModel::parent(const QModelIndex &child) const
{
    if (!child.isValid()) return QModelIndex();
    Node *childNode = nodeFromIndex(child);
    if (!childNode || !childNode->parent) return QModelIndex();
    Node *parentNode = childNode->parent;
    return indexForNode(parentNode, child.column());
}

int VirtualFileTreeModel::rowCount(const QModelIndex &parent) const
{
    Node *parentNode = nodeFromIndex(parent);
    if (!parentNode) parentNode = m_root.get();
    return static_cast<int>(parentNode->children.size());
}

int VirtualFileTreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return 1; // только имя
}

QVariant VirtualFileTreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) return QVariant();
    Node *node = nodeFromIndex(index);
    if (!node) return QVariant();
    if (role == Qt::DisplayRole) return node->name;
    if (role == Qt::DecorationRole) {
        return node->isFile ? "file" : "folder";
    }
    return QVariant();
}

QModelIndex VirtualFileTreeModel::indexForNode(const Node *node, int column) const
{
    if (!node || node == m_root.get()) return QModelIndex();
    Node *parentNode = node->parent;
    if (!parentNode) return QModelIndex();
    for (int row = 0; row < static_cast<int>(parentNode->children.size()); ++row) {
        if (parentNode->children[row].get() == node) {
            return createIndex(row, column, const_cast<Node*>(node));
        }
    }
    return QModelIndex();
}

VirtualFileTreeModel::Node *VirtualFileTreeModel::nodeFromIndex(const QModelIndex &index) const
{
    if (!index.isValid()) return nullptr;
    return static_cast<Node*>(index.internalPointer());
}
