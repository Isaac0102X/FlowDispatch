
#pragma once

#include "infra/config/i_config_section.h"
#include "infra/config/i_config_store.h"

#include <QDialog>

//#include <memory>
#include <vector>

class QFormLayout;
class QWidget;

namespace app::ui{

class ConfigEditDialog final : public QDialog
    {
    Q_OBJECT
public:
    ConfigEditDialog(app::infra::config::IConfigEditor &section,
        app::infra::config::IConfigStore &store, QWidget *parent = nullptr);

private slots:
    void onAccept();

private:
    // 一行"字段 key ↔ 控件"的绑定。read_only 的行只显示、不进 collect()：
    // 控件本身已禁用，即使被读回也只是显示时的原值，但显式跳过更不容易被后人改坏。
    struct ControlBinding
        {
        QString key_;
        QWidget *widget_;
        bool read_only_;
        };

    QFormLayout *buildForm();
    app::infra::config::FieldMap collect() const;

    app::infra::config::IConfigEditor &section_;
    app::infra::config::IConfigStore &store_;
    std::vector<ControlBinding> controls_;
    };

} // namespace app::ui
