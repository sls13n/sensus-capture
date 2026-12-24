#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include "Session.h"

class CaptureController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool capturing READ capturing NOTIFY changed)
    Q_PROPERTY(bool stopping READ stopping NOTIFY changed)
    Q_PROPERTY(bool usbConnected READ usbConnected NOTIFY changed)
    Q_PROPERTY(bool hasCapture READ hasCapture NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(int progress READ progress NOTIFY changed)
public:
    explicit CaptureController(QObject *parent = 0);
    ~CaptureController();

    bool busy() const { return m_action != Capture::Idle; }
    bool capturing() const { return m_action == Capture::Acquire; }
    bool stopping() const { return m_stopping; }
    bool usbConnected() const { return !m_usb.isEmpty(); }
    bool hasCapture() const { return m_hasFiles; }
    QString status() const { return m_status; }
    int progress() const { return m_progress; }

    Q_INVOKABLE void capture();
    Q_INVOKABLE void copy();
    Q_INVOKABLE void remove();

signals:
    void changed();

private slots:
    void refresh();

private:
    void start(Capture::Action action);
    void showMessage(const QString &message);
    Capture::Session m_session;
    Capture::LocalPaths m_local;
    QTimer m_timer;
    HANDLE m_process;
    Capture::Action m_action;
    bool m_stopping;
    bool m_hasFiles;
    QString m_usb;
    QString m_status;
    int m_progress;
};
