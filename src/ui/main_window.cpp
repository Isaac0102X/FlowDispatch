#include "main_window.h"
#include "./ui_main_window.h"

#include "icon.hpp"

#include "adapters/qt/qt_log_bridge.h"
#include "business/node_management/infrastructure/subscription_repository.h"
#include "infra/logging/log.h"

#include "dialog_basic_settings.h"
//#include "dialog_manage_groups.h"
#include "subscription_list_dialog.h"

#include <QLabel>
#include <QMessageBox>
#include <QScreen>
#include <QScrollBar>
#include <QDesktopServices>
#include <QDir>
#include <QTabBar>
#include <QTextBlock>
#include <QWidget>

#include "neko_utility.hpp"

void locationDebug(const QString &which_widget)
    {
    APP_LOG_ERROR("xxxxxxxxxxxx");
    }

namespace app::ui {

MainWindow::MainWindow(app::assembly::AppContext &ctx, QWidget *parent)
    : QMainWindow(parent), ui_(new Ui::MainWindow), ctx_(ctx),
      subscription_dialog_(new SubscriptionListDialog(*ctx.node_controller_, *ctx.subscription_repo_, *ctx.store_, this))
    {
    ui_->setupUi(this);

    // 顶部工具栏（UI）
    ui_->toolButton_program->setMenu(ui_->menu_program);
    ui_->toolButton_preferences->setMenu(ui_->menu_preferences);
    ui_->toolButton_server->setMenu(ui_->menu_server);
    ui_->menubar->setVisible(false);
    //把垂直表头（即每行）的默认高度设为 24 像素，让列表行更紧凑
    ui_->proxyListTable->verticalHeader()->setDefaultSectionSize(24);
    ui_->menu_program_preference->addActions(ui_->menu_preferences->actions());

    setupTrayIcon();
    connectSignals();
    loadSubscriptionTabs();
    }

void MainWindow::connectSignals()
    {
    connectMenuSignals();
    connectViewSignals();
    connectSubscriptionSignals();
    connectTraySignals();
    //表格UI列宽改变
    // connect(ui_->proxyListTable->horizontalHeader(), &QHeaderView::sectionResized, this,
    //     [](int logical_index, int old_size, int new_size){});
    //connect(ui->menu_spmode_system_proxy, &QAction::triggered, ...);
    //connect(ui->menu_spmode_vpn, &QAction::triggered, ...);
    //connect(ui->menu_spmode_disabled, &QAction::triggered, ...);
    //connect(ui->menu_tcp_ping, &QAction::triggered, ...);
    //connect(ui->menu_url_test, &QAction::triggered, ...);
    //connect(ui->menu_full_test, &QAction::triggered, ...);
    //connect(ui->menu_stop_testing, &QAction::triggered, ...);
    //connect(ui_->menu_add_from_clipboard2, &QAction::triggered, ui_->menu_add_from_clipboard, &QAction::trigger);
    //connect(ui_->actionRestart_Proxy, &QAction::triggered, this, [] {  });
    }

void MainWindow::connectMenuSignals()
    {
    connect(ui_->menu_exit, &QAction::triggered,
            this, &MainWindow::onMenuExitTriggered);
    connect(ui_->menu_basic_settings, &QAction::triggered,
            this, &MainWindow::onMenuBasicSettingsTriggered);
    connect(ui_->menu_manage_groups, &QAction::triggered,
            this, &MainWindow::onMenuManageGroupsTriggered);
    connect(ui_->menu_start, &QAction::triggered, this, []()
        {
        locationDebug("menu_start");
        });
    connect(ui_->menu_stop, &QAction::triggered, this, []() {});
    connect(ui_->toolButton_update, &QToolButton::clicked, this, []() {});

    connect(ui_->menu_program, &QMenu::aboutToShow, this, []() {});
    connect(ui_->actionStart_with_system, &QAction::triggered,
            this, [](bool checked) {});
    connect(ui_->checkBox_VPN, &QCheckBox::clicked,
            this, [](bool checked) {});
    connect(ui_->checkBox_SystemProxy, &QCheckBox::clicked,
            this, [](bool checked) {});
    connect(ui_->menu_spmode, &QMenu::aboutToShow, this, []() {});
    }

void MainWindow::connectViewSignals()
    {
    connect(ui_->tabWidget, &QTabWidget::currentChanged,
            this, &MainWindow::onTabWidgetCurrentChanged);
    connect(ui_->proxyListTable, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onProxyListTableCustomContextMenuRequested);
    connect(ctx_.log_bridge_, &app::adapters::qt::QtLogBridge::recordReceived,
            this, &MainWindow::showLogImpl);

    // 表格列宽改变
    // connect(ui_->proxyListTable->horizontalHeader(), &QHeaderView::sectionResized, this,
    //     [](int logical_index, int old_size, int new_size){});
    }

void MainWindow::connectSubscriptionSignals()
    {
    connect(subscription_dialog_, &SubscriptionListDialog::subscriptionCreated,
            this, &MainWindow::onSubscriptionCreated);
    connect(subscription_dialog_, &SubscriptionListDialog::subscriptionEdited,
            this, &MainWindow::onSubscriptionEdited);
    connect(subscription_dialog_, &SubscriptionListDialog::subscriptionRemoved,
            this, &MainWindow::onSubscriptionRemoved);
    }

void MainWindow::connectTraySignals()
    {
    connect(tray_, &QSystemTrayIcon::activated,
            this, &MainWindow::onTrayIconActivated);
    connect(ui_->actionShow_window, &QAction::triggered, this,
        [tray_ptr = tray_]
        {
        emit tray_ptr->activated(QSystemTrayIcon::ActivationReason::Trigger);
        });
    }

void MainWindow::setupTrayIcon()
    {
    QApplication::setWindowIcon(icon::getTrayIcon(icon::NONE));
    tray_ = new QSystemTrayIcon(this);
    tray_->setIcon(icon::getTrayIcon(icon::NONE));
    tray_->setContextMenu(ui_->menu_program);
    tray_->show();
    }

void MainWindow::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
    {
    if (reason != QSystemTrayIcon::Trigger)
        return;

    if (isVisible())
        hide();
    else
        ::activateWindow(this);
    }

void MainWindow::loadSubscriptionTabs()
    {
    ui_->tabWidget->setTabText(0, tr("default"));
    for (const auto &subscription : ctx_.subscription_repo_->snapshot())
        {
        addSubscriptionTab(
            QString::fromStdString(subscription.id_.toString()),
            QString::fromStdString(subscription.display_name_));
        }
    ui_->tabWidget->setCurrentIndex(0);
    }

int MainWindow::addSubscriptionTab(const QString &id, const QString &name)
    {
    const int index = ui_->tabWidget->addTab(new QWidget(ui_->tabWidget), name);
    ui_->tabWidget->tabBar()->setTabData(index, id);
    return index;
    }

void MainWindow::onSubscriptionCreated(const QString &id, const QString &name)
    {
    ui_->tabWidget->setCurrentIndex(addSubscriptionTab(id, name));
    }

void MainWindow::onSubscriptionEdited(const QString &id, const QString &name)
    {
    for (int index = 0; index < ui_->tabWidget->count(); ++index)
        {
        if (ui_->tabWidget->tabBar()->tabData(index).toString() == id)
            {
            ui_->tabWidget->setTabText(index, name);
            return;
            }
        }
    }

void MainWindow::onSubscriptionRemoved(const QString &id)
    {
    for (int index = 0; index < ui_->tabWidget->count(); ++index)
        {
        if (ui_->tabWidget->tabBar()->tabData(index).toString() == id)
            {
            QWidget *page = ui_->tabWidget->widget(index);
            ui_->tabWidget->removeTab(index);
            delete page;
            return;
            }
        }
    }

void MainWindow::closeEvent(QCloseEvent *event)
    {
    if (tray_->isVisible())
        {
        hide();
        event->ignore();
        }
    }

MainWindow::~MainWindow()
    {
    delete ui_;
    }

void MainWindow::onTabWidgetCurrentChanged(int index)
    {
    }

void MainWindow::onProxyListTableCustomContextMenuRequested(const QPoint &pos)
    {
    ui_->menu_server->popup(
        ui_->proxyListTable->viewport()->mapToGlobal(pos)); // 弹出菜单
    }

void MainWindow::onMenuBasicSettingsTriggered()
    {
    const app::cfg_management::LogSettings previous = ctx_.log_->data();

    DialogBasicSettings dlg(*ctx_.log_, *ctx_.common_, *ctx_.store_, this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    try {
        // 写回已完成；按新配置重建日志（sink 勾选、级别、轮转参数）。
        // 这里抛异常的典型原因：file_path 指向的目录没有写权限、文件被占用，
        // rotating_file_sink 构造失败抛 spdlog_ex。
        ctx_.reload_logging_();
        APP_LOG_INFO("logging reconfigured from dialog");
        }
    catch (const std::exception &e1)
        {
        // catch 就该落在这一层：只有 UI 知道失败后要"提示 + 不关窗"。
        // 段（LogConfigSection）和编排层（ConfigRegistry）都不知道该不该弹框。
        //
        // 注意此时旧 logger 仍然有效：异常发生在 Log::reconfigure 换掉 logger
        // 之前， 所以本次运行日志不受影响，需要处理的只是"磁盘上那份坏配置"。
        QMessageBox::warning(this, QStringLiteral("can't apply log new settings"),
            QStringLiteral("can't apply log new settings：%1\ntrying to restore log to previous status")
                .arg(QString::fromUtf8(e1.what())));
        try
            {
            ctx_.log_->restore(previous, *ctx_.store_);
            }
        catch (const std::exception &e2)
            {
            // 回滚也失败（磁盘彻底不可写）：再没有自动补救手段了，只能如实告知用户
            // 手工修文件，否则下次启动会重复失败。
            QMessageBox::critical(this, QStringLiteral("Rollback faiqled"),
                QStringLiteral(
                    "can't write back last log cfg：%1\n"
                    "please check and correct log config file Config/basic/log.json")
                    .arg(QString::fromUtf8(e2.what())));
            }
        }
    }

void MainWindow::onMenuManageGroupsTriggered()
    {
    subscription_dialog_->exec();
    }

void MainWindow::onMenuExitTriggered()
    {
    tray_->hide();
    QCoreApplication::quit();
    }

void MainWindow::showLogImpl(const QString &log)
    {
    auto *log_document = ui_->masterLogBrowser->document();
    auto lines = splitLines(log.trimmed());
    if (lines.isEmpty())
        return;

    QStringList new_lines;
    QStringList log_ignore = {};
    for (const auto &line : lines)
        {
        bool show_this_line = true;
        for (const auto &str : log_ignore)
            {
            if (line.contains(str))
                {
                show_this_line = false;
                break;
                }
            }
        if (show_this_line)
            new_lines << line;
        }
    if (new_lines.isEmpty())
        return;

    fastAppendTextDocument(new_lines.join("\n"), log_document);
    // From https://gist.github.com/jemyzhang/7130092
    auto block = log_document->begin();

    while (block.isValid())
        {
        if (log_document->blockCount() > 200)
            {
            QTextCursor cursor(block);
            block = block.next();
            cursor.select(QTextCursor::BlockUnderCursor);
            cursor.movePosition(QTextCursor::NextCharacter,
                QTextCursor::KeepAnchor);
            cursor.removeSelectedText();
            continue;
            }
        break;
        }
    }

} //namespace app::ui