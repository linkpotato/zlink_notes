#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QVector>

class QAbstractItemModel;
class TreeModel;

#include "TreeModel.h"   // FlatRow 定义在这里，flattenInto 的签名要用

// 源数据节点（嵌套，来自业务层：真机 = SDK 设备树回调）
struct TreeNode {
    QString id;
    QString label;
    int badge = 0;
    QList<TreeNode> children;
};

// 业务层控制器：持有源数据（嵌套）+ 展开状态 + 选中状态，
// 把"拍平"这一步放在 C++ 侧完成，QML 只负责渲染。
//
// 数据交互（C++ → QML）：
//   model      属性：拍平后的行模型（QAbstractListModel，角色 = id/label/level/...）
//   visibleRows / totalNodes：带 NOTIFY 的属性，右侧 C++ 面板实时刷新
// 动作交互（QML → C++）：
//   toggle / activate 等 Q_INVOKABLE，QML 点击行时直接调用
// 动作交互（C++ → QML）：
//   expandAll / collapseAll / activate(id) 由右侧按钮调用，QML 跟着变
class TreeController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel* model READ model CONSTANT) // 绑定 ListView { model: controller.model } // 永远绑定不变
    Q_PROPERTY(int visibleRows READ visibleRows NOTIFY treeChanged)
    Q_PROPERTY(int totalNodes READ totalNodes NOTIFY treeChanged)
    // Q_PROPERTY(类型 名字 READ 读函数 [WRITE 写函数] [NOTIFY 变更信号] [CONSTANT])
    /*
    类型：QML 认识的基础类型（int/QString/bool/…）或已注册的指针类型；
    名字：QML 里通过这个名字访问（controller.visibleRows）；
    READ：C++ 里谁负责读出值（这里是同名成员函数）；
    NOTIFY：值变了时由哪个信号通知（QML 绑定靠它自动刷新）；
    CONSTANT：声明“这个属性的值永远不变”，与 NOTIFY 互斥（二选一）。
    */
public:
    explicit TreeController(QObject* parent = nullptr);

    QAbstractItemModel* model() const;
    int visibleRows() const { return m_visibleRows; }
    int totalNodes() const { return m_totalNodes; }

    // ── QML → C++（QML 点击行时调用）────────────────────────
    Q_INVOKABLE void toggle(const QString& id);            // 展开/折叠
    Q_INVOKABLE void activate(const QString& id);          // 选中并上报

    // ── C++ → QML（右侧面板按钮调用）────────────────────────
    Q_INVOKABLE void expandAll();
    Q_INVOKABLE void collapseAll();
    Q_INVOKABLE void addChildTo(const QString& parentId);  // 空字符串 = 加到根
    Q_INVOKABLE void removeSelected();
    Q_INVOKABLE void renameSelected(const QString& newLabel);

    Q_INVOKABLE QString selectedId() const { return m_selectedId; }
    Q_INVOKABLE QString pathOfSelected() const;

signals:
    // QML 点击 → C++ 面板收到（id + 路径，上层不猜树结构）
    void activated(const QString& id, const QString& path);
    // 树任何变化（增删改/展开/选中）→ 统计刷新
    void treeChanged();

private:
    void seed();
    void rebuild();
    void flattenInto(const QList<TreeNode>& nodes, int level, QVector<FlatRow>& out) const;
    bool collectPath(const QList<TreeNode>& nodes, const QString& id, QStringList& path) const;
    int countNodes(const QList<TreeNode>& nodes) const;
    void collectIds(const QList<TreeNode>& nodes, QStringList& ids) const;
    QString nextId();

    QList<TreeNode> m_nodes;         // 源数据（嵌套）
    QHash<QString, bool> m_expanded; // 展开状态（视图状态，不进源数据）
    QString m_selectedId;            // 选中意图（id 锚点，不是行号）
    TreeModel* m_model = nullptr;
    int m_visibleRows = 0;
    int m_totalNodes = 0;
    int m_seq = 100;
};
