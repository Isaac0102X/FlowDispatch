
#pragma once

#include "business/node_management/domain/subscription.h"

#include <QDialog>

#include <optional>
#include <vector>

class QTableWidget;
class QPushButton;

namespace app::infra::config
    {
    class IConfigStore;
    }
namespace app::business::node_management::infrastructure
    {
    class SubscriptionRepository;
    }

namespace app::business::node_management::application
    {
    class NodeController;
    }

namespace app::ui{

class SubscriptionListDialog final : public QDialog
    {
    Q_OBJECT
public:
    SubscriptionListDialog(
        app::business::node_management::application::NodeController& node_controller,
        app::business::node_management::infrastructure::SubscriptionRepository& repo,
        app::infra::config::IConfigStore &store, QWidget *parent = nullptr);

signals:
    void subscriptionCreated(const QString &id, const QString &name);
    void subscriptionEdited(const QString &id, const QString &name);
    void subscriptionRemoved(const QString &id);

private slots:
    void refresh();
    void createSubscription();
    void editSubscription();
    void updateSubscription();
    void removeSubscription();

private:
    // 当前选中行对应的任务 UUID；没有选中时为空
    std::optional<business::node_management::domain::SubscriptionId> selectedId() const;
    // 刷新后按 UUID 恢复选中，避免"保存完就丢失选中行"
    void selectRowById(const business::node_management::domain::SubscriptionId& id);

    // 行号 -> 快照里的任务；越界返回 nullptr。
    // 所有"取当前行"的地方都走它，免得每处都写一遍
    // row >= 0 && row < size 加两次 static_cast。
    const app::business::node_management::domain::Subscription* subscriptionAtRow(int row) const;
    // 当前选中行的任务名（空名走 kFallbackName）；没有选中时也返回兜底名
    QString currentName() const;
    // 往表格某格写文本（避免 refresh 里每次建一份 lambda 捕获）
    void setCell(int row, int col, const QString &text);

    app::business::node_management::application::NodeController& node_controller_;
    app::business::node_management::infrastructure::SubscriptionRepository& repo_;
    app::infra::config::IConfigStore &store_;
    QTableWidget* table_ = nullptr;
    QPushButton* edit_btn_ = nullptr;
    QPushButton* update_btn_ = nullptr;
    QPushButton* remove_btn_ = nullptr;

    std::vector<app::business::node_management::domain::Subscription> snapshot_;
    };

} // namespace app::ui
