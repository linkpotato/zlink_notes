#include "TreeModel.h"

TreeModel::TreeModel(QObject* parent) : QAbstractListModel(parent) {}

int TreeModel::rowCount(const QModelIndex& parent) const {
    Q_UNUSED(parent)
    return m_rows.size();
}

QVariant TreeModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return QVariant();

    const FlatRow& r = m_rows.at(index.row());
    switch (role) {
    case IdRole:           return r.id;
    case LabelRole:        return r.label;
    case LevelRole:        return r.level;
    case ExpandedRole:     return r.expanded;
    case HasChildrenRole:  return r.hasChildren;
    case SelectedRole:     return r.selected;
    case BadgeRole:        return r.badge;
    default:               return QVariant();
    }
}

QHash<int, QByteArray> TreeModel::roleNames() const {
    QHash<int, QByteArray> names;
    names[IdRole] = "id";
    names[LabelRole] = "label";
    names[LevelRole] = "level";
    names[ExpandedRole] = "expanded";
    names[HasChildrenRole] = "hasChildren";
    names[SelectedRole] = "selected";
    names[BadgeRole] = "badge";
    return names;
}

void TreeModel::setRows(const QVector<FlatRow>& rows) {
    beginResetModel();
    m_rows = rows;
    endResetModel();
}
