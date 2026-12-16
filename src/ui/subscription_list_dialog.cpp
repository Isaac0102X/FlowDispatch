// SubscriptionListDialog.cpp — 集合层 UI：只有"列表 + 三个动作"，字段编辑复用
// ConfigEditDialog。
#include "subscription_list_dialog.h"

#include "business/node_management/infrastructure/subscription_repository.h"
#include "business/node_management/infrastructure/subscription_section.h"

#include "business/node_management/application/node_controller.h"

#include "config_edit_dialog.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>

#include <cstddef>
#include <exception>

namespace app::ui{

using namespace app::business::node_management::domain;
using namespace app::business::node_management::infrastructure;
using namespace app::business::node_management::application;

namespace{

constexpr int kColName = 0;
constexpr int kColUrl = 1;
constexpr int kColEnabled = 2;
constexpr int kColLastRun = 3;
constexpr int kCellPadding = 18;

} // namespace

SubscriptionListDialog::SubscriptionListDialog(
    NodeController& node_controller,
    SubscriptionRepository &repo,
    app::infra::config::IConfigStore &store, QWidget *parent)
    : QDialog(parent), node_controller_(node_controller), repo_(repo), store_(store)
    {
    setWindowTitle(QStringLiteral("Subscription management"));
    resize(760, 420);

    auto *root = new QVBoxLayout(this);

    auto *hint = new QLabel(
        QStringLiteral(
            "subscriptions from your airport provider"),
        this);
    hint->setWordWrap(true);
    root->addWidget(hint);

    table_ = new QTableWidget(this);
    table_->setColumnCount(4);
    table_->setHorizontalHeaderLabels({QStringLiteral("Name"),
        QStringLiteral("URL"), QStringLiteral("Enabled"),
        QStringLiteral("Last Update")});
    // 只读、整行选中：这张表是"查看 + 选中"，改值一律走编辑弹框，
    // 避免"在表格里改了但没点保存"这类半保存状态。
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(table_);

    auto *buttons = new QHBoxLayout;
    auto *create_btn = new QPushButton(QStringLiteral("New…"), this);
    edit_btn_ = new QPushButton(QStringLiteral("Edit…"), this);
    //TODO:
    //添加了新的订阅之后，mainwindow上的table要能看到
    update_btn_ = new QPushButton(QStringLiteral("Update"), this);
    remove_btn_ = new QPushButton(QStringLiteral("Delete"), this);
    auto *close_btn = new QPushButton(QStringLiteral("Close"), this);

    edit_btn_->setEnabled(false);
    update_btn_->setEnabled(false);
    remove_btn_->setEnabled(false);

    buttons->addWidget(create_btn);
    buttons->addWidget(edit_btn_);
    buttons->addWidget(update_btn_);
    buttons->addWidget(remove_btn_);
    buttons->addStretch(1);
    buttons->addWidget(close_btn);
    root->addLayout(buttons);

    connect(
        create_btn, &QPushButton::clicked, this, &SubscriptionListDialog::createSubscription);
    connect(edit_btn_, &QPushButton::clicked, this, &SubscriptionListDialog::editSubscription);

    connect(update_btn_, &QPushButton::clicked, this, &SubscriptionListDialog::updateSubscription);

    connect(
        remove_btn_, &QPushButton::clicked, this, &SubscriptionListDialog::removeSubscription);
    connect(close_btn, &QPushButton::clicked, this, &QDialog::accept);
    connect(table_, &QTableWidget::itemDoubleClicked, this,
        [this](QTableWidgetItem *)
    {
        editSubscription();
    });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this]
        {
        const bool has_selection = selectedId().has_value();
        edit_btn_->setEnabled(has_selection);
        update_btn_->setUpdatesEnabled(has_selection);
        remove_btn_->setEnabled(has_selection);
        });

    refresh();
    }

void SubscriptionListDialog::refresh()
    {
    const auto keep_id = selectedId();
    snapshot_ = repo_.snapshot(); // 快照：行号 -> Subscription 的映射就靠它

    const int row_count = static_cast<int>(snapshot_.size());
    table_->setRowCount(row_count);
    for (int row = 0; row < row_count; ++row)
        {
        const Subscription &subscription = snapshot_[static_cast<std::size_t>(row)];

        setCell(row, kColName, QString::fromStdString(subscription.display_name_));
        setCell(row, kColUrl, QString::fromStdString(subscription.url_));
        setCell(row, kColEnabled,
            subscription.enabled_ ? QStringLiteral("YES") : QStringLiteral("NO"));
        setCell(row, kColLastRun,
            subscription.last_update_.empty() ? QStringLiteral("（never excuted）")
                                   : QString::fromStdString(subscription.last_update_));
        }

    // 交给内容自适应
    // 自适应既不会截断，也不用手写魔法宽度（写死宽度在不同 DPI 下容易被裁）。
    table_->resizeColumnsToContents();

    if (keep_id.has_value())
        {
        selectRowById(*keep_id);
        }
    else if (table_->rowCount() > 0)
        {
        // 打开对话框就选中第一行：编辑/删除按钮立刻可用，不用先点一下才知道能点
        table_->selectRow(0);
        }

    const bool has_selection = selectedId().has_value();
    edit_btn_->setEnabled(has_selection);
    update_btn_->setEnabled(has_selection);
    remove_btn_->setEnabled(has_selection);
    }

std::optional<SubscriptionId> SubscriptionListDialog::selectedId() const
    {
    const Subscription *s = subscriptionAtRow(table_->currentRow());
    if (s == nullptr)
        return std::nullopt;
    return s->id_;
    }

void SubscriptionListDialog::selectRowById(const SubscriptionId &id)
    {
    for (int row = 0; row < static_cast<int>(snapshot_.size()); ++row)
        {
        const Subscription *subscription = subscriptionAtRow(row);
        if (subscription != nullptr && subscription->id_ == id)
            {
            table_->selectRow(row);
            return;
            }
        }
    }

const Subscription* SubscriptionListDialog::subscriptionAtRow(int row) const
    {
    if (row < 0 || row >= static_cast<int>(snapshot_.size()))
        return nullptr;
    return &snapshot_[static_cast<std::size_t>(row)];
    }

QString SubscriptionListDialog::currentName() const
    {
    const Subscription *s = subscriptionAtRow(table_->currentRow());
    return s == nullptr ? QString::fromStdString(std::string(kFallbackName))
                        : QString::fromStdString(s->display_name_);
    }

void SubscriptionListDialog::setCell(int row, int col, const QString &text)
    {
    table_->setItem(row, col, new QTableWidgetItem(text));
    }

void SubscriptionListDialog::createSubscription()
    {
    // 只问任务名：id 由 SubscriptionRepository 内部生成
    // UUID，用户既看不到也不需要知道。
    bool ok = false;
    const QString name =
        QInputDialog::getText(this, QStringLiteral("New Subscription"),
            QStringLiteral("Please enter the name"),
            QLineEdit::Normal, QString(), &ok)
            .trimmed();
    if (!ok)
        return;

    // 名字留空也可以：TaskRepository 会给一个兜底名，用户随后在编辑框里改。
    // 创建失败（随机源异常 / 极端 UUID 碰撞）以异常抛出，这里就地提示。

    SubscriptionId new_id;
    try {
        new_id = repo_.create(name.toStdString());
        }
        catch (...)
        {
        QMessageBox::critical(this, QStringLiteral("Error"),
            QStringLiteral("Failed to create subscription. Please try again."));
        return;
        }

    refresh();
    selectRowById(new_id);
    emit subscriptionCreated(
        QString::fromStdString(new_id.toString()), currentName());
    editSubscription(); // 建完直接打开编辑，先把 cron 等参数填上，少一次往返
    }

void SubscriptionListDialog::editSubscription()
    {
    const auto id = selectedId();
    if (!id.has_value())
        return;

    // 标题用订阅名（UUID 不给用户看）；没选中/空名时 currentName() 已兜底
    const QString name = currentName();

    // 适配器把"一个动态任务"变成通用弹框认识的配置段：
    // 这样新增/修改任务不需要任何专用 UI 类（开闭原则的落点）。
    try
        {
        SubscriptionSection adapter(repo_, *id);
        ConfigEditDialog dlg(adapter, store_, this);
        // 通用弹框默认标题是"配置 - <section id>"，这里换成更好读的订阅名
        dlg.setWindowTitle(QStringLiteral("Edit Subscription - ") + name);
        // 注意：弹框里的"确定"保存失败由 ConfigEditDialog::onAccept 自己 catch
        // 并提示， 不会抛到这里；这里兜的是"打开弹框时任务已不存在"。
        if (dlg.exec() == QDialog::Accepted)
            {
            const auto &updated = repo_.require(*id);
            emit subscriptionEdited(
                QString::fromStdString(id->toString()),
                QString::fromStdString(updated.display_name_));
            }
        }
    catch (const std::bad_optional_access& e)
        {
        QMessageBox::warning(this, QStringLiteral("Edit failed!"),
            QStringLiteral("Subscription not found: %1").arg(e.what()));
        }
    catch (const std::exception &e)
        {
        QMessageBox::warning(
            this, QStringLiteral("Edit failed!"), QString::fromUtf8(e.what()));
        }

    // 无论成功、失败还是取消，都按磁盘状态刷新一次：
    // 失败/取消时数据本就没变，刷新是无害的；成功时 repository 已落盘。
    refresh();
    }

void SubscriptionListDialog::updateSubscription()
    {
    try
        {
        node_controller_.updateSubscription(selectedId().value());
        }
        catch (const std::bad_optional_access& e)
        {
        QMessageBox::warning(this, QStringLiteral("Update failed!"),
            QStringLiteral("Subscription not found: %1").arg(e.what()));
        }
    }

void SubscriptionListDialog::removeSubscription()
    {
    const auto id = selectedId();
    if (!id.has_value())
        return;

    // 删除确认只用名字，不显示 UUID
    const Subscription *subscription = subscriptionAtRow(table_->currentRow());
    const QString name =
        subscription == nullptr ? QString::fromStdString(std::string(kFallbackName))
                     : QString::fromStdString(subscription->display_name_);

    const auto answer = QMessageBox::question(this, QStringLiteral("Delete Subscription"),
        QStringLiteral("Are you sure you want to delete subscription '%1'?")
            .arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    // remove 不抛异常，但也不止两种结果：三种结果分别对应三种界面反馈。
    const DeleteOutcome outcome = repo_.remove(*id);
    switch (outcome)
        {
    case DeleteOutcome::NotFound:
        QMessageBox::warning(this, QStringLiteral("Subscription Not Found"),
            QStringLiteral("This subscription no longer exists. It may have already been deleted."));
        break;
    case DeleteOutcome::Failed:
        // 只有"文件还在"才会走到这里：必须明确告诉用户没删成，
        // 否则列表刷新后任务还在，用户会以为按钮坏了。
        QMessageBox::warning(this, QStringLiteral("Deletion Failed"),
            QStringLiteral("The subscription could not be deleted. The configuration file may be "
                           "in use or the directory may not be writable. The subscription has "
                           "been kept."));
        break;
    case DeleteOutcome::Removed:
        break; // 成功不打扰：列表刷新即可
        }
    if (outcome != DeleteOutcome::Failed)
        emit subscriptionRemoved(QString::fromStdString(id->toString()));

    refresh(); // 无论结果都刷新：保证列表与内存/磁盘一致
    }

} // namespace app::ui
