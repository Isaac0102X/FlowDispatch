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

class SubscriptionListDialog;

class MainWindow : public QMainWindow
    {
    Q_OBJECT

    public:
        explicit MainWindow(app::assembly::AppContext &ctx, QWidget *parent = nullptr);

        ~MainWindow() override;
        void refreshProxyList(const int &id = -1);
        void refreshGroups();
        void refreshStatus(const QString &traffic_update = "");

    signals:
        void profileSelected(int id);

    public slots:
        void onMenuExitTriggered();

    #ifndef MW_INTERFACE

    private slots:
        void onMenuBasicSettingsTriggered();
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

        void onSubscriptionCreated(const QString &id, const QString &name);
        void onSubscriptionEdited(const QString &id, const QString &name);
        void onSubscriptionRemoved(const QString &id);
        void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);

    private:
        Ui::MainWindow *ui_;
        QSystemTrayIcon *tray_;

        SubscriptionListDialog* subscription_dialog_;
        app::assembly::AppContext& ctx_;

        void connectSignals();
        void connectMenuSignals();
        void connectViewSignals();
        void connectSubscriptionSignals();
        void connectTraySignals();
        void showLogImpl(const QString &log);
        void setupTrayIcon();
        void loadSubscriptionTabs();
        int addSubscriptionTab(const QString &id, const QString &name);
        void closeEvent(QCloseEvent *event) override;

    protected:
        // bool eventFilter(QObject *obj, QEvent *event) override;

    #endif // MW_INTERFACE
    };

} //namespace app::ui
