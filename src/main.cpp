#include "modelswitcher.h"
#include "taskbardot.h"
#include "version.h"

#include <QColor>
#include <QDateTime>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSaveFile>
#include <QScreen>
#include <QStyleHints>
#include <QTimer>

#include <windows.h>
#include <d3d11.h>
#include <dwmapi.h>
#include <wrl/client.h>

#include <future>

// Set to true to show the 3 minute average speed in the green taskbar dot.
constexpr bool kSpeedInDot = false;

// The window draws its own title bar. Windows 11 still adds the rounded corners, the shadow and the thin border.
static void styleFrame(QQuickWindow *window)
{
    const HWND handle = reinterpret_cast<HWND>(window->winId());
    const DWM_WINDOW_CORNER_PREFERENCE corners = DWMWCP_ROUND;
    DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof corners);

    // Main.qml sets the color of the border. It changes only while the window is animated, so once per frame is enough.
    const auto colorBorder = [window, handle, last = QColor()]() mutable {
        const QColor color = window->property("frameColor").value<QColor>();
        if (color == last)
            return;
        last = color;
        const COLORREF border = RGB(color.red(), color.green(), color.blue());
        DwmSetWindowAttribute(handle, DWMWA_BORDER_COLOR, &border, sizeof border);
    };
    QObject::connect(window, &QQuickWindow::afterAnimating, window, colorBorder);
}

// Loading the graphics driver takes about half a second. Doing it in the background while the QML files load
// means it is ready when Qt needs it. The device isn't used; it only keeps the driver loaded until then.
static Microsoft::WRL::ComPtr<ID3D11Device> createGraphicsDevice()
{
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                      D3D11_SDK_VERSION, &device, nullptr, nullptr);
    return device;
}

// Until its first picture is drawn, the window would be an empty frame.
// A cloaked window is drawn but not visible, so it appears together with its first picture.
static void showWhenDrawn(QQuickWindow *window)
{
    const auto cloak = [window](BOOL on) {
        DwmSetWindowAttribute(reinterpret_cast<HWND>(window->winId()), DWMWA_CLOAK, &on, sizeof on);
    };
    cloak(TRUE);
    QObject::connect(window, &QQuickWindow::frameSwapped, window, [cloak] { cloak(FALSE); }, Qt::SingleShotConnection);
    QTimer::singleShot(5'000, window, [cloak] { cloak(FALSE); });   // never leave it invisible
    window->show();
}

// Puts the window where it was last time. Without a saved position, or if its title bar
// would be out of reach because the screens have changed, Windows' default place is kept.
static void restorePosition(QQuickWindow *window, const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;     // first start
    const QList<QByteArray> parts = file.readAll().simplified().split(' ');
    bool xValid = false;
    bool yValid = false;
    const QPoint position(parts.value(0).toInt(&xValid), parts.value(1).toInt(&yValid));
    if (!xValid || !yValid)
        return;
    const QRect titleBar(position, QSize(window->width(), 40));
    const QList<QScreen *> screens = QGuiApplication::screens();
    for (const QScreen *screen : screens) {
        const QRect visible = titleBar & screen->availableGeometry();
        if (visible.width() >= 60 && visible.height() >= 16) {
            window->setPosition(position);
            return;
        }
    }
}

static void savePosition(const QQuickWindow *window, const QString &path)
{
    if (window->windowStates() & Qt::WindowMinimized)
        return;
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QByteArray::number(window->x()) + ' ' + QByteArray::number(window->y()));
        file.commit();
    }
}

// When the exe was linked, from its header. __DATE__ would only be the last time that this file was compiled.
static QDateTime buildDate()
{
    const auto *base = reinterpret_cast<const char *>(GetModuleHandleW(nullptr));
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
    const auto *headers = reinterpret_cast<const IMAGE_NT_HEADERS *>(base + dos->e_lfanew);
    return QDateTime::fromSecsSinceEpoch(headers->FileHeader.TimeDateStamp);
}

int main(int argc, char *argv[])
{
    // One window only: a second start brings the first one to the front.
    CreateMutexW(nullptr, FALSE, L"Local\\ModelSwitcherApp");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND window = FindWindowW(nullptr, L"ModelSwitcher")) {
            ShowWindow(window, SW_RESTORE);
            SetForegroundWindow(window);
        }
        return 0;
    }

    auto graphics = std::async(std::launch::async, createGraphicsDevice);
    QGuiApplication app(argc, argv);
    app.setApplicationVersion(QStringLiteral(APP_VERSION));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);

    TaskbarDot dot;
    QTimer dotTimer;
    QTimer positionTimer;

    // Last, so that it is deleted first: it owns the switcher and the window, which use the objects above.
    QQmlApplicationEngine engine;
    ModelSwitcher &switcher = *engine.singletonInstance<ModelSwitcher *>("ModelSwitcher", "Switcher");

    QObject::connect(&switcher, &ModelSwitcher::changed, &app,
                     [&] {
        const ModelSwitcher::State state = switcher.state();
        dot.setStatus(state == ModelSwitcher::Ready ? TaskbarDot::Running
                      : state == ModelSwitcher::Loading ? TaskbarDot::Loading : TaskbarDot::Stopped);
    });
    QObject::connect(&dotTimer, &QTimer::timeout, &app, [&] { dot.setSpeed(switcher.averageSpeedOver(180)); });
    if (kSpeedInDot)
        dotTimer.start(15'000);

    // Saved shortly after each move, so it isn't lost if the app doesn't close normally.
    const QString positionPath = switcher.logsPath() + QStringLiteral("/window-position.txt");
    positionTimer.setSingleShot(true);
    positionTimer.setInterval(500);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.setInitialProperties({{QStringLiteral("buildDate"), buildDate()}});
    engine.loadFromModule("ModelSwitcher", "Main");
    if (!engine.rootObjects().isEmpty()) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        restorePosition(window, positionPath);
        styleFrame(window);
        QObject::connect(window, &QQuickWindow::frameSwapped, &app, [&] { graphics = {}; }, Qt::SingleShotConnection);
        showWhenDrawn(window);

        QObject::connect(window, &QWindow::xChanged, &positionTimer, qOverload<>(&QTimer::start));
        QObject::connect(window, &QWindow::yChanged, &positionTimer, qOverload<>(&QTimer::start));
        QObject::connect(&positionTimer, &QTimer::timeout, window, [=] { savePosition(window, positionPath); });
        QObject::connect(&app, &QCoreApplication::aboutToQuit, window, [&positionTimer, window, positionPath] {
            if (positionTimer.isActive())
                savePosition(window, positionPath);
        });
    }
    return app.exec();
}
