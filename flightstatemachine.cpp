// flightstatemachine.cpp
#include "flightstatemachine.h"

bool FlightStateMachine::allowed(FlightMode from, FlightMode to) {
    if (to == FlightMode::Fault || to == FlightMode::AutoRTL) return true;
    switch (from) {
    case FlightMode::Idle: return to == FlightMode::Armed;
    case FlightMode::Armed: return to == FlightMode::Takeoff;
    case FlightMode::Takeoff: return to == FlightMode::Cruise;
    case FlightMode::Cruise: return to == FlightMode::Return || to == FlightMode::Land;
    case FlightMode::Return: return to == FlightMode::Land;
    case FlightMode::Land: return to == FlightMode::Idle;
    default: return false;
    }
}

bool FlightStateMachine::requestTransition(FlightMode next) {
    if (!allowed(m_current, next)) {
        emit transitionRejected(m_current, next, "Недопустимый переход");
        return false;
    }
    m_current = next;
    emit modeChanged(m_current);
    return true;
}

void FlightStateMachine::forceFault(const QString &reason) {
    Q_UNUSED(reason);
    m_current = FlightMode::Fault;
    emit modeChanged(m_current);
}
