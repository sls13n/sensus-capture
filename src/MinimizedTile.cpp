#include "MinimizedTile.h"
#include "DeviceLog.h"

#include <QCoreApplication>
#include <QTimer>

MinimizedTile::MinimizedTile()
    : m_icon(DeviceLog::appNativeFilePath("tile.png"))
{
    // The Qt viewer reports both the Home tile and a hidden app as 0 x 0.
    // Use the shell event so switching from radio to Home refreshes the icon.
    connect(&m_ui, SIGNAL(notifyWillSetWidgetState()), this, SLOT(publish()), Qt::QueuedConnection);
    QTimer::singleShot(0, this, SLOT(publish()));
}

void MinimizedTile::publish()
{
    // The shell also overlays the last description on the expanded view.
    const quint32 homeTile = 2;
    const bool minimized = m_ui.getWidgetAttribute().layoutState == homeTile;
    const QString title = minimized ? QCoreApplication::applicationName() : QString();
    const QString icon = minimized ? m_icon : QString();
    DeviceLog::write("TILE", minimized ? "Show home tile" : "Clear expanded header");
    m_ui.registerAppDescriptions(title, QString(), icon,
                                 QIVIBuiltInSystemUI::SliderTypeNone,
                                 0, 0, 0, false);
}
