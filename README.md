# Deepin screenshot

## Description

This is the default screenshot app for Linux Deepin. A Windows build keeps the same full-screen capture overlay, region selection, annotation and save workflow, using Qt screen capture and the Windows API for window enumeration.

## Dependencies

- Qt (>=5.6),
- debhelper (>=9),
- cmake, qt5-default, qtbase5-dev, pkg-config, libqt5svg5-dev, libqt5x11extras5-dev, qttools5-dev-tools,
- libxcb-util0-dev, libstartup-notification0-dev,
- qtbase5-private-dev, qtmultimedia5-dev, x11proto-xext-dev, libmtdev-dev, libegl1-mesa-dev, x11proto-record-dev,libxtst-dev,
- libudev-dev, libfontconfig1-dev, libfreetype6-dev, libglib2.0-dev, libxrender-dev,
- libdtkwidget-dev, libdtkwm-dev, deepin-gettext-tools

## Installation

### Windows

- Install Qt 5.12 or newer, CMake, Ninja, MinGW or MSVC and Inno Setup.
- Run `powershell -ExecutionPolicy Bypass -File packaging/windows/build-installer.ps1` to compile and create `dist/DeepinScreenshot-Setup-4.0.0.exe`.
- Run the installer and leave the startup option selected to enable capture shortcuts at sign-in. The app stays in the Windows notification area; right-click its icon and choose “Configurar teclas de captura” to assign shortcuts for area selection, full screen and active window.
- The regular Start Menu shortcut opens the capture overlay directly.
- The Windows app starts without opening a console window.

The Windows target does not require Deepin Toolkit, X11 or D-Bus. Windows notifications and Deepin desktop integrations are not available there. Windows or another app may already reserve Impr Pant; if so, select a different key from the notification area menu.

- On the Deepin operation system: the deepin screenshot is published within!
- On other operation system, you could download the source code of deepin screenshot:
    - firstly, install the dependencies rightly;
    - secondly, run `cd deepin-screenshot`;
    - thirdly, make a directory: build; run `cmake ../`; `make`; `make install`

## Usage
Run the command: `deepin-screenshot`

## Getting help

Any usage issues can ask for help via

* [Official Forum](https://bbs.deepin.org/)
* [Developer Center](https://github.com/linuxdeepin/developer-center)
* [WiKi](https://wiki.deepin.org/)
* [Gitter](https://gitter.im/orgs/linuxdeepin/rooms)
* [IRC channel](https://webchat.freenode.net/?channels=deepin)

## Getting involved

We encourage you to report issues and contribute changes

* [Contribution guide for developers](https://github.com/linuxdeepin/developer-center/wiki/Contribution-Guidelines-for-Developers-en). (English)
* [开发者代码贡献指南](https://github.com/linuxdeepin/developer-center/wiki/Contribution-Guidelines-for-Developers) (中文)

## License

deepin-screenshot is licensed under [GPLv3](LICENSE).
