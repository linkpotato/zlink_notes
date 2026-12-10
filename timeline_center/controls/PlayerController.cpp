#include "PlayerController.h"

namespace {
const qint64 kFrameMs = 40;          // 25fps，一帧 40ms
const qint64 kTenSeconds = 10000;
}

PlayerController::PlayerController(QObject* parent)
    : QObject(parent) {
}

void PlayerController::togglePlayback() {
    setMode(m_mode == Playback ? Idle : Playback);
}

void PlayerController::toggleLive() {
    setMode(m_mode == Live ? Idle : Live);
}

void PlayerController::frameBack() {
    emit stepRequested(-kFrameMs);
}

void PlayerController::frameForward() {
    emit stepRequested(kFrameMs);
}

void PlayerController::tenSecondsBack() {
    emit stepRequested(-kTenSeconds);
}

void PlayerController::tenSecondsForward() {
    emit stepRequested(kTenSeconds);
}

void PlayerController::zoomOut() {
    emit zoomStepRequested(-1);      // 档位变小 = 视野变大
}

void PlayerController::zoomIn() {
    emit zoomStepRequested(+1);
}

void PlayerController::setMode(int mode) {
    mode = qBound(int(Idle), mode, int(Live));
    if (mode == m_mode) return;
    m_mode = mode;
    emit modeChanged();
}

void PlayerController::setZoomText(const QString& text) {
    if (text == m_zoomText) return;
    m_zoomText = text;
    emit zoomTextChanged();
}

void PlayerController::setTimeText(const QString& text) {
    if (text == m_timeText) return;
    m_timeText = text;
    emit timeTextChanged();
}
