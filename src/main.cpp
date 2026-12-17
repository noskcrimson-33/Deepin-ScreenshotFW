/*
 * Copyright (C) 2017 ~ 2018 Deepin Technology Co., Ltd.
 *
 * Maintainer: Peng Hui<penghui@deepin.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <QtGlobal>

#ifndef Q_OS_WIN
#include <DApplication>
#include <DLog>
#include <DWidgetUtil>
#else
#include <QApplication>
#endif

#include <QObject>
#include <QIcon>
#include <QTranslator>
#include <QCoreApplication>

#include "screenshot.h"
#include "platform/windowshotkey.h"
#ifndef Q_OS_WIN
#include "dbusservice/dbusscreenshotservice.h"
#endif

#ifndef Q_OS_WIN
DWIDGET_USE_NAMESPACE
#endif

int main(int argc, char *argv[])
{
#if defined(STATIC_LIB) && !defined(Q_OS_WIN)
    DWIDGET_INIT_RESOURCE();
#endif

#ifndef Q_OS_WIN
     DApplication::loadDXcbPlugin();
     DApplication a(argc, argv);
#else
     QApplication a(argc, argv);
     a.setStyle(QStringLiteral("Fusion"));
#endif
#ifndef Q_OS_WIN
     a.loadTranslator(QList<QLocale>() << QLocale::system());
#else
     QTranslator translator;
     const QString appDir = QCoreApplication::applicationDirPath();
     if (!translator.load(QLocale::system(), QStringLiteral("deepin-screenshot"),
                          QStringLiteral("_"), appDir + QStringLiteral("/translations")))
         translator.load(QLocale::system(), QStringLiteral("deepin-screenshot"),
                         QStringLiteral("_"), appDir);
     a.installTranslator(&translator);
#endif
     a.setOrganizationName("deepin");
     a.setApplicationName("deepin-screenshot");
     a.setApplicationVersion("4.0");
#ifdef Q_OS_WIN
     a.setWindowIcon(QIcon(QStringLiteral(":/deepin-screenshot.svg")));
#endif
     a.setQuitOnLastWindowClosed(false);
     a.setAttribute(Qt::AA_UseHighDpiPixmaps);

#ifndef Q_OS_WIN
     a.setTheme("light");
     using namespace Dtk::Core;
     Dtk::Core::DLogManager::registerConsoleAppender();
     Dtk::Core::DLogManager::registerFileAppender();
#endif

     QCommandLineOption  delayOption(QStringList() << "d" << "delay",
                                                                             "Take a screenshot after NUM seconds.", "NUM");
     QCommandLineOption fullscreenOption(QStringList() << "f" << "fullscreen",
                                                                                "Take a screenshot the whole screen.");
     QCommandLineOption topWindowOption(QStringList() << "w" << "top-window",
                                                                             "Take a screenshot of the most top window.");
     QCommandLineOption savePathOption(QStringList() << "s" << "save-path",
                                                                             "Specify a path to save the screenshot.", "PATH");
     QCommandLineOption prohibitNotifyOption(QStringList() << "n" << "no-notification",
                                                                              "Don't send notifications.");
     QCommandLineOption iconOption(QStringList() << "i" << "icon",
                                                                           "Indicate that this program's started by clicking.");
#ifndef Q_OS_WIN
     QCommandLineOption dbusOption(QStringList() << "u" << "dbus", "Start from dbus.");
#else
     QCommandLineOption hotkeyOption(QStringList() << "t" << "listen-hotkey",
                                     "Keep running in the notification area and listen for the capture key.");
#endif
     QCommandLineParser cmdParser;
     cmdParser.setApplicationDescription("deepin-screenshot");
     cmdParser.addHelpOption();
     cmdParser.addVersionOption();
     cmdParser.addOption(delayOption);
     cmdParser.addOption(fullscreenOption);
     cmdParser.addOption(topWindowOption);
     cmdParser.addOption(savePathOption);
     cmdParser.addOption(prohibitNotifyOption);
     cmdParser.addOption(iconOption);
#ifndef Q_OS_WIN
     cmdParser.addOption(dbusOption);
#else
     cmdParser.addOption(hotkeyOption);
#endif
     cmdParser.process(a);

#ifdef Q_OS_WIN
     if (cmdParser.isSet(hotkeyOption))
         return runWindowsHotkeyMode();
#endif

     Screenshot w;

#ifndef Q_OS_WIN
     DBusScreenshotService dbusService (&w);
     Q_UNUSED(dbusService);
     //Register Screenshot's dbus service.
     QDBusConnection conn = QDBusConnection::sessionBus();
     if (!conn.registerService("com.deepin.Screenshot") ||
             !conn.registerObject("/com/deepin/Screenshot", &w)) {
         qDebug() << "deepin-screenshot is running!";

         qApp->quit();
         return 0;
     }

     if (cmdParser.isSet(dbusOption))
     {
         qDebug() << "dbus register waiting!";
         return a.exec();
     } else {
         dbusService.setSingleInstance(true);
#endif
         {
         if (cmdParser.isSet(delayOption)) {
             qDebug() << "cmd delay screenshot";
             w.delayScreenshot(cmdParser.value(delayOption).toInt());
         } else if (cmdParser.isSet(fullscreenOption)) {
             w.fullscreenScreenshot();
         } else if (cmdParser.isSet(topWindowOption)) {
             qDebug() << "cmd topWindow screenshot";
             w.topWindowScreenshot();
         } else if (cmdParser.isSet(savePathOption)) {
             qDebug() << "cmd savepath screenshot";
             w.savePathScreenshot(cmdParser.value(savePathOption));
         } else if (cmdParser.isSet(prohibitNotifyOption)) {
             qDebug() << "screenshot no notify!";
             w.noNotifyScreenshot();
         } else if (cmdParser.isSet(iconOption)) {
             w.delayScreenshot(0.2);
         }  else {
             w.startScreenshot();
         }
         }
#ifndef Q_OS_WIN
     }
#endif

     return a.exec();
}
