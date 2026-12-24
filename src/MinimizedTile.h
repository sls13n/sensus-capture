#pragma once

#include "qivisystemui.h"

class MinimizedTile : public QObject {
    Q_OBJECT
public:
    MinimizedTile();

private slots:
    void publish();

private:
    QIVIBuiltInSystemUI m_ui;
    QString m_icon;
};
