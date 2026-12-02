#ifndef PROTOCOLHEADER_H
#define PROTOCOLHEADER_H

#include <QByteArray>
#include <cstdint>

#pragma pack(push, 1)
struct ProtocolHeader {
    quint8 magic = 0xAB;
    quint8 version = 1;
    quint16 seq;
    quint8 sysid;
    quint8 msgid;
    quint16 payloadLen;
};
#pragma pack(pop)

enum MsgId {
    MSG_TELEMETRY = 1,
    MSG_CMD = 2,
    MSG_ACK = 3
};

enum CmdId {
    CMD_ARM = 1,
    CMD_TAKEOFF = 2,
    CMD_LAND = 3
};

inline quint16 calculateCRC16(const QByteArray &data) {
    quint16 crc = 0xFFFF;
    for (char b : data) {
        crc ^= static_cast<quint8>(b);
        for (int i = 0; i < 8; ++i) {
            if (crc & 0x0001) crc = (crc >> 1) ^ 0xA001;
            else crc >>= 1;
        }
    }
    return crc;
}

#endif
