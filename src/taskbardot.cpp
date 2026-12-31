#include "taskbardot.h"

#include <QCoreApplication>
#include <QImage>
#include <QPainter>

#include <windows.h>
#include <shobjidl.h>

#include <cmath>
#include <string>

namespace {

const QColor kRing(0x16, 0x18, 0x1d);       // Theme.window; keeps the dot apart from the icon under it
const QColor kRunning(0x3d, 0xdc, 0x97);    // Theme.accent
const QColor kDigits(0x0c, 0x24, 0x18);     // Theme.accentText

// Digits drawn pixel by pixel, which stay sharp at the dot's size. One number per row, top to bottom;
// the highest bit is the left pixel.
struct PixelFont
{
    int width;
    int height;
    unsigned char rows[10][7];
};

constexpr PixelFont kLargeFont{5, 7, {
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},
    {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},
    {0b01110, 0b10001, 0b00001, 0b00110, 0b01000, 0b10000, 0b11111},
    {0b01110, 0b10001, 0b00001, 0b00110, 0b00001, 0b10001, 0b01110},
    {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010},
    {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110},
    {0b01110, 0b10000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110},
    {0b11111, 0b00001, 0b00010, 0b00100, 0b00100, 0b00100, 0b00100},
    {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110},
    {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00001, 0b01110},
}};

constexpr PixelFont kSmallFont{3, 5, {
    {0b111, 0b101, 0b101, 0b101, 0b111},
    {0b010, 0b110, 0b010, 0b010, 0b111},
    {0b111, 0b001, 0b111, 0b100, 0b111},
    {0b111, 0b001, 0b111, 0b001, 0b111},
    {0b101, 0b101, 0b111, 0b001, 0b001},
    {0b111, 0b100, 0b111, 0b001, 0b111},
    {0b111, 0b100, 0b111, 0b101, 0b111},
    {0b111, 0b001, 0b001, 0b001, 0b001},
    {0b111, 0b101, 0b111, 0b101, 0b111},
    {0b111, 0b101, 0b111, 0b001, 0b111},
}};

int textWidth(const PixelFont &font, qsizetype digits)
{
    return int(digits) * (font.width + 1) - 1;
}

// A dot, with a number in it unless that is 0.
QImage createDot(int size, const QColor &color, int number)
{
    const QByteArray digits = number > 0 ? QByteArray::number(number) : QByteArray();
    double radius = size * 0.31;
    const PixelFont *font = &kSmallFont;
    int scale = 1;
    if (number > 0) {
        // The tallest digits that fit in the dot. Only whole steps keep the pixels sharp.
        for (const PixelFont *candidate : {&kSmallFont, &kLargeFont}) {
            const double corner = std::hypot(textWidth(*candidate, digits.size()), candidate->height) / 2;
            const int fits = int(radius / corner);
            if (fits > 0 && fits * candidate->height > scale * font->height) {
                font = candidate;
                scale = fits;
            }
        }
    }
    const int width = textWidth(*font, digits.size()) * scale;
    const int height = font->height * scale;

    // One pixel is left out at the left or the top where the digits could not be centered otherwise.
    const QRect area = number > 0 ? QRect(QPoint((size - width) % 2, (size - height) % 2), QPoint(size - 1, size - 1))
                                  : QRect(0, 0, size, size);
    const QPointF center = QRectF(area).center();
    if (number > 0)     // three digits need a larger dot on small icons
        radius = qMin(qMax(radius, std::hypot(width, height) / 2 + 0.3), qMin(area.width(), area.height()) / 2.0 - 1);
    const double ring = qMin(radius + size * 0.13, qMin(area.width(), area.height()) / 2.0);

    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(kRing);
    painter.drawEllipse(center, ring, ring);
    painter.setBrush(color);
    painter.drawEllipse(center, radius, radius);

    painter.setRenderHint(QPainter::Antialiasing, false);
    int x = area.x() + (area.width() - width) / 2;
    const int y = area.y() + (area.height() - height) / 2;
    for (const char digit : digits) {
        for (int row = 0; row < font->height; ++row) {
            for (int column = 0; column < font->width; ++column) {
                if (font->rows[digit - '0'][row] >> (font->width - 1 - column) & 1)
                    painter.fillRect(x + column * scale, y + row * scale, scale, scale, kDigits);
            }
        }
        x += (font->width + 1) * scale;
    }
    return image;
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
    m_speed = 0;
    update();
}

void TaskbarDot::setSpeed(double tokensPerSecond)
{
    const int speed = m_status == Running && tokensPerSecond > 0 ? qBound(1, qRound(tokensPerSecond), 999) : 0;
    if (m_speed == speed)
        return;
    m_speed = speed;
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
        const int size = GetSystemMetrics(SM_CXSMICON);
        const QImage image = createDot(size, m_status == Running ? kRunning
                                             : m_status == Loading ? QColor(0xf2, 0xb8, 0x4b)   // Theme.busy
                                                                   : QColor(0xff, 0x7b, 0x72),  // Theme.error
                                       m_speed);
        const HICON dot = image.toHICON();
        const std::wstring speed = std::to_wstring(m_speed) + L" tokens per second on average";
        taskbar->SetOverlayIcon(m_window, dot, m_speed > 0 ? speed.c_str()
                                               : m_status == Running ? L"A model is running"
                                               : m_status == Loading ? L"A model is loading" : L"No model is running");
        DestroyIcon(dot);   // the taskbar keeps its own copy
    }
    taskbar->Release();
}
