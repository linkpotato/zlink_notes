#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>

// 拍平行：树在 C++ 侧拍平后的一行（对应 19 里 flatten 的输出）
struct FlatRow {
    QString id;
    QString label;
    int level = 0;
    bool expanded = false;
    bool hasChildren = false;
    bool selected = false;
    int badge = 0;
};

// 行模型：把 QVector<FlatRow> 暴露成 QAbstractListModel。
// QML 的 ListView 直接 model: controller.model，delegate 里用
// model.id / model.level / ...（角色名见 roleNames）。
//
// 教学版用整表 reset（beginResetModel/endResetModel）；
// 工程版应改成 dataChanged / insertRows / removeRows 增量更新。
class TreeModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        LabelRole,
        LevelRole,
        ExpandedRole,
        HasChildrenRole,
        SelectedRole,
        BadgeRole
    };

    explicit TreeModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setRows(const QVector<FlatRow>& rows);

private:
    QVector<FlatRow> m_rows;
};
