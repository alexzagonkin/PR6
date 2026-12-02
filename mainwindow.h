#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>

#include "mavlinkmanager.h"
#include "flightstatemachine.h"
#include "telemetryvalidator.h"
#include "linkmonitor.h"
#include "commandtracker.h"
#include "uavsimulator.h"
#include "heightchart.h" // <-- Наш новый график

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);

private slots:
    void onTelemetry(quint8 sysid, double lat, double lon, double alt);
    void onAck(quint8 sysid, CmdId cmd);
    void onLinkState(LinkState state);
    void onModeChanged(FlightMode mode);
    void onTransitionRejected(FlightMode from, FlightMode to, const QString &reason);
    void onCmdTimeout(CmdId cmd, const QString &reason);

private:
    void setupUi();
    void log(const QString &sev, const QString &msg);
    QString modeToString(FlightMode m);

    MavlinkManager *m_net;
    FlightStateMachine *m_fsm;
    TelemetryValidator *m_validator;
    LinkMonitor *m_link;
    CommandTracker *m_tracker;
    UavSimulator *m_sim;

    // UI Элементы
    QLabel *m_lblMode;
    QLabel *m_lblLink;
    QLabel *m_lblTelemetry;
    HeightChart *m_chart; // <-- Указатель на график
    QListWidget *m_log;
    QPushButton *m_btnArm;
    QPushButton *m_btnTakeoff;
    QPushButton *m_btnLand;
    QPushButton *m_btnFault;
};

#endif
