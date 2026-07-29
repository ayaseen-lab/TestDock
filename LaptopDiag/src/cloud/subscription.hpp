#pragma once

#include <string>
#include <optional>
#include "cloud/api_client.hpp"
#include "database/local_db.hpp"

namespace laptopdiag {

/**
 * @brief Subscription quota checking and tier enforcement.
 */
class SubscriptionManager {
public:
    SubscriptionManager(CloudAPI& api, LocalDatabase& db);

    std::optional<CloudAPI::SubscriptionInfo> GetCurrentSubscription();
    bool CanStartScan(std::string& blockReason);
    void CacheSubscription(const CloudAPI::SubscriptionInfo& info);
    void IncrementUsedQuota();

private:
    CloudAPI& api_;
    LocalDatabase& db_;
};

} // namespace laptopdiag
