#pragma once

#include <QAbstractNativeEventFilter>

struct HWND__;

// The dot on the taskbar button: green while a model is running, yellow while one is loading, red otherwise.
class TaskbarDot : public QAbstractNativeEventFilter
{
public:
    enum Status { Stopped, Loading, Running };

    TaskbarDot();
    ~TaskbarDot() override;

    void setStatus(Status status);
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

private:
    void update();

    unsigned int m_buttonCreated;   // the message Windows sends when the window gets its taskbar button
    HWND__ *m_window = nullptr;     // null until then
    Status m_status = Stopped;
};
