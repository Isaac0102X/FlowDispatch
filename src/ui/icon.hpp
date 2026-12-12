#pragma once

#include <QPixmap>

namespace icon {

    enum TrayIconStatus {
        NONE,
        RUNNING,
        SystemProxy,
        VPN,
    };

    QPixmap getTrayIcon(TrayIconStatus status);

    QPixmap getMaterialIcon(const QString &name);

} // namespace Icon

inline QString software_name = "NekoBox";
inline QString software_core_name = "sing-box";
