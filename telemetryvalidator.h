// telemetryvalidator.h
#ifndef TELEMETRYVALIDATOR_H
#define TELEMETRYVALIDATOR_H

#include <QObject>
#include <QMap>
#include <QDateTime>

class TelemetryValidator : public QObject {
    Q_OBJECT
public:
    explicit TelemetryValidator(QObject *parent = nullptr);
    bool validate(quint8 sysid, double lat, double lon, double alt);

signals:
    void dataRejected(quint8 sysid, const QString &reason);
    void quarantineStarted(quint8 sysid);
    void quarantineEnded(quint8 sysid);

private:
    struct SysState {
        int errorCount = 0;
        double lastAlt = 0.0;
        bool hasLast = false;
        QDateTime quarantineUntil;
    };
    QMap<quint8, SysState> m_states;
};

#endif
