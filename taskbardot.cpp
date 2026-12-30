#include "taskbardot.h"

#include <QCoreApplication>
#include <QImage>
#include <QPainter>

#include <windows.h>
#include <shobjidl.h>

namespace {

HICON createDot(const QColor &color)
{
    const int size = GetSystemMetrics(SM_CXSMICON);
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    // A dark ring keeps the dot apart from the icon under it.
    const QRectF area(image.rect());
    painter.setBrush(QColor(0x16, 0x18, 0x1d));     // Theme.window
    painter.drawEllipse(area.adjusted(size * 0.06, size * 0.06, -size * 0.06, -size * 0.06));
    painter.setBrush(color);
    painter.drawEllipse(area.adjusted(size * 0.19, size * 0.19, -size * 0.19, -size * 0.19));
    painter.end();
    return image.toHICON();
}

} // namespace

TaskbarDot::TaskbarDot() : m_buttonCreated(RegisterWindowMessageW(L"TaskbarButtonCreated"))
{
    QCoreApplication::instance()->installNativeEventFilter(this);
}

TaskbarDot::~TaskbarDot()
{
    if (QCoreApplication *app = QCoreApplication::instance())
        app->removeNativeEventFilter(this);
}

void TaskbarDot::setStatus(Status status)
{
    if (m_status == status)
        return;
    m_status = status;
    update();
}

// The message also comes when Explorer restarts, which loses the dot.
bool TaskbarDot::nativeEventFilter(const QByteArray &, void *message, qintptr *)
{
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg->message == m_buttonCreated) {
        m_window = msg->hwnd;
        update();
    }
    return false;
}

void TaskbarDot::update()
{
    if (!m_window)
        return;
    // Qt has already started COM on this thread.
    ITaskbarList3 *taskbar = nullptr;
    if (FAILED(CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&taskbar))))
        return;
    if (SUCCEEDED(taskbar->HrInit())) {
        const HICON dot = createDot(m_status == Running ? QColor(0x3d, 0xdc, 0x97)      // Theme.accent
                                    : m_status == Loading ? QColor(0xf2, 0xb8, 0x4b)    // Theme.busy
                                                          : QColor(0xff, 0x7b, 0x72));  // Theme.error
        taskbar->SetOverlayIcon(m_window, dot, m_status == Running ? L"A model is running"
                                               : m_status == Loading ? L"A model is loading" : L"No model is running");
        DestroyIcon(dot);   // the taskbar keeps its own copy
    }
    taskbar->Release();
}
