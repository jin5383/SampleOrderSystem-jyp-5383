#include "StockUtils.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace sos::model {

namespace {

bool IsUnreleasedReservation(OrderStatus status) {
    return status == OrderStatus::CONFIRMED || status == OrderStatus::PRODUCING;
}

// Shared simulation core for ComputeAvailableStock/ComputeClaimedQuantity
// (PRD.md 7.3.1, 12장 #2): walks every CONFIRMED/PRODUCING order for
// `sample` in ascending Order::id order and returns, for each one in that
// same order, how much of `sample`'s physical stock it claimed
// (min(order.quantity, stock still unclaimed at that point)). Keeping this
// walk in one place guarantees ComputeAvailableStock (total reserved) and
// ComputeClaimedQuantity (one order's share) can never disagree with each
// other (CLAUDE.md 7장 "중복 제거").
std::vector<std::pair<const Order*, int>> ComputeClaimsInApprovalOrder(
    const Sample& sample, const std::vector<Order>& allOrders) {
    std::vector<const Order*> reservingOrders;
    for (const Order& order : allOrders) {
        if (order.sampleId == sample.id && IsUnreleasedReservation(order.status)) {
            reservingOrders.push_back(&order);
        }
    }

    // Earlier-approved orders (lower id) claim stock first (PRD.md 7.3.1
    // example: 재고 50 -> 주문① 70 claims 50, 주문② 30 then sees 0 available).
    std::sort(reservingOrders.begin(), reservingOrders.end(),
              [](const Order* lhs, const Order* rhs) { return lhs->id < rhs->id; });

    std::vector<std::pair<const Order*, int>> claims;
    claims.reserve(reservingOrders.size());
    int reserved = 0;
    for (const Order* order : reservingOrders) {
        int remainingAtApprovalTime = sample.stock - reserved;
        int claim = std::min(order->quantity, remainingAtApprovalTime);
        if (claim < 0) {
            claim = 0; // nothing left to claim; the rest was already a shortfall.
        }
        reserved += claim;
        claims.emplace_back(order, claim);
    }

    return claims;
}

} // namespace

int ComputeAvailableStock(const Sample& sample, const std::vector<Order>& allOrders) {
    int reserved = 0;
    for (const auto& [order, claim] : ComputeClaimsInApprovalOrder(sample, allOrders)) {
        reserved += claim;
    }
    return sample.stock - reserved;
}

int ComputeClaimedQuantity(const Sample& sample, const std::vector<Order>& allOrders, int orderId) {
    for (const auto& [order, claim] : ComputeClaimsInApprovalOrder(sample, allOrders)) {
        if (order->id == orderId) {
            return claim;
        }
    }
    return 0;
}

int ComputeReservedDemand(const Sample& sample, const std::vector<Order>& allOrders) {
    int demand = 0;
    for (const Order& order : allOrders) {
        if (order.sampleId == sample.id && IsUnreleasedReservation(order.status)) {
            demand += order.quantity;
        }
    }
    return demand;
}

int ComputeProducedQuantity(int shortage, double yield) {
    const double effectiveYield = (yield > 0.0) ? yield : 1.0;
    return static_cast<int>(std::ceil(static_cast<double>(shortage) / effectiveYield));
}

} // namespace sos::model
