#include <QColor>
#include <QFile>
#include <QGuiApplication>
#include <QTouchEvent>
#include <QQmlContext>
#include <QQuickView>
#include <QUrl>

#include "DeviceLog.h"
#include "HmiShellBridge.h"
#include "CaptureController.h"
#include "MinimizedTile.h"

static const int surfaceHeight = 1024;

class CaptureView : public QQuickView {
protected:
    bool event(QEvent *e) {
        // The CE plugin supplies physical screen positions. The EGL viewport
        // is bottom-aligned, even when the shell moves the maximized tile.
        if (e->type() == QEvent::TouchBegin || e->type() == QEvent::TouchUpdate ||
            e->type() == QEvent::TouchEnd) {
            QTouchEvent *t = static_cast<QTouchEvent*>(e);
            const QPointF origin(0, surfaceHeight - height());
            QList<QTouchEvent::TouchPoint> points = t->touchPoints();
            for (int i = 0; i < points.size(); ++i) {
                QTouchEvent::TouchPoint &p = points[i];
                p.setPos(p.screenPos() - origin);
                p.setScenePos(p.pos());
                p.setStartPos(p.startScreenPos() - origin);
                p.setStartScenePos(p.startPos());
                p.setLastPos(p.lastScreenPos() - origin);
                p.setLastScenePos(p.lastPos());
            }
            t->setTouchPoints(points);
        }
        return QQuickView::event(e);
    }
};

int main(int argc, char *argv[])
{
    DeviceLog::initialize();
    DeviceLog::installQtMessageHandler();

    QGuiApplication app(argc, argv);
    app.setApplicationName(QLatin1String("Sensus Capture"));

    CaptureController capture;
    CaptureView view;
    view.setTitle(app.applicationName());
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    // The Sensus compositor crops the EGL surface to the tile. Clear the
    // whole surface so the area outside Qt's viewport also has the app color.
    view.setColor(QColor(QLatin1String("#071b30")));

    HmiShellBridge shell(&view);
    if (!shell.initialize())
        return 1;
    shell.viewerObject()->setTranslatedApplicationName(app.applicationName());
    shell.viewerObject()->setMainText(app.applicationName());
    MinimizedTile tile;
    shell.exposeToQml();
    view.rootContext()->setContextProperty(QLatin1String("surfaceHeight"), surfaceHeight);
    view.rootContext()->setContextProperty(QLatin1String("storage"), &capture);

    // Folder builds expose loose QML. The single-directory VBF carries it in Qt resources.
    const QString mainQml = DeviceLog::appFilePath("qml/main.qml");
    view.setSource(QFile::exists(mainQml) ? QUrl::fromLocalFile(mainQml)
                                          : QUrl(QLatin1String("qrc:/qml/main.qml")));
    if (view.status() == QQuickView::Error)
        return 1;

    // The Sensus shell supplies the maximized tile's position and size.
    view.showNormal();
    return app.exec();
}
