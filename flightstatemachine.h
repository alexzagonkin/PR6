// flightstatemachine.h
#ifndef FLIGHTSTATEMACHINE_H
#define FLIGHTSTATEMACHINE_H

#include <QObject>
#include <QString>

enum class FlightMode { Idle, Armed, Takeoff, Cruise, Return, Land, Fault, AutoRTL };

class FlightStateMachine : public QObject {
    Q_OBJECT
public:
    explicit FlightStateMachine(QObject *parent = nullptr) : QObject(parent) {}
    FlightMode mode() const { return m_current; }

public slots:
    bool requestTransition(FlightMode next);
    void forceFault(const QString &reason);

signals:
    void modeChanged(FlightMode mode);
    void transitionRejected(FlightMode from, FlightMode to, const QString &reason);

private:
    bool allowed(FlightMode from, FlightMode to);
    FlightMode m_current = FlightMode::Idle;
};

#endif
