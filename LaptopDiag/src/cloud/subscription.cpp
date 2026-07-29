#include "cloud/subscription.hpp"
#include "core/environment.hpp"

namespace laptopdiag {

SubscriptionManager::SubscriptionManager(CloudAPI& api, LocalDatabase& db)
    : api_(api), db_(db) {}

std::optional<CloudAPI::SubscriptionInfo> SubscriptionManager::GetCurrentSubscription() {
    if (Environment::HasInternetConnection()) {
        auto sub = api_.GetSubscription();
        if (sub) {
            CacheSubscription(*sub);
            return sub;
        }
    }
    return db_.LoadSubscription();
}

bool SubscriptionManager::CanStartScan(std::string& blockReason) {
    auto sub = GetCurrentSubscription();
    if (!sub) {
        auto cached = db_.LoadSubscription();
        if (cached && cached->remainingQuota > 0 && cached->isActive) return true;
        blockReason = "Unable to verify subscription. Check internet connection.";
        return false;
    }
    if (!sub->isActive) {
        blockReason = "Subscription expired.";
        return false;
    }
    if (sub->remainingQuota <= 0) {
        blockReason = "Quota exceeded. Upgrade plan.";
        return false;
    }
    return true;
}

void SubscriptionManager::CacheSubscription(const CloudAPI::SubscriptionInfo& info) {
    db_.SaveSubscription(info);
}

void SubscriptionManager::IncrementUsedQuota() {
    auto sub = db_.LoadSubscription();
    if (sub) {
        sub->usedQuota++;
        sub->remainingQuota = sub->totalQuota - sub->usedQuota;
        db_.SaveSubscription(*sub);
    }
}

} // namespace laptopdiag
