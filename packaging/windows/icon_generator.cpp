#include <QBuffer>
#include <QCoreApplication>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QVector>

static void write16(QByteArray &data, quint16 value)
{
    data.append(static_cast<char>(value & 0xff));
    data.append(static_cast<char>((value >> 8) & 0xff));
}

static void write32(QByteArray &data, quint32 value)
{
    data.append(static_cast<char>(value & 0xff));
    data.append(static_cast<char>((value >> 8) & 0xff));
    data.append(static_cast<char>((value >> 16) & 0xff));
    data.append(static_cast<char>((value >> 24) & 0xff));
}

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    if (argc != 3)
        return 2;

    QSvgRenderer renderer(QString::fromLocal8Bit(argv[1]));
    if (!renderer.isValid())
        return 3;

    const QVector<int> sizes = {16, 24, 32, 48, 64, 128, 256};
    QVector<QByteArray> pngImages;
    for (int size : sizes) {
        QImage image(size, size, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        renderer.render(&painter, QRectF(0, 0, size, size));
        painter.end();

        QByteArray png;
        QBuffer buffer(&png);
        if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG"))
            return 4;
        pngImages.append(png);
    }

    QByteArray ico;
    write16(ico, 0); // reserved
    write16(ico, 1); // icon resource
    write16(ico, static_cast<quint16>(sizes.size()));
    quint32 imageOffset = static_cast<quint32>(6 + sizes.size() * 16);
    for (int i = 0; i < sizes.size(); ++i) {
        const int size = sizes.at(i);
        ico.append(static_cast<char>(size == 256 ? 0 : size));
        ico.append(static_cast<char>(size == 256 ? 0 : size));
        ico.append(static_cast<char>(0)); // palette colors
        ico.append(static_cast<char>(0)); // reserved
        write16(ico, 1); // color planes
        write16(ico, 32); // bits per pixel
        write32(ico, static_cast<quint32>(pngImages.at(i).size()));
        write32(ico, imageOffset);
        imageOffset += static_cast<quint32>(pngImages.at(i).size());
    }
    for (const QByteArray &png : pngImages)
        ico.append(png);

    QFile output(QString::fromLocal8Bit(argv[2]));
    if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return 5;
    if (output.write(ico) != ico.size())
        return 6;
    return 0;
}
