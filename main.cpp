#include "modelswitcher.h"
#include "taskbardot.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStyleHints>
#include <QTimer>
#include <QWindow>
#include <qqml.h>

#include <windows.h>
#include <dwmapi.h>

// Set to true to show the 3 minute average speed in the green taskbar dot.
constexpr bool kSpeedInDot = false;

// The window draws its own title bar. Windows 11 still adds the rounded corners, the shadow and the thin border.
static void styleFrame(QWindow *window)
{
    const HWND handle = reinterpret_cast<HWND>(window->winId());
    const DWM_WINDOW_CORNER_PREFERENCE corners = DWMWCP_ROUND;
    DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof corners);
    const COLORREF border = RGB(0x3a, 0x40, 0x4d);
    DwmSetWindowAttribute(handle, DWMWA_BORDER_COLOR, &border, sizeof border);
}

int main(int argc, char *argv[])
{
    // One window only: a second start brings the first one to the front.
    CreateMutexW(nullptr, FALSE, L"Local\\ModelSwitcherApp");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND window = FindWindowW(nullptr, L"Model Switcher")) {
            ShowWindow(window, SW_RESTORE);
            SetForegroundWindow(window);
        }
        return 0;
    }

    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);

    ModelSwitcher switcher;
    qmlRegisterSingletonInstance("ModelSwitcher", 1, 0, "Switcher", &switcher);

    TaskbarDot dot;
    QObject::connect(&switcher, &ModelSwitcher::changed, &app,
                     [&] {
        const ModelSwitcher::State state = switcher.state();
        dot.setStatus(state == ModelSwitcher::Ready ? TaskbarDot::Running
                      : state == ModelSwitcher::Loading ? TaskbarDot::Loading : TaskbarDot::Stopped);
    });
    QTimer dotTimer;
    QObject::connect(&dotTimer, &QTimer::timeout, &app, [&] { dot.setSpeed(switcher.averageSpeedOver(180)); });
    if (kSpeedInDot)
        dotTimer.start(15'000);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (!engine.rootObjects().isEmpty())
        styleFrame(qobject_cast<QWindow *>(engine.rootObjects().constFirst()));
    return app.exec();
}
