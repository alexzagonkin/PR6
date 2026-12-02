// linkmonitor.h
#ifndef LINKMONITOR_H
#define LINKMONITOR_H

#include <QObject>
#include <QElapsedTimer>

enum class LinkState { Normal, Degraded, Lost, Recovering, AutoRTL };

class LinkMonitor : public QObject {
    Q_OBJECT
public:
    explicit LinkMonitor(QObject *parent = nullptr);

public slots:
    void onPacketReceived();
    void checkTimeout();
    void setAutoRTL();

signals:
    void linkStateChanged(LinkState state);

private:
    QElapsedTimer m_silence;
    LinkState m_state = LinkState::Lost;
};

#endif
