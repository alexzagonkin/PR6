// commandtracker.cpp
#include "commandtracker.h"

CommandTracker::CommandTracker(QObject *parent) : QObject(parent) {
    m_timer = new QTimer(this);
    m_timer->setInterval(500);
    connect(m_timer, &QTimer::timeout, this, &CommandTracker::checkPending);
    m_timer->start();
}

void CommandTracker::sendCommand(quint8 sysid, quint16 port, CmdId cmd) {
    TrackedCmd track;
    track.timer.start();
    track.retries = 0;
    track.sysid = sysid;
    track.port = port;
    m_pending[cmd] = track;
    emit commandSent(cmd);
    emit triggerResend(sysid, port, cmd);
}

void CommandTracker::checkPending() {
    for (auto it = m_pending.begin(); it != m_pending.end(); ) {
        if (it->timer.elapsed() > 1000) {
            if (++(it->retries) < 3) {
                it->timer.restart();
                emit triggerResend(it->sysid, it->port, it.key());
            } else {
                emit commandTimedOut(it.key(), "Нет ACK после 3 попыток");
                it = m_pending.erase(it);
            }
        } else {
            ++it;
        }
    }
}
