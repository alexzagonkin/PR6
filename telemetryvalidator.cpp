#include "telemetryvalidator.h"
#include <QtMath>
#include <QDateTime>

TelemetryValidator::TelemetryValidator(QObject *parent) : QObject(parent) {}

bool TelemetryValidator::validate(quint8 sysid, double lat, double lon, double alt) {
    SysState &st = m_states[sysid];

    // 1. Проверка карантина
    if (st.quarantineUntil.isValid()) {
        if (QDateTime::currentDateTime() < st.quarantineUntil) {
            return false; // Игнорируем молча, мы уже в карантине
        } else {
            // Карантин закончился
            st.quarantineUntil = QDateTime();
            st.errorCount = 0;
            st.lastAlt = alt; // ВАЖНО: Сбрасываем старую высоту, чтобы не было ложного скачка!
            emit quarantineEnded(sysid);
        }
    }

    bool ok = true;
    QString err;

    // 2. Проверка диапазонов и скачков
    if (qAbs(lat) > 90.0 || qAbs(lon) > 180.0) {
        ok = false;
        err = "Координаты вне диапазона";
    }
    else if (alt < 0.0 || alt > 5000.0) {
        ok = false;
        err = "Высота вне диапазона";
    }
    else if (st.hasLast) {
        double dAlt = qAbs(alt - st.lastAlt);

        // Если скачок больше 10 метров за один пакет
        if (dAlt > 10.0) {
            ok = false;
            // ДОБАВИЛИ ЦИФРЫ В ЛОГ ДЛЯ ОТЛАДКИ:
            err = QString("Невозможный скачок высоты: было %1 м, стало %2 м (дельта %3 м)")
                      .arg(st.lastAlt, 0, 'f', 1)
                      .arg(alt, 0, 'f', 1)
                      .arg(dAlt, 0, 'f', 1);
        }
    }

    // 3. Обработка ошибки
    if (!ok) {
        st.errorCount++;
        emit dataRejected(sysid, err);

        // Отправляем в карантин после 3 ошибок подряд
        if (st.errorCount >= 3 && !st.quarantineUntil.isValid()) {
            st.quarantineUntil = QDateTime::currentDateTime().addSecs(10);
            emit quarantineStarted(sysid);
        }
        return false;
    }

    // Всё хорошо — обновляем состояние
    st.errorCount = 0;
    st.lastAlt = alt;
    st.hasLast = true;
    return true;
}
