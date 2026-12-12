#include <QApplication>
#include <QStyle>
#include <QStyleFactory>

#include "theme_manager.hpp"

ThemeManager *theme_manager = new ThemeManager;

extern QString readFileText(const QString &path);

void ThemeManager::applyTheme(const QString &theme)
    {
    auto internal = [&, this]
    {
        if (this->system_style_name_.isEmpty())
            {
            this->system_style_name_ = qApp->style()->objectName();
            }
        if (this->current_theme_ == theme)
            {
            return;
            }

        bool ok;
        auto theme_id = theme.toInt(&ok);

        if (ok)
            {
            // System & Built-in
            QString qss;

            if (theme_id != 0)
                {
                QString path;
                std::map<QString, QString> replace;
                switch (theme_id)
                    {
                case 1:
                    path = ":/themes/feiyangqingyun/qss/flatgray.css";
                    replace[":/qss/"] = ":/themes/feiyangqingyun/qss/";
                    break;
                case 2:
                    path = ":/themes/feiyangqingyun/qss/lightblue.css";
                    replace[":/qss/"] = ":/themes/feiyangqingyun/qss/";
                    break;
                case 3:
                    path = ":/themes/feiyangqingyun/qss/blacksoft.css";
                    replace[":/qss/"] = ":/themes/feiyangqingyun/qss/";
                    break;
                default:
                    return;
                    }
                // qss = ReadFileText(path);
                // for (auto const &[a, b]: replace) {
                //     qss = qss.replace(a, b);
                }

            auto system_style = QStyleFactory::create(this->system_style_name_);

            if (theme_id == 0)
                {
                // system theme
                qApp->setPalette(system_style->standardPalette());
                qApp->setStyle(system_style);
                qApp->setStyleSheet("");
                }
            else
                {
                if (theme_id == 1 || theme_id == 2 || theme_id == 3)
                    {
                    // feiyangqingyun theme
                    // QString paletteColor = qss.mid(20, 7);
                    // qApp->setPalette(QPalette(paletteColor));
                    }
                else
                    {
                    // other theme
                    qApp->setPalette(system_style->standardPalette());
                    }
                // qApp->setStyleSheet(qss);
                }
            }
        else
            {
            // QStyleFactory
            const auto &style = QStyleFactory::create(theme);
            if (style != nullptr)
                {
                qApp->setPalette(style->standardPalette());
                qApp->setStyle(style);
                qApp->setStyleSheet("");
                }
            }

        current_theme_ = theme;
        };
    // internal();

    //auto nekoray_css = ReadFileText(":/neko/neko.css");
    //qApp->setStyleSheet(qApp->styleSheet().append("\n").append(nekoray_css));
    }
    //qApp->setStyleSheet(qApp->styleSheet().append("\n").append(nekoray_css));
