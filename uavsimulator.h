// uavsimulator.h
#ifndef UAVSIMULATOR_H
#define UAVSIMULATOR_H

#include <QObject>
#include <QUdpSocket>
#include <QTimer>

class UavSimulator : public QObject {
    Q_OBJECT
public:
    explicit UavSimulator(quint8 sysid, quint16 port, QObject *parent = nullptr);
    void start();

public slots:
    void toggleBadCoords();
    void toggleJump();

private slots:
    void sendTelemetry();

private:
    QUdpSocket *m_socket;
    QTimer *m_timer;
    quint8 m_sysid;
    quint16 m_port;
    quint16 m_seq = 0;
    QHostAddress m_gsAddress;
    quint16 m_gsPort = 0;
    bool m_registered = false;
    double m_alt = 0.0;
    bool m_badCoords = false;
    bool m_doJump = false;
};

#endif
