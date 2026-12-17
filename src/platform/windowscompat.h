#ifndef WINDOWS_COMPAT_H
#define WINDOWS_COMPAT_H

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <QApplication>
#include <QCursor>
#include <QScreen>
#include <QVariantMap>
#include <QStringList>
#include <windows.h>

class DScreenWindowsUtil
{
public:
    static DScreenWindowsUtil *instance(const QPoint &position)
    {
        static DScreenWindowsUtil util;
        util.m_screen = nullptr;
        for (QScreen *screen : qApp->screens()) {
            if (screen->geometry().contains(position)) {
                util.m_screen = screen;
                break;
            }
        }
        if (!util.m_screen)
            util.m_screen = qApp->primaryScreen();
        return &util;
    }

    int getScreenNum() const { return qApp->screens().indexOf(m_screen); }
    QRect backgroundRect() const { return m_screen ? m_screen->geometry() : QRect(); }
    WId rootWindowId() const { return 0; }

    QList<QRect> windowsRect() const
    {
        QList<QRect> rects;
        EnumWindows(&collectWindow, reinterpret_cast<LPARAM>(&rects));
        return rects;
    }

private:
    static BOOL CALLBACK collectWindow(HWND window, LPARAM data)
    {
        if (!IsWindowVisible(window) || IsIconic(window))
            return TRUE;
        wchar_t title[512] = {};
        if (!GetWindowTextW(window, title, 512) || GetWindow(window, GW_OWNER))
            return TRUE;
        RECT bounds;
        if (GetWindowRect(window, &bounds) && bounds.right > bounds.left && bounds.bottom > bounds.top) {
            QRect geometry(bounds.left, bounds.top, bounds.right - bounds.left,
                           bounds.bottom - bounds.top);
            const QRect screen = activeScreenGeometry();
            geometry = geometry.intersected(screen);
            if (!geometry.isEmpty())
                reinterpret_cast<QList<QRect> *>(data)->append(geometry.translated(-screen.topLeft()));
        }
        return TRUE;
    }

    static QRect activeScreenGeometry()
    {
        return instance(QCursor::pos())->backgroundRect();
    }

    QScreen *m_screen = nullptr;
};

class DBusNotify : public QObject
{
public:
    explicit DBusNotify(QObject *parent = nullptr) : QObject(parent) {}
    void CloseNotification(uint) {}
    void Notify(const QString &, uint, const QString &, const QString &, const QString &,
                const QStringList &, const QVariantMap &, int) {}
};

class DBusZone : public QObject
{
public:
    explicit DBusZone(QObject *parent = nullptr) : QObject(parent) {}
    bool isValid() const { return false; }
    void asyncCall(const QString &, bool) {}
};

class DBusControlCenter : public QObject
{
public:
    explicit DBusControlCenter(QObject *parent = nullptr) : QObject(parent) {}
};
#endif

#endif
