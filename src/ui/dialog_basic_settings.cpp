#include "dialog_basic_settings.h"
#include "ui_dialog_basic_settings.h"

//#include "3rdparty/qv2ray/v2/ui/widgets/editors/w_JsonEditor.hpp"
// #include "fmt/Preset.hpp"
//#include "icon.hpp"
//#include "theme_manager.hpp"
// #include "main/GuiUtils.hpp"

#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QStyleFactory>
#include <QTimer>

using namespace app::cfg_management;
using namespace app::infra::config;


DialogBasicSettings::DialogBasicSettings(
    LogConfigSection &log_cfg,
    app::cfg_management::basic_settings::CommonSection &common_cfg,
    IConfigStore &store, QWidget *parent)
    : QDialog(parent), log_cfg_(log_cfg), common_cfg_(common_cfg), store_(store),
      ui_(new Ui::DialogBasicSettings)
    {
    ui_->setupUi(this);
    connect(ui_->set_custom_icon, &QPushButton::clicked,
            this, &DialogBasicSettings::onSetCustomIconClicked);
    connect(ui_->inbound_auth, &QPushButton::clicked,
            this, &DialogBasicSettings::onInboundAuthClicked);
    connect(ui_->core_settings, &QPushButton::clicked,
            this, &DialogBasicSettings::onCoreSettingsClicked);
    ui_->log_level->addItems(
        QStringLiteral("trace debug info warn error fatal panic").split(" "));
    ui_->mux_protocol->addItems({"h2mux", "smux", "yamux"});

    loadCommonSettings();
    loadLogSettings();

    refreshAuth();
    // connect(ui->custom_inbound_edit, &QPushButton::clicked, this, []
    //     {
    //     });

    //禁用"连接统计"设置组（该功能在此版本未实现/被锁定，灰显）
    ui_->connection_statistics_box->setDisabled(true);
    //把Qt所有可用的QStyle名称（如 Fusion、windowsvista 等，随平台和插件而变）填入主题下拉框，供用户切换程序外观风格。
    ui_->theme->addItems(QStyleFactory::keys());
    }

void DialogBasicSettings::loadCommonSettings()
    {
    const auto &settings = common_cfg_.data();
    ui_->inbound_address->setText(
        QString::fromStdString(settings.inbound_address_));
    ui_->inbound_socks_port->setText(
        QString::number(settings.inbound_socks_port_));
    ui_->test_latency_url->setText(
        QString::fromStdString(settings.test_latency_url_));
    ui_->test_concurrent->setText(
        QString::number(settings.test_concurrent_));
    ui_->test_download_url->setText(
        QString::fromStdString(settings.test_download_url_));
    ui_->test_download_timeout->setText(
        QString::number(settings.test_download_timeout_));
    ui_->check_include_pre->setChecked(settings.check_include_pre_);
    ui_->old_share_link_format->setChecked(settings.old_share_link_format_);
    }

void DialogBasicSettings::loadLogSettings()
    {
    const auto &settings = log_cfg_.data();
    ui_->uiLogEnabled->setChecked(settings.ui_enabled_);
    ui_->textLogEnabled->setChecked(settings.file_enabled_);
    ui_->logFileSize->setValue(static_cast<int>(settings.file_max_size_mb_));
    ui_->logRetainedCount->setValue(
        static_cast<int>(settings.file_rotate_count_));

    const auto selectLogLevel = [](QComboBox *combo,
                                   const std::string &configured_level)
        {
        const QString level = QString::fromStdString(configured_level);
        for (int index = 0; index < combo->count(); ++index)
            {
            if (combo->itemText(index).compare(
                    level, Qt::CaseInsensitive) == 0)
                {
                combo->setCurrentIndex(index);
                return;
                }
            }

        combo->addItem(level);
        combo->setCurrentIndex(combo->count() - 1);
        };
    selectLogLevel(ui_->uiLogLevel, settings.ui_level_);
    selectLogLevel(ui_->textLogLevel, settings.file_level_);
    selectLogLevel(ui_->flushLevel, settings.flush_level_);
    ui_->flushPeriod->setValue(
        static_cast<int>(settings.flush_every_sec_));
    }

DialogBasicSettings::~DialogBasicSettings()
    {
    delete ui_;
    }

FieldMap DialogBasicSettings::collectLogCfg() const
    {
    app::infra::config::FieldMap m;
    m["ui_enabled"] = ui_->uiLogEnabled->isChecked();
    m["ui_level"] = ui_->uiLogLevel->currentText().toLower().toStdString();
    m["file_enabled"] = ui_->textLogEnabled->isChecked();
    m["file_level"] = ui_->textLogLevel->currentText().toLower().toStdString();
    m["file_max_size_mb"] = static_cast<std::int64_t>(ui_->logFileSize->value());
    m["file_rotate_count"] = static_cast<std::int64_t>(ui_->logRetainedCount->value());
    m["flush_level"] = ui_->flushLevel->currentText().toLower().toStdString();
    m["flush_every_sec"] =
        static_cast<std::int64_t>(ui_->flushPeriod->value());
    return m;
    }

FieldMap DialogBasicSettings::collectCommonCfg() const
    {
    app::infra::config::FieldMap common_edits;
    common_edits["inbound_address"] =
        ui_->inbound_address->text().toStdString();
    common_edits["inbound_socks_port"] =
        static_cast<std::int64_t>(ui_->inbound_socks_port->text().toLongLong());
    common_edits["test_latency_url"] =
        ui_->test_latency_url->text().toStdString();
    common_edits["test_concurrent"] =
        static_cast<std::int64_t>(ui_->test_concurrent->text().toLongLong());
    common_edits["test_download_url"] =
        ui_->test_download_url->text().toStdString();
    common_edits["test_download_timeout"] =
        static_cast<std::int64_t>(ui_->test_download_timeout->text().toLongLong());
    common_edits["check_include_pre"] = ui_->check_include_pre->isChecked();
    common_edits["old_share_link_format"] =
        ui_->old_share_link_format->isChecked();
    return common_edits;
    }

void DialogBasicSettings::accept()
    {
    try {
        log_cfg_.apply(collectLogCfg(), store_);
        common_cfg_.apply(collectCommonCfg(), store_);
        }
    catch (const std::exception &e)
        {
        QMessageBox::warning(
            this, QStringLiteral("fail to save"), QString::fromUtf8(e.what()));
        return;
        }
    QDialog::accept();
    }

// slots

void DialogBasicSettings::refreshAuth() {}

void DialogBasicSettings::onSetCustomIconClicked() {}

void DialogBasicSettings::onInboundAuthClicked()
    {
    // auto w = new QDialog(this);
    // w->setWindowTitle(tr("Inbound Auth"));
    // auto layout = new QGridLayout;
    // w->setLayout(layout);
    // //
    // auto user_l = new QLabel(tr("Username"));
    // auto pass_l = new QLabel(tr("Password"));
    // auto user = new MyLineEdit;
    // auto pass = new MyLineEdit;
    // user->setText(NekoGui::dataStore->inbound_auth->username);
    // pass->setText(NekoGui::dataStore->inbound_auth->password);
    // //
    // layout->addWidget(user_l, 0, 0);
    // layout->addWidget(user, 0, 1);
    // layout->addWidget(pass_l, 1, 0);
    // layout->addWidget(pass, 1, 1);
    // auto box = new QDialogButtonBox;
    // box->setOrientation(Qt::Horizontal);
    // box->setStandardButtons(QDialogButtonBox::Cancel | QDialogButtonBox::Ok);
    // connect(box, &QDialogButtonBox::accepted, w, [=] {
    //     NekoGui::dataStore->inbound_auth->username = user->text();
    //     NekoGui::dataStore->inbound_auth->password = pass->text();
    //     MW_dialog_message(Dialog_DialogBasicSettings, "UpdateDataStore");
    //     w->accept();
    // });
    // connect(box, &QDialogButtonBox::rejected, w, &QDialog::reject);
    // layout->addWidget(box, 2, 1);
    // //
    // w->exec();
    // w->deleteLater();
    // refresh_auth();
    }

void DialogBasicSettings::onCoreSettingsClicked()
    {
    // auto w = new QDialog(this);
    // w->setWindowTitle(software_core_name + " Core Options");
    // auto layout = new QGridLayout;
    // w->setLayout(layout);
    // //
    // auto line = -1;
    // QCheckBox *core_box_enable_clash_api;
    // MyLineEdit *core_box_clash_api;
    // MyLineEdit *core_box_clash_api_secret;
    // MyLineEdit *core_box_underlying_dns;
    // //
    // auto core_box_underlying_dns_l = new QLabel(tr("Override underlying
    // DNS")); core_box_underlying_dns = new MyLineEdit;
    // core_box_underlying_dns->setText(NekoGui::dataStore->core_box_underlying_dns);
    // core_box_underlying_dns->setMinimumWidth(300);
    // layout->addWidget(core_box_underlying_dns_l, ++line, 0);
    // layout->addWidget(core_box_underlying_dns, line, 1);
    // //
    // auto core_box_enable_clash_api_l = new QLabel("Enable Clash API");
    // core_box_enable_clash_api = new QCheckBox;
    // core_box_enable_clash_api->setChecked(NekoGui::dataStore->core_box_clash_api
    // > 0); layout->addWidget(core_box_enable_clash_api_l, ++line, 0);
    // layout->addWidget(core_box_enable_clash_api, line, 1);
    // //
    // auto core_box_clash_api_l = new QLabel("Clash API Listen Port");
    // core_box_clash_api = new MyLineEdit;
    // core_box_clash_api->setText(Int2String(std::abs(NekoGui::dataStore->core_box_clash_api)));
    // layout->addWidget(core_box_clash_api_l, ++line, 0);
    // layout->addWidget(core_box_clash_api, line, 1);
    // //
    // auto core_box_clash_api_secret_l = new QLabel("Clash API Secret");
    // core_box_clash_api_secret = new MyLineEdit;
    // core_box_clash_api_secret->setText(NekoGui::dataStore->core_box_clash_api_secret);
    // layout->addWidget(core_box_clash_api_secret_l, ++line, 0);
    // layout->addWidget(core_box_clash_api_secret, line, 1);
    // //
    // auto box = new QDialogButtonBox;
    // box->setOrientation(Qt::Horizontal);
    // box->setStandardButtons(QDialogButtonBox::Cancel | QDialogButtonBox::Ok);
    // connect(box, &QDialogButtonBox::accepted, w, [=] {
    //     NekoGui::dataStore->core_box_underlying_dns =
    //     core_box_underlying_dns->text();
    //     NekoGui::dataStore->core_box_clash_api =
    //     core_box_clash_api->text().toInt() *
    //     (core_box_enable_clash_api->isChecked() ? 1 : -1);
    //     NekoGui::dataStore->core_box_clash_api_secret =
    //     core_box_clash_api_secret->text();
    //     MW_dialog_message(Dialog_DialogBasicSettings, "UpdateDataStore");
    //     w->accept();
    // });
    // connect(box, &QDialogButtonBox::rejected, w, &QDialog::reject);
    // layout->addWidget(box, ++line, 1);
    // //
    // ADD_ASTERISK(w)
    // w->exec();
    // w->deleteLater();
    // refresh_auth();
    }
