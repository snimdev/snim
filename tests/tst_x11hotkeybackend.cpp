#include <QtTest>

#include <QGuiApplication>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>

#include "hotkeys/backends/X11HotkeyBackend.h"

using namespace Hotkeys;

// Real key grabs against a live X server. Skipped unless Qt runs on xcb (the suite's
// default is offscreen) and xdotool can press keys. Avoid Ctrl+Alt+F1..F12: the X server
// takes those for VT switching before any grab:
//   QT_QPA_PLATFORM=xcb ./tst_x11hotkeybackend
class tst_X11HotkeyBackend : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        if (!X11HotkeyBackend::isX11Session())
            QSKIP("needs a Qt xcb session");
        if (QStandardPaths::findExecutable("xdotool").isEmpty())
            QSKIP("needs xdotool");
    }

    void aGrabbedKeyFiresItsAction()
    {
        X11HotkeyBackend backend;
        QSignalSpy fired(&backend, &HotkeyBackend::activated);
        QSignalSpy failed(&backend, &HotkeyBackend::registrationFailed);
        backend.registerAll({{HotkeyAction::CaptureArea, QKeySequence("Ctrl+Alt+K")}});
        QCOMPARE(failed.size(), 0);
        QProcess::execute("xdotool", {"key", "ctrl+alt+k"});
        QTRY_COMPARE(fired.size(), 1);
        QCOMPARE(fired.at(0).at(0).value<HotkeyAction>(), HotkeyAction::CaptureArea);
    }

    void aKeyAnotherClientHoldsFailsAlone()
    {
        X11HotkeyBackend first;
        X11HotkeyBackend second;
        QSignalSpy failed(&second, &HotkeyBackend::registrationFailed);
        first.registerAll({{HotkeyAction::CaptureArea, QKeySequence("Ctrl+Alt+Shift+J")}});
        // Same connection: X allows regrabbing one's own key, so this checks that Snim's
        // own duplicate bindings are refused instead.
        second.registerAll({{HotkeyAction::CaptureArea, QKeySequence("Ctrl+Alt+Shift+H")},
                            {HotkeyAction::RecordArea, QKeySequence("Ctrl+Alt+Shift+H")}});
        QCOMPARE(failed.size(), 1);
        QCOMPARE(failed.at(0).at(0).value<HotkeyAction>(), HotkeyAction::RecordArea);
    }

    void unregisterStopsTheKey()
    {
        X11HotkeyBackend backend;
        QSignalSpy fired(&backend, &HotkeyBackend::activated);
        backend.registerAll({{HotkeyAction::CaptureArea, QKeySequence("Ctrl+Alt+K")}});
        backend.unregisterAll();
        QProcess::execute("xdotool", {"key", "ctrl+alt+k"});
        QTest::qWait(300);
        QCOMPARE(fired.size(), 0);
    }
};

QTEST_MAIN(tst_X11HotkeyBackend)
#include "tst_x11hotkeybackend.moc"
