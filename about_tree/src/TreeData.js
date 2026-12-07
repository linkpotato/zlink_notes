// TreeData.js —— 树的静态数据 + 纯函数（与 UI 无关）
//
// 三个最小单位：
//   节点对象 { id, label, children?, badge? }   ← id 是唯一锚点
//   拍平行   { id, label, level, expanded, hasChildren, hit, badge }
//   视图状态 expandedMap（不写进节点数据）
//
// 本文件刻意不用 .pragma library：每个 Step 导入时各拿一份干净副本，互不污染。

var tree = [
    { id: "live", label: "实时预览", children: [
        { id: "live-gate", label: "园区大门", children: [
            { id: "gate-c1", label: "通道 01", badge: 3 },
            { id: "gate-c2", label: "通道 02", badge: 1 }
        ] },
        { id: "live-wh", label: "仓库北门", children: [
            { id: "wh-c1", label: "通道 01" }
        ] }
    ] },
    { id: "playback", label: "录像回放", children: [
        { id: "pb-search", label: "录像检索" },
        { id: "pb-local", label: "本地录像", badge: 12 }
    ] },
    { id: "device", label: "设备管理", children: [
        { id: "dev-list", label: "设备列表" },
        { id: "dev-group", label: "分组管理", children: [
            { id: "grp-a", label: "厂区 A" },
            { id: "grp-b", label: "厂区 B" }
        ] }
    ] },
    { id: "sys", label: "系统设置", children: [
        { id: "sys-user", label: "用户权限" },
        { id: "sys-log", label: "操作日志" }
    ] }
];

// ── 拍平：把"当前展开态 + 过滤条件"下的可见节点压成一维行数组 ──────
// 展开/折叠不是递归显示隐藏，而是重建这个数组。
function flatten(nodes, expandedMap, filter, expandAll) {
    var needle = (filter || "").toLowerCase();
    var out = [];

    function walk(list, level) {
        for (var i = 0; i < list.length; ++i) {
            var n = list[i];
            var kids = n.children || [];

            // 过滤：自身或子孙都不命中 → 整枝剪掉
            if (needle !== "" && !subtreeMatches(n, needle))
                continue;

            var open = kids.length > 0;
            if (needle !== "")
                open = true;                          // 搜索时强制展开命中路径
            else if (expandAll)
                open = true;
            else
                open = expandedMap[n.id] === true;

            out.push({
                id: n.id, label: n.label, level: level,
                expanded: open, hasChildren: kids.length > 0,
                hit: needle !== "" && n.label.toLowerCase().indexOf(needle) >= 0,
                badge: n.badge || 0
            });

            if (kids.length > 0 && open)
                walk(kids, level + 1);
        }
    }

    walk(nodes, 0);
    return out;
}

function subtreeMatches(n, needle) {
    if (n.label.toLowerCase().indexOf(needle) >= 0)
        return true;
    var kids = n.children || [];
    for (var i = 0; i < kids.length; ++i)
        if (subtreeMatches(kids[i], needle))
            return true;
    return false;
}

// ── 面包屑："实时预览 / 园区大门 / 通道 01" ────────────────────
function pathFor(nodes, id) {
    var out = [];

    function walk(list, trail) {
        for (var i = 0; i < list.length; ++i) {
            var n = list[i];
            var t = trail.concat([n.label]);
            if (n.id === id) { out = t; return true; }
            if (n.children && walk(n.children, t))
                return true;
        }
        return false;
    }

    walk(nodes, []);
    return out.join(" / ");
}

// ── 节点统计 / 查找 ───────────────────────────────────────
function countNodes(nodes) {
    var n = 0;
    for (var i = 0; i < nodes.length; ++i) {
        n += 1;
        if (nodes[i].children)
            n += countNodes(nodes[i].children);
    }
    return n;
}

function findNode(nodes, id) {
    for (var i = 0; i < nodes.length; ++i) {
        var n = nodes[i];
        if (n.id === id)
            return n;
        if (n.children) {
            var r = findNode(n.children, id);
            if (r)
                return r;
        }
    }
    return null;
}

// ── 增删（原地改；本文件只被单个 Step 持有，放心改）────────────
var _seq = 100;

function addChild(nodes, parentId) {
    function rec(list) {
        for (var i = 0; i < list.length; ++i) {
            var n = list[i];
            if (n.id === parentId) {
                n.children = (n.children || []);
                n.children.push({ id: "n" + (_seq++), label: "新节点 " + (_seq - 100) });
                return true;
            }
            if (n.children && rec(n.children))
                return true;
        }
        return false;
    }
    return rec(nodes);
}

function addRoot(nodes) {
    nodes.push({ id: "n" + (_seq++), label: "新节点 " + (_seq - 100) });
    return true;
}

function removeNode(nodes, id) {
    for (var i = 0; i < nodes.length; ++i) {
        var n = nodes[i];
        if (n.id === id) {
            nodes.splice(i, 1);
            return true;
        }
        if (n.children && removeNode(n.children, id))
            return true;
    }
    return false;
}
