// commandtracker.h
#ifndef COMMANDTRACKER_H
#define COMMANDTRACKER_H

#include <QObject>
#include <QMap>
#include <QElapsedTimer>
#include <QTimer>
#include "protocolheader.h"

class CommandTracker : public QObject {
    Q_OBJECT
public:
    explicit CommandTracker(QObject *parent = nullptr);
    void sendCommand(quint8 sysid, quint16 port, CmdId cmd);

signals:
    void commandSent(CmdId cmd);
    void commandTimedOut(CmdId cmd, const QString &reason);
    void triggerResend(quint8 sysid, quint16 port, CmdId cmd);

private slots:
    void checkPending();

private:
    struct TrackedCmd {
        QElapsedTimer timer;
        int retries = 0;
        quint8 sysid;
        quint16 port;
    };
    QMap<CmdId, TrackedCmd> m_pending;
    QTimer *m_timer;
};

#endif
