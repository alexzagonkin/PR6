#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDateTime>
#include <QDebug>
#include <Qt> // <--- ВАЖНО: добавили для выравнивания текста

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("НСУ Практика 6 - Safe Protocol (Вариант 3)");
    resize(1000, 850); // Чуть увеличили высоту для нового графика
    setStyleSheet(R"(
        QMainWindow, QWidget { background-color: #1e1e1e; color: #d4d4d4; font-family: 'Segoe UI'; }
        QGroupBox { border: 1px solid #3c3c3c; border-radius: 6px; margin-top: 10px; font-weight: bold; color: #569cd6; }
        QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top center; padding: 0 5px; }
        QPushButton { background-color: #0e639c; color: white; border: none; padding: 10px; border-radius: 4px; font-weight: bold; font-size: 14px;}
        QPushButton:hover { background-color: #1177bb; }
        QPushButton:disabled { background-color: #3c3c3c; color: #888; }
        QListWidget { background-color: #252526; border: 1px solid #3c3c3c; font-family: 'Consolas'; }
        QLabel { font-family: 'Consolas'; }
    )");

    m_net = new MavlinkManager(this);
    m_fsm = new FlightStateMachine(this);
    m_validator = new TelemetryValidator(this);
    m_link = new LinkMonitor(this);
    m_tracker = new CommandTracker(this);
    m_sim = new UavSimulator(1, 14551, this);

    setupUi();

    connect(m_net, &MavlinkManager::telemetryReceived, this, &MainWindow::onTelemetry);
    connect(m_net, &MavlinkManager::ackReceived, this, &MainWindow::onAck);

    connect(m_validator, &TelemetryValidator::dataRejected, this, [this](quint8 id, QString r){
        log("WARNING", QString("Sys%1: Пакет отклонен - %2").arg(id).arg(r));
    });
    connect(m_validator, &TelemetryValidator::quarantineStarted, this, [this](quint8 id){
        log("CRITICAL", QString("SysID %1 в КАРАНТИНЕ на 10 секунд.").arg(id));
        m_lblTelemetry->setText("ДАННЫЕ НЕДОВЕРЕННЫЕ");
        m_lblTelemetry->setStyleSheet("font-size: 16px; color: #f48771; background: #252526; padding: 15px; border-radius: 5px;");
    });

    connect(m_link, &LinkMonitor::linkStateChanged, this, &MainWindow::onLinkState);
    connect(m_fsm, &FlightStateMachine::modeChanged, this, &MainWindow::onModeChanged);
    connect(m_fsm, &FlightStateMachine::transitionRejected, this, &MainWindow::onTransitionRejected);

    connect(m_tracker, &CommandTracker::triggerResend, this, [this](quint8 id, quint16 port, CmdId cmd){
        m_net->sendCommand(id, port, cmd);
    });
    connect(m_tracker, &CommandTracker::commandTimedOut, this, &MainWindow::onCmdTimeout);

    QTimer *uiTimer = new QTimer(this);
    connect(uiTimer, &QTimer::timeout, m_link, &LinkMonitor::checkTimeout);
    uiTimer->start(1000);

    m_net->start(14540);
    m_sim->start();
    log("INFO", "НСУ и эмулятор запущены.");
}

void MainWindow::setupUi() {
    QWidget *central = new QWidget(this);
    QVBoxLayout *mainLay = new QVBoxLayout(central);

    QHBoxLayout *statusLay = new QHBoxLayout;

    // ЦЕНТРИРУЕМ ТЕКСТ СТАТУСОВ И ДЕЛАЕМ КРАСИВЫЕ УГЛЫ
    m_lblMode = new QLabel("РЕЖИМ: IDLE");
    m_lblMode->setAlignment(Qt::AlignCenter);
    m_lblMode->setStyleSheet("font-size: 18px; font-weight: bold; padding: 10px; background-color: #808080; color: black; border-radius: 5px;");

    m_lblLink = new QLabel("СВЯЗЬ: LOST");
    m_lblLink->setAlignment(Qt::AlignCenter);
    m_lblLink->setStyleSheet("font-size: 18px; font-weight: bold; padding: 10px; background-color: #f48771; color: black; border-radius: 5px;");

    statusLay->addWidget(m_lblMode);
    statusLay->addWidget(m_lblLink);
    mainLay->addLayout(statusLay);

    m_lblTelemetry = new QLabel("Ожидание данных...");
    m_lblTelemetry->setAlignment(Qt::AlignCenter);
    m_lblTelemetry->setStyleSheet("font-size: 16px; color: #4ec9b0; background: #252526; padding: 15px; border-radius: 5px;");
    mainLay->addWidget(m_lblTelemetry);

    QGroupBox *gbCmd = new QGroupBox("Командный интерфейс (FSM)");
    QHBoxLayout *cmdLay = new QHBoxLayout(gbCmd);

    // НОВЫЕ НАЗВАНИЯ КНОПОК
    m_btnArm = new QPushButton("АВТОМАТИЧЕСКИЙ РЕЖИМ (ARM)");
    m_btnTakeoff = new QPushButton("ВЗЛЁТ");
    m_btnLand = new QPushButton("ПОСАДКА");
    m_btnFault = new QPushButton("ОТКАЗ (FAULT)");
    m_btnFault->setStyleSheet("background-color: #d9534f;");

    cmdLay->addWidget(m_btnArm);
    cmdLay->addWidget(m_btnTakeoff);
    cmdLay->addWidget(m_btnLand);
    cmdLay->addWidget(m_btnFault);
    mainLay->addWidget(gbCmd);

    QGroupBox *gbSim = new QGroupBox("Сбои эмулятора");
    QHBoxLayout *simLay = new QHBoxLayout(gbSim);

    // НОВЫЕ НАЗВАНИЯ КНОПОК СБОЕВ
    QPushButton *btnBadCoord = new QPushButton("ОШИБКА В ДАННЫХ О КООРДИНАТАХ");
    QPushButton *btnJump = new QPushButton("РЕЗКОЕ ИЗМЕНЕНИЕ ВЫСОТЫ");

    simLay->addWidget(btnBadCoord);
    simLay->addWidget(btnJump);
    mainLay->addWidget(gbSim);

    // ГРАФИК
    m_chart = new HeightChart(this);
    m_chart->setMinimumHeight(200);
    mainLay->addWidget(m_chart);

    m_log = new QListWidget();
    mainLay->addWidget(m_log);

    setCentralWidget(central);

    connect(m_btnArm, &QPushButton::clicked, this, [this](){
        if(m_fsm->requestTransition(FlightMode::Armed)) m_tracker->sendCommand(1, 14551, CMD_ARM);
    });
    connect(m_btnTakeoff, &QPushButton::clicked, this, [this](){
        if(m_fsm->requestTransition(FlightMode::Takeoff)) m_tracker->sendCommand(1, 14551, CMD_TAKEOFF);
    });
    connect(m_btnLand, &QPushButton::clicked, this, [this](){ m_fsm->requestTransition(FlightMode::Land); });
    connect(m_btnFault, &QPushButton::clicked, this, [this](){ m_fsm->forceFault("Отказ сенсора"); });

    connect(btnBadCoord, &QPushButton::clicked, m_sim, &UavSimulator::toggleBadCoords);
    connect(btnJump, &QPushButton::clicked, m_sim, &UavSimulator::toggleJump);

    m_btnArm->setEnabled(false);
    m_btnTakeoff->setEnabled(false);
    m_btnLand->setEnabled(false);
}

void MainWindow::onTelemetry(quint8 sysid, double lat, double lon, double alt) {
    m_link->onPacketReceived();
    bool isValid = m_validator->validate(sysid, lat, lon, alt);
    m_chart->addPoint(alt, !isValid);

    if (!isValid) return;

    m_lblTelemetry->setStyleSheet("font-size: 16px; color: #4ec9b0; background: #252526; padding: 15px; border-radius: 5px;");
    m_lblTelemetry->setText(QString("SysID: %1 | Lat: %2 | Lon: %3 | Alt: %4 м")
                                .arg(sysid).arg(lat, 0, 'f', 4).arg(lon, 0, 'f', 4).arg(alt, 0, 'f', 1));
}

void MainWindow::onAck(quint8 sysid, CmdId cmd) {
    Q_UNUSED(sysid); Q_UNUSED(cmd);
    log("INFO", "Получен ACK (подтверждение команды)");
}

void MainWindow::onLinkState(LinkState state) {
    if (state == LinkState::Normal) {
        m_lblLink->setText("СВЯЗЬ: НОРМА");
        m_lblLink->setStyleSheet("font-size: 18px; font-weight: bold; padding: 10px; background-color: #4ec9b0; color: black; border-radius: 5px;");
        m_btnArm->setEnabled(true);
        m_btnTakeoff->setEnabled(true);
        m_btnLand->setEnabled(true);
    }
    else if (state == LinkState::Degraded) {
        m_lblLink->setText("СВЯЗЬ: ДЕГРАДАЦИЯ");
        m_lblLink->setStyleSheet("font-size: 18px; font-weight: bold; padding: 10px; background-color: #dcdcaa; color: black; border-radius: 5px;");
        log("WARNING", "Канал деградирует.");
    }
    else if (state == LinkState::Lost) {
        m_lblLink->setText("СВЯЗЬ: ПОТЕРЯНА");
        m_lblLink->setStyleSheet("font-size: 18px; font-weight: bold; padding: 10px; background-color: #f48771; color: black; border-radius: 5px;");
        m_btnArm->setEnabled(false);
        m_btnTakeoff->setEnabled(false);
        m_btnLand->setEnabled(false);
        log("CRITICAL", "Связь потеряна! Команды заблокированы.");
    }
}

void MainWindow::onModeChanged(FlightMode mode) {
    QString txt = modeToString(mode);
    m_lblMode->setText("РЕЖИМ: " + txt);

    QString bg = "#333";
    if (mode == FlightMode::Idle) bg = "#808080";
    else if (mode == FlightMode::Armed) bg = "#dcdcaa";
    else if (mode == FlightMode::Fault) bg = "#f48771";
    else bg = "#4ec9b0";

    m_lblMode->setStyleSheet(QString("font-size: 18px; font-weight: bold; padding: 10px; background-color: %1; color: black; border-radius: 5px;").arg(bg));
    log("INFO", "Смена режима: " + txt);
}

void MainWindow::onTransitionRejected(FlightMode from, FlightMode to, const QString &reason) {
    log("WARNING", QString("Отклонен переход %1 -> %2: %3").arg(modeToString(from), modeToString(to), reason));
}

void MainWindow::onCmdTimeout(CmdId cmd, const QString &reason) {
    log("CRITICAL", QString("Тайм-аут команды %1: %2").arg(int(cmd)).arg(reason));
    if (cmd == CMD_TAKEOFF) {
        m_fsm->requestTransition(FlightMode::Armed);
    }
}

void MainWindow::log(const QString &sev, const QString &msg) {
    QString t = QDateTime::currentDateTime().toString("HH:mm:ss");
    QListWidgetItem *item = new QListWidgetItem(QString("[%1] [%2] %3").arg(t, sev, msg));

    if (sev == "CRITICAL") item->setForeground(QBrush(Qt::red));
    else if (sev == "WARNING") item->setForeground(QBrush(Qt::yellow));
    else item->setForeground(QBrush(Qt::green));

    m_log->addItem(item);
    m_log->scrollToBottom();
}

QString MainWindow::modeToString(FlightMode m) {
    switch (m) {
    case FlightMode::Idle: return "IDLE";
    case FlightMode::Armed: return "ARMED";
    case FlightMode::Takeoff: return "TAKEOFF";
    case FlightMode::Cruise: return "CRUISE";
    case FlightMode::Land: return "LAND";
    case FlightMode::Fault: return "FAULT";
    case FlightMode::AutoRTL: return "AUTO_RTL";
    default: return "UNKNOWN";
    }
}
