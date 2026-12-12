#pragma once

#include <QMainWindow>


#include <QTableWidgetItem>
#include <QKeyEvent>
#include <QSystemTrayIcon>
#include <QPoint>

#include "app/app_context.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
    }
QT_END_NAMESPACE

namespace app::ui {

class MainWindow : public QMainWindow
    {
    Q_OBJECT

    public:
        explicit MainWindow(app::assembly::AppContext &ctx, QWidget *parent = nullptr);

        ~MainWindow() override;

        void showLogImpl(const QString &log);
        void refreshProxyList(const int &id = -1);
        void showGroup(int gid);
        void refreshGroups();
        void refreshStatus(const QString &traffic_update = "");

    signals:
        void profileSelected(int id);

    public slots:
        void onCommitDataRequest();
        void onMenuExitTriggered();

    #ifndef MW_INTERFACE

    private slots:
        void onMenuBasicSettingsTriggered();
        void onMenuVpnSettingsTriggered();
        void onMenuAddFromClipboardTriggered() {}
        void onMenuMoveTriggered() {}
        void onMenuDeleteTriggered() {}
        void onMenuResetTrafficTriggered() {}
        void onMenuProfileDebugInfoTriggered() {}
        void onMenuCopyLinksTriggered() {}
        void onMenuCopyLinksNkrTriggered() {}
        void onMenuExportConfigTriggered() {}
        void onMenuClearTestResultTriggered() {}
        void onMenuManageGroupsTriggered();
        void onMenuSelectAllTriggered() {}
        void onMenuDeleteRepeatTriggered() {}
        void onMenuRemoveUnavailableTriggered() {}
        void onMenuUpdateSubscriptionTriggered() {}
        void onMenuResolveDomainTriggered() {}
        void onProxyListTableItemDoubleClicked(QTableWidgetItem *item) {}
        void onProxyListTableCustomContextMenuRequested(const QPoint &pos);
        void onTabWidgetCurrentChanged(int index);

    private:
        Ui::MainWindow *ui_;
        QSystemTrayIcon *tray_;
        int icon_status_ = -1;

        app::assembly::AppContext& ctx_;

        void closeEvent(QCloseEvent *event) override;

    protected:
        // bool eventFilter(QObject *obj, QEvent *event) override;

    #endif // MW_INTERFACE
    };

} //namespace app::ui
