TEMPLATE = app
TARGET = SensusCapture
DESTDIR = $$PWD/../app
CONFIG += release
CONFIG -= debug_and_release
# The CE7 runtime header altcecrt.h already defines NOMINMAX.
wince:DEFINES -= NOMINMAX

SENSUS_SDK = $$clean_path($$(SENSUS_SDK))
!exists("$$SENSUS_SDK/spa/sensus_spa.pri"): error("Set SENSUS_SDK to the SDK directory containing spa/sensus_spa.pri")

SENSUS_SPA_NO_DEFAULT_MAIN = 1
include("$$SENSUS_SDK/spa/sensus_spa.pri")

SOURCES += ../src/main.cpp ../src/CaptureController.cpp
HEADERS += ../src/CaptureController.h ../src/Session.h ../src/Catalog.h ../src/LocalPaths.h
RESOURCES += SensusCapture.qrc
