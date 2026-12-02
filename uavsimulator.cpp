// uavsimulator.cpp
#include "uavsimulator.h"
#include "protocolheader.h"
#include <QNetworkDatagram>
#include <QDebug>

UavSimulator::UavSimulator(quint8 sysid, quint16 port, QObject *parent)
    : QObject(parent), m_sysid(sysid), m_port(port) {
    m_socket = new QUdpSocket(this);
    m_socket->bind(QHostAddress::LocalHost, 14550 + sysid); // Слушаем команды

    m_timer = new QTimer(this);
    m_timer->setInterval(100);
    connect(m_timer, &QTimer::timeout, this, &UavSimulator::sendTelemetry);
}

void UavSimulator::start() { m_timer->start(); }
void UavSimulator::toggleBadCoords() { m_badCoords = !m_badCoords; }
void UavSimulator::toggleJump() { m_doJump = true; }

void UavSimulator::sendTelemetry() {
    // Для простоты эмулятор сразу шлет данные на НСУ (порт 14540)
    m_alt += 0.5; // Набираем по 0.5 метров за тик (это 5 м/с — нормально)
    if (m_alt > 100.0) m_alt = 100.0; // Просто упираемся в потолок
    if (m_doJump) { m_alt = 800.0; m_doJump = false; }

    double lat = m_badCoords ? 999.0 : 55.75;
    double lon = 37.61;

    QByteArray payload;
    payload.append(reinterpret_cast<const char*>(&lat), sizeof(lat));
    payload.append(reinterpret_cast<const char*>(&lon), sizeof(lon));
    payload.append(reinterpret_cast<const char*>(&m_alt), sizeof(m_alt));

    ProtocolHeader hdr;
    hdr.seq = m_seq++;
    hdr.sysid = m_sysid;
    hdr.msgid = MSG_TELEMETRY;
    hdr.payloadLen = payload.size();

    QByteArray packet;
    packet.append(reinterpret_cast<const char*>(&hdr), sizeof(hdr));
    packet.append(payload);
    quint16 crc = calculateCRC16(packet);
    packet.append(reinterpret_cast<const char*>(&crc), 2);

    m_socket->writeDatagram(packet, QHostAddress::LocalHost, 14540);
}
