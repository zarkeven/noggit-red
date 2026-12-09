// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/ui/windows/about/About.h>
#include <noggit/Branding.hpp>
#include <noggit/BuildInfo.hpp>

#include "revision.h"

#include <ui_About.h>

namespace Noggit
{
  namespace Ui
  {
    about::about(QWidget* parent)
      : QDialog(parent)
    {
      setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
      ::Ui::About AboutUi;
     
      AboutUi.setupUi(this);
      AboutUi.label_2->setText(QString::fromUtf8(Noggit::Branding::product_name));
      AboutUi.version->setText(QString("v. " STRPRODUCTVER "  -  %1").arg(QString::fromStdString(Noggit::BuildInfo::label())));
      AboutUi.build_date->setText("build date:   " __DATE__ ", " __TIME__);
    }
  }
}
