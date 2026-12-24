"""Exercise the actual QML with simulated storage events. Run via test-host.ps1."""

import unittest
from PySide6.QtCore import QObject, QPoint, QPointF, Qt, QUrl, Property, Signal, Slot
from PySide6.QtGui import QGuiApplication, QImage
from PySide6.QtQuick import QQuickView
from PySide6.QtTest import QTest
import capture_assets  # Registers the same paths as the CE executable.


class Storage(QObject):
    changed = Signal()

    def __init__(self):
        super().__init__()
        self.calls = []
        self.reset()

    def reset(self):
        self.usb = self.files = self.running = self.acquiring = self.cancelling = False
        self.value = -1
        self.calls.clear()
        self.changed.emit()

    usbConnected = Property(bool, lambda self: self.usb, notify=changed)
    hasCapture = Property(bool, lambda self: self.files, notify=changed)
    busy = Property(bool, lambda self: self.running, notify=changed)
    capturing = Property(bool, lambda self: self.acquiring, notify=changed)
    stopping = Property(bool, lambda self: self.cancelling, notify=changed)
    progress = Property(int, lambda self: self.value, notify=changed)
    status = Property(str, lambda self: "Test", notify=changed)

    @Slot()
    def capture(self):
        self.calls.append("capture")

    @Slot()
    def copy(self):
        self.calls.append("copy")

    @Slot()
    def remove(self):
        self.calls.append("delete")


class Tile(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.app = QGuiApplication([])
        cls.storage = Storage()
        cls.view = QQuickView()
        ctx = cls.view.rootContext()
        ctx.setContextProperty("Viewer", dict(renderX=8, renderY=320, renderWidth=748, renderHeight=576))
        ctx.setContextProperty("surfaceHeight", 1024)
        ctx.setContextProperty("storage", cls.storage)
        cls.view.setResizeMode(QQuickView.SizeRootObjectToView)
        cls.view.resize(748, 576)
        cls.view.setSource(QUrl("qrc:/qml/main.qml"))
        if cls.view.status() != QQuickView.Ready:
            raise RuntimeError(cls.view.errors())
        cls.view.show()
        QTest.qWait(60)
        cls.tile = cls.view.rootObject().childItems()[0]
        cls.row, cls.status, cls.bar = cls.tile.childItems()

    def setUp(self):
        self.storage.reset()

    def press_row(self):
        self.storage.calls.clear()
        self.storage.changed.emit()
        for x in (176, 382, 588):
            QTest.mouseClick(self.view, Qt.LeftButton, Qt.NoModifier, QPoint(x, 586 - 448))
        return self.storage.calls

    def test_launcher_icon(self):
        icon = QImage(":/icon.png")
        self.assertEqual((icon.width(), icon.height()), (84, 84))
        self.assertEqual(icon, QImage("app/otaicon.png"))
        # Keep the artwork inside the central 56 pixels, clear of the label.
        visible = []
        for y in range(icon.height()):
            for x in range(icon.width()):
                color = icon.pixelColor(x, y)
                if color.alpha():
                    visible.append((x, y))
                    self.assertEqual(color.getRgb()[:3], (255, 255, 255))
        self.assertTrue(visible)
        for axis in zip(*visible):
            self.assertGreaterEqual(min(axis), 14)
            self.assertEqual(min(axis) + max(axis), 83)

    def test_alignment(self):
        buttons = self.row.childItems()
        self.assertEqual(len(buttons), 3)
        for button, x in zip(buttons, (176, 382, 588)):
            center = button.mapToScene(QPointF(button.width()/2, button.height()/2))
            self.assertEqual(center + QPointF(0, 448), QPointF(x, 586))
        for item in (self.row, self.status, self.bar):
            self.assertEqual(item.x() + item.width()/2, self.tile.width()/2)
        self.assertGreater(self.status.y(), self.row.y() + self.row.height())
        self.assertLess(self.bar.y() + self.bar.height(), self.tile.height())

    def test_hotplug_and_local_files(self):
        self.assertEqual(self.press_row(), ["capture"])
        self.storage.usb = True
        self.assertEqual(self.press_row(), ["capture", "copy"])
        self.storage.files = True
        self.assertEqual(self.press_row(), ["capture", "copy", "delete"])
        self.storage.usb = False
        self.assertEqual(self.press_row(), ["capture", "delete"])
        self.storage.files = False
        self.assertEqual(self.press_row(), ["capture"])

    def test_busy_and_cancellation(self):
        self.storage.usb = self.storage.files = True
        self.storage.running = self.storage.acquiring = True
        self.assertEqual(self.press_row(), ["capture"])
        self.assertEqual(self.row.childItems()[0].property("label"), "Cancel")
        self.storage.cancelling = True
        self.assertEqual(self.press_row(), [])
        self.storage.cancelling = self.storage.acquiring = False
        self.assertEqual(self.press_row(), [])

    def test_progress(self):
        self.assertFalse(self.bar.isVisible())
        for value in (0, 210, 999, 1000):
            self.storage.value = value
            self.storage.changed.emit()
            self.assertTrue(self.bar.isVisible())
            self.assertAlmostEqual(self.bar.childItems()[0].width(), self.bar.width()*value/1000)
            self.assertTrue(self.status.property("text").endswith(str(value//10) + "%"))


if __name__ == "__main__":
    unittest.main()
