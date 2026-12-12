#include "config_edit_dialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>
#include <QVBoxLayout>

#include <cstdint>
#include <exception>
#include <string>

namespace app::ui{

using namespace app::infra::config;

ConfigEditDialog::ConfigEditDialog
    (IConfigEditor &section, IConfigStore &store, QWidget *parent)
    : QDialog(parent), section_(section), store_(store)
    {
    setWindowTitle(QString::fromStdString(
        std::string("config - ") + std::string(section_.id())));
    // 必须先建立根布局，再向其中插入表单，否则 layout() 为空、insertLayout
    // 对空指针解引用（SIGSEGV）
    auto *root = new QVBoxLayout(this);
    root->insertLayout(0, buildForm());

    auto *buttons =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this,
        &ConfigEditDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    root->addWidget(buttons);
    root->setContentsMargins(12, 12, 12, 12);
    }

QFormLayout *ConfigEditDialog::buildForm()
    {
    auto *form = new QFormLayout;
    for (const UiField &f : section_.uiFields())
        {
        QWidget *ctrl = nullptr;
        const auto &v = f.value_.v_;
        if (const auto *b = std::get_if<bool>(&v))
            {
            auto *cb = new QCheckBox(this);
            cb->setChecked(*b);
            ctrl = cb;
            }
        else if (const auto *i = std::get_if<std::int64_t>(&v))
            {
            auto *sb = new QSpinBox(this);
            sb->setRange(-1000000, 1000000);
            sb->setValue(static_cast<int>(*i));
            ctrl = sb;
            }
        else if (const auto *d = std::get_if<double>(&v))
            {
            auto *dsb = new QDoubleSpinBox(this);
            dsb->setRange(-1e9, 1e9);
            dsb->setDecimals(3);
            dsb->setValue(*d);
            ctrl = dsb;
            }
        else if (const auto *s = std::get_if<std::string>(&v))
            {
            auto *le = new QLineEdit(QString::fromStdString(*s), this);
            ctrl = le;
            }
        else
            {
            auto *label = new QLabel("(null)", this);
            ctrl = label;
            }
        form->addRow(QString::fromStdString(f.label_), ctrl);

        // 只读字段：字符串用"可选中复制但改不了"的只读模式（视觉上仍是正常输入框，
        // 比灰掉的禁用态更好读）；其它控件没有只读态，只能禁用。
        if (f.read_only_)
            {
            if (auto *le = qobject_cast<QLineEdit *>(ctrl))
                le->setReadOnly(true);
            else
                ctrl->setEnabled(false);
            ctrl->setFocusPolicy(Qt::NoFocus);
            }

        controls_.push_back(
            {QString::fromStdString(f.key_), ctrl, f.read_only_});
        }
    return form; // 由构造函数插入根布局
    }

FieldMap ConfigEditDialog::collect() const
    {
    FieldMap out;
    for (const auto &binding : controls_)
        {
        // 只读字段不参与提交：控件里只是显示用的旧值，
        // 提交上去等于"把没改的旧值写回一遍"，没有意义还可能覆盖并发更新。
        if (binding.read_only_)
            continue;

        QWidget *ctrl = binding.widget_;
        const std::string k = binding.key_.toStdString();
        if (auto *cb = qobject_cast<QCheckBox *>(ctrl))
            {
            out[k] = cb->isChecked();
            }
        else if (auto *sb = qobject_cast<QSpinBox *>(ctrl))
            {
            out[k] = static_cast<std::int64_t>(sb->value());
            }
        else if (auto *dsb = qobject_cast<QDoubleSpinBox *>(ctrl))
            {
            out[k] = dsb->value();
            }
        else if (auto *le = qobject_cast<QLineEdit *>(ctrl))
            {
            out[k] = le->text().toStdString();
            }
        }
    return out;
    }

void ConfigEditDialog::onAccept()
    {
    // 校验 + 更新强类型 + 写回 json（section 内部完成）。
    //
    // 这是所有配置段共用的"保存唯一出口"，所以异常统一在这里兜住：
    // 任何段（应用设置 / 节点 / 动态任务…）在 apply 里
    // throw，都会变成一个错误框， 弹框保持打开，用户改完可以再点确定重试。
    // 不在这里做 per-section 的 try 是因为：通用弹框不关心具体业务的异常类型，
    // 只关心"这次保存有没有成功"。
    try
        {
        section_.apply(collect(), store_);
        }
    catch (const std::exception &e)
        {
        QMessageBox::warning(
            this, QStringLiteral("fail to save"), QString::fromUtf8(e.what()));
        return; // 不 accept：保持弹窗，用户可修正后重试
        }
    accept();
    }

    } // namespace app::ui
