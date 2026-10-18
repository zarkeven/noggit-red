// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/ui/ImportImageFile.hpp>

#include <noggit/Log.h>

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtGui/QImageReader>
#include <QtGui/QPainter>
#include <QtSvg/QSvgRenderer>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>

#include <lodepng.h>

#include <algorithm>
#include <cstring>
#include <vector>

namespace
{
  constexpr int kAdtPixels = 128;
  constexpr int kMaxTilesPerAxis = 16;

  QString const kImageFilter =
    QStringLiteral("PNG (*.png);;Images (*.png *.jpg *.jpeg *.svg);;JPEG (*.jpg *.jpeg);;SVG (*.svg)");

  bool isSvgPath(QString const& path)
  {
    return path.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive);
  }

  bool isPngPath(QString const& path)
  {
    return path.endsWith(QStringLiteral(".png"), Qt::CaseInsensitive);
  }

  QString importMapStartDirectory()
  {
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 8; ++i)
    {
      QString const media = dir.filePath(QStringLiteral("media"));
      if (QFileInfo::exists(dir.filePath(QStringLiteral("media/image1-1.png")))
        || QDir(media).exists())
      {
        return QDir(media).absolutePath();
      }
      if (!dir.cdUp())
      {
        break;
      }
    }
    return QStringLiteral("/");
  }

  QImage loadPngPixels(QString const& path)
  {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
      return {};
    }

    QByteArray const bytes = file.readAll();
    std::vector<unsigned char> rgba;
    unsigned width = 0;
    unsigned height = 0;
    unsigned const error = lodepng::decode(
      rgba
    , width
    , height
    , reinterpret_cast<unsigned char const*>(bytes.constData())
    , static_cast<std::size_t>(bytes.size())
    );

    if (error || width == 0 || height == 0)
    {
      return {};
    }

    QImage image(static_cast<int>(width), static_cast<int>(height), QImage::Format_RGBA8888);
    if (image.isNull())
    {
      return {};
    }

    image.setDevicePixelRatio(1.0);
    for (unsigned y = 0; y < height; ++y)
    {
      std::memcpy(image.scanLine(static_cast<int>(y)), rgba.data() + (y * width * 4u), width * 4u);
    }
    return image;
  }

  QImage padToAdtGrid(QImage source)
  {
    source = source.convertToFormat(QImage::Format_ARGB32);
    source.setDevicePixelRatio(1.0);

    int const max_px = kAdtPixels * kMaxTilesPerAxis;
    int src_w = source.width();
    int src_h = source.height();
    if (src_w > max_px || src_h > max_px)
    {
      source = source.copy(0, 0, std::min(src_w, max_px), std::min(src_h, max_px));
      src_w = source.width();
      src_h = source.height();
    }

    int const w = Noggit::Ui::ceilToAdtPixels(src_w);
    int const h = Noggit::Ui::ceilToAdtPixels(src_h);
    if (source.width() == w && source.height() == h)
    {
      return source;
    }

    QImage padded(w, h, QImage::Format_ARGB32);
    padded.fill(Qt::transparent);
    padded.setDevicePixelRatio(1.0);
    QPainter painter(&padded);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.drawImage(QPoint(0, 0), source);
    return padded;
  }
}

namespace Noggit::Ui
{
  int ceilToAdtPixels(int pixels)
  {
    if (pixels <= 0)
    {
      return kAdtPixels;
    }

    int const tiles = (pixels + kAdtPixels - 1) / kAdtPixels;
    return std::clamp(tiles, 1, kMaxTilesPerAxis) * kAdtPixels;
  }

  std::optional<ImportImageLoadResult> loadImportMapImageFromPath(QString const& path)
  {
    if (path.isEmpty())
    {
      return std::nullopt;
    }

    QImage source;
    if (isSvgPath(path))
    {
      QSvgRenderer renderer(path);
      if (!renderer.isValid())
      {
        return std::nullopt;
      }

      QSize default_size = renderer.defaultSize();
      if (default_size.width() < 1 || default_size.height() < 1)
      {
        default_size = QSize(kAdtPixels, kAdtPixels);
      }

      int const max_px = kAdtPixels * kMaxTilesPerAxis;
      int const raster_w = std::clamp(default_size.width(), 1, max_px);
      int const raster_h = std::clamp(default_size.height(), 1, max_px);
      source = QImage(raster_w, raster_h, QImage::Format_ARGB32);
      source.fill(Qt::transparent);
      source.setDevicePixelRatio(1.0);
      QPainter painter(&source);
      renderer.render(&painter);
    }
    else if (isPngPath(path))
    {
      source = loadPngPixels(path);
      if (source.isNull())
      {
        return std::nullopt;
      }
    }
    else
    {
      QImageReader reader(path);
      reader.setAutoTransform(false);
      reader.setScaledSize(QSize());
      source = reader.read();
      if (source.isNull())
      {
        return std::nullopt;
      }
      source.setDevicePixelRatio(1.0);
    }

    ImportImageLoadResult result;
    result.image = padToAdtGrid(std::move(source));
    result.tiles_x = result.image.width() / kAdtPixels;
    result.tiles_z = result.image.height() / kAdtPixels;
    Log << "Import map loaded " << path.toStdString()
        << " as " << result.image.width() << "x" << result.image.height()
        << " px -> " << result.tiles_x << "x" << result.tiles_z << " ADTs"
        << std::endl;
    return result;
  }

  std::optional<ImportImageLoadResult> promptAndLoadImportMapImage(QWidget* parent)
  {
    QString const path = QFileDialog::getOpenFileName(
      parent
    , QObject::tr("Open PNG")
    , importMapStartDirectory()
    , kImageFilter
    );

    if (path.isEmpty())
    {
      return std::nullopt;
    }

    auto loaded = loadImportMapImageFromPath(path);
    if (!loaded)
    {
      QMessageBox::warning(parent, QObject::tr("Import map"), QObject::tr("Failed to load image:\n%1").arg(path));
      return std::nullopt;
    }

    return loaded;
  }
}
