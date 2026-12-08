#include "TreeController.h"

#include "TreeModel.h"

namespace {

// 递归辅助：增 / 删 / 改名 / 查找（源数据是嵌套结构，操作只能递归走）
bool addToNode(QList<TreeNode>& nodes, const QString& parentId,
               const TreeNode& child, bool& done) {
    for (TreeNode& n : nodes) {
        if (n.id == parentId) {
            n.children << child;
            done = true;
            return true;
        }
        if (addToNode(n.children, parentId, child, done))
            return true;
    }
    return false;
}

bool removeFromList(QList<TreeNode>& nodes, const QString& id, bool& removed) {
    for (int i = 0; i < nodes.size(); ++i) {
        if (nodes.at(i).id == id) {
            nodes.removeAt(i);
            removed = true;
            return true;
        }
        if (removeFromList(nodes[i].children, id, removed))
            return true;
    }
    return false;
}

bool renameInList(QList<TreeNode>& nodes, const QString& id, const QString& newLabel) {
    for (TreeNode& n : nodes) {
        if (n.id == id) {
            n.label = newLabel;
            return true;
        }
        if (renameInList(n.children, id, newLabel))
            return true;
    }
    return false;
}

const TreeNode* findNodeIn(const QList<TreeNode>& nodes, const QString& id) {
    for (const TreeNode& n : nodes) {
        if (n.id == id)
            return &n;
        if (const TreeNode* r = findNodeIn(n.children, id))
            return r;
    }
    return nullptr;
}

bool hasChildrenIn(const QList<TreeNode>& nodes, const QString& id) {
    const TreeNode* n = findNodeIn(nodes, id);
    return n != nullptr && !n->children.isEmpty();
}

}   // namespace

TreeController::TreeController(QObject* parent) : QObject(parent) {
    m_model = new TreeModel(this);
    seed();
    rebuild();
}

QAbstractItemModel* TreeController::model() const {
    return m_model;
}

// ── 初始数据：监控设备树（真机 = SDK 设备树回调填这里）─────────
void TreeController::seed() {
    m_nodes.clear();

    TreeNode live;
    live.id = QStringLiteral("live");
    live.label = QStringLiteral("实时预览");

    TreeNode gate;
    gate.id = QStringLiteral("live-gate");
    gate.label = QStringLiteral("园区大门");
    TreeNode gateC1;
    gateC1.id = QStringLiteral("gate-c1");
    gateC1.label = QStringLiteral("通道 01");
    gateC1.badge = 3;
    TreeNode gateC2;
    gateC2.id = QStringLiteral("gate-c2");
    gateC2.label = QStringLiteral("通道 02");
    gateC2.badge = 1;
    gate.children << gateC1 << gateC2;

    TreeNode wh;
    wh.id = QStringLiteral("live-wh");
    wh.label = QStringLiteral("仓库北门");
    TreeNode whC1;
    whC1.id = QStringLiteral("wh-c1");
    whC1.label = QStringLiteral("通道 01");
    wh.children << whC1;

    live.children << gate << wh;

    TreeNode playback;
    playback.id = QStringLiteral("playback");
    playback.label = QStringLiteral("录像回放");
    TreeNode pbSearch;
    pbSearch.id = QStringLiteral("pb-search");
    pbSearch.label = QStringLiteral("录像检索");
    TreeNode pbLocal;
    pbLocal.id = QStringLiteral("pb-local");
    pbLocal.label = QStringLiteral("本地录像");
    pbLocal.badge = 12;
    playback.children << pbSearch << pbLocal;

    TreeNode device;
    device.id = QStringLiteral("device");
    device.label = QStringLiteral("设备管理");
    TreeNode devList;
    devList.id = QStringLiteral("dev-list");
    devList.label = QStringLiteral("设备列表");
    TreeNode devGroup;
    devGroup.id = QStringLiteral("dev-group");
    devGroup.label = QStringLiteral("分组管理");
    TreeNode grpA;
    grpA.id = QStringLiteral("grp-a");
    grpA.label = QStringLiteral("厂区 A");
    TreeNode grpB;
    grpB.id = QStringLiteral("grp-b");
    grpB.label = QStringLiteral("厂区 B");
    devGroup.children << grpA << grpB;
    device.children << devList << devGroup;

    TreeNode sys;
    sys.id = QStringLiteral("sys");
    sys.label = QStringLiteral("系统设置");
    TreeNode sysUser;
    sysUser.id = QStringLiteral("sys-user");
    sysUser.label = QStringLiteral("用户权限");
    TreeNode sysLog;
    sysLog.id = QStringLiteral("sys-log");
    sysLog.label = QStringLiteral("操作日志");
    sys.children << sysUser << sysLog;

    m_nodes << live << playback << device << sys;

    m_expanded[QStringLiteral("live")] = true;
    m_expanded[QStringLiteral("device")] = true;
    m_selectedId = QStringLiteral("gate-c1");
}

// ── 拍平：树 → 一维行数组（在 C++ 侧完成）────────────────────
void TreeController::flattenInto(const QList<TreeNode>& nodes, int level,
                                 QVector<FlatRow>& out) const {
    for (const TreeNode& n : nodes) {
        const bool hasKids = !n.children.isEmpty();
        const bool open = hasKids && m_expanded.value(n.id, false);

        FlatRow row;
        row.id = n.id;
        row.label = n.label;
        row.level = level;
        row.expanded = open;
        row.hasChildren = hasKids;
        row.selected = (n.id == m_selectedId);
        row.badge = n.badge;
        out << row;

        if (hasKids && open)
            flattenInto(n.children, level + 1, out);
    }
}

void TreeController::rebuild() {
    QVector<FlatRow> rows;
    flattenInto(m_nodes, 0, rows);

    m_model->setRows(rows);          // 整表 reset（教学版；工程版做增量）
    m_visibleRows = rows.size();
    m_totalNodes = countNodes(m_nodes);
    emit treeChanged();
}

// ── QML → C++ ──────────────────────────────────────────────
void TreeController::toggle(const QString& id) {
    if (id.isEmpty())
        return;
    m_expanded[id] = !m_expanded.value(id, false);
    rebuild();
}

void TreeController::activate(const QString& id) {
    if (id == m_selectedId)
        return;
    m_selectedId = id;
    rebuild();
    emit activated(id, pathOfSelected());
}

// ── C++ → QML ──────────────────────────────────────────────
void TreeController::expandAll() {
    QStringList ids;
    collectIds(m_nodes, ids);
    for (const QString& id : ids)
        if (hasChildrenIn(m_nodes, id))
            m_expanded[id] = true;
    rebuild();
}

void TreeController::collapseAll() {
    QStringList ids;
    collectIds(m_nodes, ids);
    for (const QString& id : ids)
        if (hasChildrenIn(m_nodes, id))
            m_expanded[id] = false;
    rebuild();
}

void TreeController::addChildTo(const QString& parentId) {
    TreeNode child;
    child.id = nextId();
    child.label = QStringLiteral("新节点 %1").arg(m_seq - 100);

    bool done = false;
    if (parentId.isEmpty()) {
        m_nodes << child;
        done = true;
    } else {
        addToNode(m_nodes, parentId, child, done);
        if (done)
            m_expanded[parentId] = true;   // 展开父节点，让新行可见
    }
    if (done)
        rebuild();
}

void TreeController::removeSelected() {
    if (m_selectedId.isEmpty())
        return;
    bool removed = false;
    removeFromList(m_nodes, m_selectedId, removed);
    if (removed)
        m_selectedId.clear();
    rebuild();
}

void TreeController::renameSelected(const QString& newLabel) {
    if (m_selectedId.isEmpty() || newLabel.trimmed().isEmpty())
        return;
    renameInList(m_nodes, m_selectedId, newLabel.trimmed());
    rebuild();
}

// ── 查询 ───────────────────────────────────────────────────
QString TreeController::pathOfSelected() const {
    QStringList path;
    return collectPath(m_nodes, m_selectedId, path) ? path.join(QStringLiteral(" / "))
                                                    : QString();
}

bool TreeController::collectPath(const QList<TreeNode>& nodes, const QString& id,
                                 QStringList& path) const {
    for (const TreeNode& n : nodes) {
        path << n.label;
        if (n.id == id)
            return true;
        if (collectPath(n.children, id, path))
            return true;
        path.removeLast();
    }
    return false;
}

int TreeController::countNodes(const QList<TreeNode>& nodes) const {
    int n = 0;
    for (const TreeNode& node : nodes) {
        n += 1;
        n += countNodes(node.children);
    }
    return n;
}

void TreeController::collectIds(const QList<TreeNode>& nodes, QStringList& ids) const {
    for (const TreeNode& n : nodes) {
        ids << n.id;
        collectIds(n.children, ids);
    }
}

QString TreeController::nextId() {
    return QStringLiteral("n%1").arg(++m_seq);
}
