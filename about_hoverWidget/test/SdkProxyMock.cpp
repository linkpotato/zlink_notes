#include "SdkProxyMock.h"

#include <QHash>

#include <string>

#include <windows.h>

namespace {

QHash<quintptr, WNDPROC> g_oldProc;   // hwnd -> 原窗口过程（归还时还原）
int g_eaten = 0;                      // 被“SDK”吞掉的鼠标消息总数

bool isMouseMessage(UINT msg) {
    switch (msg) {
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDBLCLK:
    case WM_MOUSEWHEEL:
    case WM_MOUSELEAVE:
    case WM_SETCURSOR:
        return true;
    default:
        return false;
    }
}

// “SDK 的窗口过程”：
//   鼠标消息 → 吞掉（这就是之前说的“被接管后 Qt 收不到鼠标”）
//   WM_PAINT / WM_ERASEBKGND → 拦下（画面由代理推帧，不允许系统/Qt 插手）
//   其余 → 转给原来的 Qt 窗口过程
LRESULT CALLBACK proxyWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (isMouseMessage(msg)) {
        ++g_eaten;
        return 0;
    }

    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        ::BeginPaint(hwnd, &ps);
        ::EndPaint(hwnd, &ps);
        return 0;
    }

    if (msg == WM_ERASEBKGND)
        return 1;

    const quintptr key = reinterpret_cast<quintptr>(hwnd);

    // 窗口销毁：顺手把记录摘掉，避免悬挂
    if (msg == WM_NCDESTROY) {
        WNDPROC old = g_oldProc.take(key);
        return old ? ::CallWindowProcW(old, hwnd, msg, wParam, lParam)
                   : ::DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    WNDPROC old = g_oldProc.value(key, nullptr);
    return old ? ::CallWindowProcW(old, hwnd, msg, wParam, lParam)
               : ::DefWindowProcW(hwnd, msg, wParam, lParam);
}

}   // namespace

SdkProxyMock::SdkProxyMock(QObject* parent) : QObject(parent) {
    m_renderTimer.setInterval(60);   // 约 16fps 推帧，模拟 SDK 的渲染循环
    connect(&m_renderTimer, &QTimer::timeout, this, &SdkProxyMock::tick);
}

SdkProxyMock::~SdkProxyMock() {
    detachAll();
}

// ── SdkPlayer 接口 ─────────────────────────────────────────

bool SdkProxyMock::startPlay(WId hwnd, const QString& channel) {
    return attach(hwnd, channel);
}

bool SdkProxyMock::stopPlay(WId hwnd) {
    return detach(hwnd);
}

void SdkProxyMock::stopAll() {
    detachAll();
}

QString SdkProxyMock::statusText() const {
    const Stats s = stats();
    return QStringLiteral("模拟 SDK 已接管 %1 路 · 帧 %2 · 吞鼠标 %3 条")
        .arg(s.attached)
        .arg(s.frames)
        .arg(s.eaten);
}

// ── 低层操作 ───────────────────────────────────────────────

bool SdkProxyMock::attach(WId hwndId, const QString& channelText) {
    HWND hwnd = reinterpret_cast<HWND>(quintptr(hwndId));
    if (!hwnd || !::IsWindow(hwnd))
        return false;   // 拿不到有效 HWND —— 裸 QWidget（没有 WA_NativeWindow）会走到这里

    const quintptr key = reinterpret_cast<quintptr>(hwnd);
    if (m_sessions.contains(key))
        return true;    // 已接管，幂等

    Session s;
    s.hwnd = key;
    s.text = channelText;

    const LONG_PTR old = ::SetWindowLongPtrW(
        hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&proxyWndProc));
    s.oldProc = static_cast<quintptr>(old);

    g_oldProc.insert(key, reinterpret_cast<WNDPROC>(old));
    m_sessions.insert(key, s);

    if (!m_renderTimer.isActive())
        m_renderTimer.start();
    tick();               // 立刻给这一路推一帧，避免启动瞬间空白

    return true;
}

bool SdkProxyMock::detach(WId hwndId) {
    const quintptr key = reinterpret_cast<quintptr>(hwndId);
    const Session s = m_sessions.take(key);
    if (s.hwnd == 0)
        return false;

    HWND hwnd = reinterpret_cast<HWND>(s.hwnd);
    if (::IsWindow(hwnd)) {
        ::SetWindowLongPtrW(hwnd, GWLP_WNDPROC,
                            static_cast<LONG_PTR>(s.oldProc));
        ::InvalidateRect(hwnd, nullptr, TRUE);   // 让 Qt 重画（此时是“未接代理”占位）
    }
    g_oldProc.remove(key);

    if (m_sessions.isEmpty())
        m_renderTimer.stop();

    return true;
}

void SdkProxyMock::detachAll() {
    const QList<quintptr> keys = m_sessions.keys();
    for (quintptr key : keys)
        detach(key);
}

bool SdkProxyMock::attached(WId hwndId) const {
    return m_sessions.contains(reinterpret_cast<quintptr>(hwndId));
}

SdkProxyMock::Stats SdkProxyMock::stats() const {
    Stats s;
    s.attached = m_sessions.size();
    s.frames = 0;
    for (auto it = m_sessions.constBegin(); it != m_sessions.constEnd(); ++it)
        s.frames += it.value().frame;
    s.eaten = g_eaten;
    return s;
}

// GDI 直绘推帧：和 Qt 的绘制体系完全无关，证明“画面是代理画的”
void SdkProxyMock::tick() {
    for (auto it = m_sessions.begin(); it != m_sessions.end(); ++it) {
        Session& s = it.value();

        HWND hwnd = reinterpret_cast<HWND>(s.hwnd);
        if (!::IsWindow(hwnd) || !::IsWindowVisible(hwnd))
            continue;

        RECT rc;
        ::GetClientRect(hwnd, &rc);
        const int w = rc.right - rc.left;
        const int h = rc.bottom - rc.top;
        if (w <= 0 || h <= 0)
            continue;

        HDC dc = ::GetDC(hwnd);

        // 1) 底色
        HBRUSH bg = ::CreateSolidBrush(RGB(10, 22, 32));
        ::FillRect(dc, &rc, bg);
        ::DeleteObject(bg);

        // 2) 移动的扫描条：证明画面在动、是代理在推帧
        const int y = int((s.frame * 7) % (h + 40)) - 20;
        HBRUSH bar = ::CreateSolidBrush(RGB(47, 129, 247));
        const RECT barRc = { 0, y, w, y + 2 };
        ::FillRect(dc, &barRc, bar);
        ::DeleteObject(bar);

        // 3) 文字：通道号 + 帧号 + 被吞消息数
        ::SetBkMode(dc, TRANSPARENT);
        ::SetTextColor(dc, RGB(150, 190, 220));

        const QString line1 = s.text + QStringLiteral("  ·  模拟 SDK GDI 直绘");
        std::wstring w1 = line1.toStdWString();
        RECT rc1 = { 12, 10, w - 12, 36 };
        ::DrawTextW(dc, w1.c_str(), -1, &rc1, DT_LEFT | DT_TOP | DT_SINGLELINE);

        const QString line2 = QStringLiteral("帧 %1 · 已吞鼠标消息 %2 条")
                                  .arg(s.frame)
                                  .arg(g_eaten);
        std::wstring w2 = line2.toStdWString();
        RECT rc2 = { 12, h - 34, w - 12, h - 10 };
        ::DrawTextW(dc, w2.c_str(), -1, &rc2, DT_LEFT | DT_BOTTOM | DT_SINGLELINE);

        ::ReleaseDC(hwnd, dc);
        ++s.frame;
    }
}
