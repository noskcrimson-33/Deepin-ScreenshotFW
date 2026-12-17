#include "windowshotkey.h"

#ifdef Q_OS_WIN

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <QAbstractNativeEventFilter>
#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QIcon>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QVBoxLayout>
#include <QVector>

namespace {
const int HOTKEY_ID_BASE = 0x5343;
const char *HOTKEY_SETTINGS[] = {
    "windows/printScreenHotkey",
    "windows/fullscreenHotkey",
    "windows/topWindowHotkey"
};
const char *HOTKEY_DEFAULTS[] = {"Print", "Ctrl+Print", "Alt+Print"};
const char *HOTKEY_ACTIONS[] = {"Selección de área", "Pantalla completa", "Ventana activa"};
const char *HOTKEY_ARGUMENTS[] = {"", "--fullscreen", "--top-window"};
const int HOTKEY_COUNT = 3;

bool toWindowsHotkey(const QKeySequence &sequence, UINT *modifiers, UINT *virtualKey)
{
    if (sequence.count() != 1)
        return false;

    const int combination = sequence[0];
    const int key = combination & ~Qt::KeyboardModifierMask;
    UINT nativeModifiers = MOD_NOREPEAT;
    if (combination & Qt::AltModifier)
        nativeModifiers |= MOD_ALT;
    if (combination & Qt::ControlModifier)
        nativeModifiers |= MOD_CONTROL;
    if (combination & Qt::ShiftModifier)
        nativeModifiers |= MOD_SHIFT;
    if (combination & Qt::MetaModifier)
        nativeModifiers |= MOD_WIN;

    UINT nativeKey = 0;
    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        nativeKey = static_cast<UINT>('A' + key - Qt::Key_A);
    } else if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        nativeKey = static_cast<UINT>('0' + key - Qt::Key_0);
    } else if (key >= Qt::Key_F1 && key <= Qt::Key_F24) {
        nativeKey = VK_F1 + static_cast<UINT>(key - Qt::Key_F1);
    } else {
        switch (key) {
        case Qt::Key_Print: nativeKey = VK_SNAPSHOT; break;
        case Qt::Key_Space: nativeKey = VK_SPACE; break;
        case Qt::Key_Tab: nativeKey = VK_TAB; break;
        case Qt::Key_Return:
        case Qt::Key_Enter: nativeKey = VK_RETURN; break;
        case Qt::Key_Escape: nativeKey = VK_ESCAPE; break;
        case Qt::Key_Insert: nativeKey = VK_INSERT; break;
        case Qt::Key_Delete: nativeKey = VK_DELETE; break;
        case Qt::Key_Home: nativeKey = VK_HOME; break;
        case Qt::Key_End: nativeKey = VK_END; break;
        case Qt::Key_PageUp: nativeKey = VK_PRIOR; break;
        case Qt::Key_PageDown: nativeKey = VK_NEXT; break;
        case Qt::Key_Left: nativeKey = VK_LEFT; break;
        case Qt::Key_Up: nativeKey = VK_UP; break;
        case Qt::Key_Right: nativeKey = VK_RIGHT; break;
        case Qt::Key_Down: nativeKey = VK_DOWN; break;
        default: return false;
        }
    }

    *modifiers = nativeModifiers;
    *virtualKey = nativeKey;
    return true;
}

class WindowsHotkeyService : public QObject, public QAbstractNativeEventFilter
{
public:
    explicit WindowsHotkeyService(QApplication *application)
        : QObject(application), m_application(application), m_settings()
    {
        for (int i = 0; i < HOTKEY_COUNT; ++i) {
            const QString setting = QString::fromLatin1(HOTKEY_SETTINGS[i]);
            const QString value = m_settings.value(setting, QString::fromLatin1(HOTKEY_DEFAULTS[i])).toString();
            m_hotkeys.append(QKeySequence::fromString(value, QKeySequence::PortableText));
            if (m_hotkeys.last().isEmpty())
                m_hotkeys.last() = QKeySequence::fromString(QString::fromLatin1(HOTKEY_DEFAULTS[i]),
                                                            QKeySequence::PortableText);
        }

        m_menu = new QMenu;
        QAction *captureAction = m_menu->addAction(tr("Tomar captura ahora"));
        QAction *configureAction = m_menu->addAction(tr("Configurar teclas de captura…"));
        m_menu->addSeparator();
        QAction *quitAction = m_menu->addAction(tr("Salir"));
        connect(captureAction, &QAction::triggered, this, &WindowsHotkeyService::launchCapture);
        connect(configureAction, &QAction::triggered, this, &WindowsHotkeyService::configureHotkey);
        connect(quitAction, &QAction::triggered, m_application, &QApplication::quit);

        m_tray = new QSystemTrayIcon(QIcon(QStringLiteral(":/deepin-screenshot.svg")), this);
        m_tray->setToolTip(tr("Deepin Screenshot · accesos rápidos de captura"));
        m_tray->setContextMenu(m_menu);
        connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::DoubleClick)
                launchCapture();
        });

        m_application->installNativeEventFilter(this);
        if (!registerAllHotkeys(m_hotkeys)) {
            m_tray->showMessage(tr("No se pudo registrar la tecla"),
                                tr("La tecla está ocupada. Configura otra desde el icono junto al reloj."),
                                QSystemTrayIcon::Warning, 7000);
        }
        m_tray->show();
    }

    ~WindowsHotkeyService() override
    {
        m_application->removeNativeEventFilter(this);
        unregisterAllHotkeys();
    }

    bool nativeEventFilter(const QByteArray &eventType, void *message, long *result) override
    {
        Q_UNUSED(result)
        if (eventType == "windows_generic_MSG") {
            MSG *nativeMessage = static_cast<MSG *>(message);
            if (nativeMessage->message == WM_HOTKEY) {
                const int index = static_cast<int>(nativeMessage->wParam) - HOTKEY_ID_BASE;
                if (index >= 0 && index < HOTKEY_COUNT) {
                    launchCapture(index);
                    return true;
                }
            }
        }
        return false;
    }

private:
    bool registerHotkey(int index, const QKeySequence &sequence)
    {
        UINT modifiers = 0;
        UINT virtualKey = 0;
        if (!toWindowsHotkey(sequence, &modifiers, &virtualKey))
            return false;
        return RegisterHotKey(nullptr, HOTKEY_ID_BASE + index, modifiers, virtualKey) != FALSE;
    }

    void unregisterAllHotkeys()
    {
        for (int i = 0; i < HOTKEY_COUNT; ++i)
            UnregisterHotKey(nullptr, HOTKEY_ID_BASE + i);
    }

    bool registerAllHotkeys(const QVector<QKeySequence> &sequences)
    {
        unregisterAllHotkeys();
        for (int i = 0; i < HOTKEY_COUNT; ++i) {
            if (!registerHotkey(i, sequences.at(i))) {
                unregisterAllHotkeys();
                return false;
            }
        }
        return true;
    }

    void launchCapture(int index = 0)
    {
        const QString executable = QCoreApplication::applicationFilePath();
        QStringList arguments;
        const QString argument = QString::fromLatin1(HOTKEY_ARGUMENTS[index]);
        if (!argument.isEmpty())
            arguments.append(argument);
        if (!QProcess::startDetached(executable, arguments))
            m_tray->showMessage(tr("No se pudo iniciar la captura"), executable,
                                QSystemTrayIcon::Critical, 5000);
    }

    void configureHotkey()
    {
        QDialog dialog;
        dialog.setWindowTitle(tr("Accesos rápidos de captura"));
        QVBoxLayout *layout = new QVBoxLayout(&dialog);
        layout->addWidget(new QLabel(tr("Configura una combinación para cada tipo de captura."), &dialog));
        QVector<QKeySequenceEdit *> editors;
        for (int i = 0; i < HOTKEY_COUNT; ++i) {
            QHBoxLayout *row = new QHBoxLayout;
            row->addWidget(new QLabel(tr(HOTKEY_ACTIONS[i]), &dialog));
            QKeySequenceEdit *editor = new QKeySequenceEdit(m_hotkeys.at(i), &dialog);
            editor->setObjectName(QStringLiteral("captureHotkey%1").arg(i));
            row->addWidget(editor, 1);
            layout->addLayout(row);
            editors.append(editor);
        }
        QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                                                         &dialog);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if (dialog.exec() != QDialog::Accepted)
            return;

        QVector<QKeySequence> requested;
        for (QKeySequenceEdit *editor : editors)
            requested.append(editor->keySequence());
        if (!registerAllHotkeys(requested)) {
            registerAllHotkeys(m_hotkeys);
            QMessageBox::warning(&dialog, tr("Tecla no disponible"),
                                 tr("Hay una tecla repetida, ocupada o no compatible. Prueba otra combinación."));
            return;
        }

        m_hotkeys = requested;
        for (int i = 0; i < HOTKEY_COUNT; ++i)
            m_settings.setValue(QString::fromLatin1(HOTKEY_SETTINGS[i]),
                                m_hotkeys.at(i).toString(QKeySequence::PortableText));
    }

    QApplication *m_application;
    QSettings m_settings;
    QMenu *m_menu = nullptr;
    QSystemTrayIcon *m_tray = nullptr;
    QVector<QKeySequence> m_hotkeys;
};
}

int runWindowsHotkeyMode()
{
    QApplication *application = qobject_cast<QApplication *>(QCoreApplication::instance());
    if (!application)
        return 1;
    application->setQuitOnLastWindowClosed(false);
    WindowsHotkeyService hotkeyService(application);
    return application->exec();
}

#endif // Q_OS_WIN
