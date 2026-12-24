#include "CaptureController.h"
#include "DeviceLog.h"

using namespace Capture;

CaptureController::CaptureController(QObject *parent)
    : QObject(parent), m_process(NULL), m_action(Idle), m_stopping(false),
      m_hasFiles(false), m_progress(-1)
{
    const QString appDir = DeviceLog::appNativeDirPath();
    if (!m_local.init(reinterpret_cast<LPCWSTR>(appDir.utf16())) || !m_session.open()) {
        showMessage(tr("Storage service unavailable"));
        return;
    }
    connect(&m_timer, SIGNAL(timeout()), this, SLOT(refresh()));
    m_timer.start(1000);
    refresh();
}

CaptureController::~CaptureController()
{
    if (m_process) CloseHandle(m_process);
}

void CaptureController::showMessage(const QString &message)
{
    m_status = message;
    m_progress = -1;
    DeviceLog::writeQString("CAPTURE", m_status);
    emit changed();
}

void CaptureController::refresh()
{
    if (!m_session.lock(20)) return;
    State *job = m_session.data();
    if (job->action != Idle) {
        if (!m_process) m_process = OpenProcess(0, FALSE, job->pid);
        if (m_process && WaitForSingleObject(m_process, 0) == WAIT_OBJECT_0) {
            job->action = Idle;
            job->progress = -1;
            wcscpy_s(job->message, 128, L"Operation interrupted");
        }
    }
    State current = *job;
    m_session.unlock();

    const bool running = current.action != Idle;
    const bool finished = !running && busy();
    QString usb = m_usb;
    bool files = m_hasFiles;
    if (!running) {
        if (m_process) {
            CloseHandle(m_process);
            m_process = NULL;
        }
        WCHAR path[16];
        findUsb(path);
        usb = QString::fromWCharArray(path);
        files = hasFiles(m_local);
    }
    QString message = m_status;
    int value = m_progress;
    if (running || finished) {
        message = QString::fromWCharArray(current.message);
        value = current.progress;
        // The CE bridge writes a log on every frame to the small RAM volume.
        // Keep the visual bar smooth while limiting full-capture redraws.
        if (running && value >= 5 && value < 1000) value -= value % 5;
    } else if (message.isEmpty() || usb != m_usb || files != m_hasFiles) {
        message = usb.isEmpty() ? tr("USB disconnected") : tr("Ready to capture");
        if (files && !usb.isEmpty()) {
            const bool complete = GetFileAttributesW(m_local.manifest) != INVALID_FILE_ATTRIBUTES;
            message = complete ? tr("Capture ready to copy") : tr("Incomplete capture. Run Capture again");
        }
        value = -1;
    }
    const bool stopping = running && current.cancelled;
    if (stopping) message = tr("Stopping capture...");
    if (m_action == current.action && m_status == message && m_progress == value &&
            m_stopping == stopping && m_hasFiles == files && m_usb == usb) return;
    if (message != m_status || usb != m_usb)
        DeviceLog::writeQString("CAPTURE", message + " USB=" + usb);
    m_action = current.action;
    m_stopping = stopping;
    m_hasFiles = files;
    m_usb = usb;
    m_status = message;
    m_progress = value;
    m_timer.setInterval(running ? 200 : 1000);
    emit changed();
}

void CaptureController::capture()
{
    if (!busy()) {
        start(Acquire);
    } else if (capturing() && !stopping() && m_session.lock(50)) {
        if (m_session.data()->action == Acquire)
            m_session.data()->cancelled = true;
        m_session.unlock();
        refresh();
    }
}

void CaptureController::copy()
{
    if (!busy() && usbConnected()) {
        if (hasCapture()) start(Export);
        else showMessage(tr("Capture first to copy to USB"));
    }
}

void CaptureController::remove()
{
    if (!busy() && hasCapture()) start(Erase);
}

void CaptureController::start(Action action)
{
    if (!m_session.data() || !m_session.lock(50)) return;
    State *job = m_session.data();
    if (job->action != Idle) {
        m_session.unlock();
        return;
    }
    ZeroMemory(job, sizeof(*job));
    job->action = action;
    wcscpy_s(job->message, 128, action == Acquire ? L"Preparing capture" :
             action == Export ? L"Preparing USB copy" : L"Deleting capture");
    m_usb.toWCharArray(job->usb);

    const QString path = DeviceLog::appNativeFilePath("CaptureWorker.exe");
    PROCESS_INFORMATION process = {0};
    if (!CreateProcessW(reinterpret_cast<LPCWSTR>(path.utf16()), NULL, NULL, NULL,
                        FALSE, 0, NULL, NULL, NULL, &process)) {
        DWORD error = GetLastError();
        job->action = Idle;
        m_session.unlock();
        showMessage(tr("Cannot start storage service (%1)").arg(error));
        return;
    }
    CloseHandle(process.hThread);
    m_process = process.hProcess;
    job->pid = process.dwProcessId;
    m_action = action;
    m_session.unlock();
    refresh();
}
