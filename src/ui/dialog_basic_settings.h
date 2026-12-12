#ifndef FLOWDISPATCH_SRC_UI_DIALOG_BASIC_SETTINGS_H_
#define FLOWDISPATCH_SRC_UI_DIALOG_BASIC_SETTINGS_H_

#include <QDialog>

#include "cfg_management/basic_settings/log_config_section.h"
#include "cfg_management/basic_settings/common_section.h"
#include "infra/config/i_config_store.h"

namespace Ui {
    class DialogBasicSettings;
}

class DialogBasicSettings : public QDialog {
    Q_OBJECT

public:
    explicit DialogBasicSettings(app::cfg_management::LogConfigSection &log_cfg,
                                 app::cfg_management::basic_settings::CommonSection &common_cfg,
                                 app::infra::config::IConfigStore &store,
                                 QWidget *parent = nullptr);

    ~DialogBasicSettings();

public slots:

    void accept();

private:
    app::infra::config::FieldMap collectLogCfg() const;
    app::infra::config::FieldMap collectCommonCfg() const;
    void loadCommonSettings();
    void loadLogSettings();

    Ui::DialogBasicSettings *ui_;
    app::cfg_management::LogConfigSection &log_cfg_;
    app::cfg_management::basic_settings::CommonSection &common_cfg_;
    app::infra::config::IConfigStore &store_;


private slots:

    void refreshAuth();

    void onSetCustomIconClicked();

    void onInboundAuthClicked();

    void onCoreSettingsClicked();
};

#endif // FLOWDISPATCH_SRC_UI_DIALOG_BASIC_SETTINGS_H_
