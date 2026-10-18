// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <QImage>
#include <QString>
#include <optional>

class QWidget;

namespace Noggit::Ui
{
  struct ImportImageLoadResult
  {
    QImage image;
    int tiles_x = 0;
    int tiles_z = 0;
  };

  //! Next multiple of 128 at or above \a pixels (min 128, max 16 ADTs).
  int ceilToAdtPixels(int pixels);

  std::optional<ImportImageLoadResult> loadImportMapImageFromPath(QString const& path);
  std::optional<ImportImageLoadResult> promptAndLoadImportMapImage(QWidget* parent);
}
