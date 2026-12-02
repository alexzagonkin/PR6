// linkmonitor.cpp
#include "linkmonitor.h"

LinkMonitor::LinkMonitor(QObject *parent) : QObject(parent) {
    m_silence.start();
}

void LinkMonitor::onPacketReceived() {
    m_silence.restart();
    if (m_state != LinkState::Normal && m_state != LinkState::AutoRTL) {
        m_state = LinkState::Normal;
        emit linkStateChanged(m_state);
    }
}

void LinkMonitor::setAutoRTL() {
    m_state = LinkState::AutoRTL;
    emit linkStateChanged(m_state);
}

void LinkMonitor::checkTimeout() {
    if (m_state == LinkState::AutoRTL) return;
    qint64 ms = m_silence.elapsed();
    LinkState next = m_state;

    if (ms > 3000) next = LinkState::Lost;
    else if (ms > 1000) next = LinkState::Degraded;
    else next = LinkState::Normal;

    if (next != m_state) {
        m_state = next;
        emit linkStateChanged(m_state);
    }
}
