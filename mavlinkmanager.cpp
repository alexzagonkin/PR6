// mavlinkmanager.cpp
#include "mavlinkmanager.h"
#include <QNetworkDatagram>
#include <QDebug>

MavlinkManager::MavlinkManager(QObject *parent) : QObject(parent) {
    m_socket = new QUdpSocket(this);
}

bool MavlinkManager::start(quint16 port) {
    if (!m_socket->bind(QHostAddress::AnyIPv4, port)) return false;
    connect(m_socket, &QUdpSocket::readyRead, this, &MavlinkManager::onReadyRead);
    return true;
}

void MavlinkManager::sendCommand(quint8 sysid, quint16 dronePort, CmdId cmd) {
    Q_UNUSED(sysid);
    QByteArray payload;
    payload.append(static_cast<quint8>(cmd));

    ProtocolHeader hdr;
    hdr.seq = 0;
    hdr.sysid = 255;
    hdr.msgid = MSG_CMD;
    hdr.payloadLen = payload.size();

    QByteArray packet;
    packet.append(reinterpret_cast<const char*>(&hdr), sizeof(hdr));
    packet.append(payload);
    quint16 crc = calculateCRC16(packet);
    packet.append(reinterpret_cast<const char*>(&crc), 2);

    m_socket->writeDatagram(packet, QHostAddress::LocalHost, dronePort);
}

void MavlinkManager::onReadyRead() {
    while (m_socket->hasPendingDatagrams()) {
        QNetworkDatagram dg = m_socket->receiveDatagram();
        QByteArray data = dg.data();
        if (data.size() < (int)(sizeof(ProtocolHeader) + 2)) continue;

        ProtocolHeader* hdr = reinterpret_cast<ProtocolHeader*>(data.data());
        if (hdr->magic != 0xAB) continue;

        quint16 recvCrc = *reinterpret_cast<quint16*>(data.data() + data.size() - 2);
        QByteArray payloadToCheck = data.left(data.size() - 2);

        if (calculateCRC16(payloadToCheck) != recvCrc) {
            emit crcError();
            continue;
        }

        if (hdr->msgid == MSG_TELEMETRY) {
            // Читаем данные безопасно, байт за байтом, без жестких смещений
            int offset = sizeof(ProtocolHeader);
            double lat, lon, alt;

            memcpy(&lat, data.constData() + offset, sizeof(double)); offset += sizeof(double);
            memcpy(&lon, data.constData() + offset, sizeof(double)); offset += sizeof(double);
            memcpy(&alt, data.constData() + offset, sizeof(double)); offset += sizeof(double);

            emit telemetryReceived(hdr->sysid, lat, lon, alt);
        }
        else if (hdr->msgid == MSG_ACK) {
            int offset = sizeof(ProtocolHeader);
            quint8 cmd;
            memcpy(&cmd, data.constData() + offset, sizeof(quint8));
            emit ackReceived(hdr->sysid, static_cast<CmdId>(cmd));
        }
    }
}
