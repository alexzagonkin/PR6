// mavlinkmanager.h
#ifndef MAVLINKMANAGER_H
#define MAVLINKMANAGER_H

#include <QObject>
#include <QUdpSocket>
#include "protocolheader.h"

class MavlinkManager : public QObject {
    Q_OBJECT
public:
    explicit MavlinkManager(QObject *parent = nullptr);
    bool start(quint16 port);
    void sendCommand(quint8 sysid, quint16 dronePort, CmdId cmd);

signals:
    void telemetryReceived(quint8 sysid, double lat, double lon, double alt);
    void ackReceived(quint8 sysid, CmdId cmd);
    void crcError();

private slots:
    void onReadyRead();

private:
    QUdpSocket *m_socket;
};

#endif
