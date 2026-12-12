#pragma once

class ThemeManager {
public:
    QString system_style_name_ = "";
    QString current_theme_ = "0"; // int: 0:system 1+:builtin string: QStyleFactory

    void applyTheme(const QString &theme);
};

extern ThemeManager *theme_manager;
