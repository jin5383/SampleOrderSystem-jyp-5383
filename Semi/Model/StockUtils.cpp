#include "StockUtils.h"

#include <algorithm>

namespace sos::model {

namespace {

bool IsUnreleasedReservation(OrderStatus status) {
    return status == OrderStatus::CONFIRMED || status == OrderStatus::PRODUCING;
}

} // namespace

int ComputeAvailableStock(const Sample& sample, const std::vector<Order>& allOrders) {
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

    int reserved = 0;
    for (const Order* order : reservingOrders) {
        int remainingAtApprovalTime = sample.stock - reserved;
        int claim = std::min(order->quantity, remainingAtApprovalTime);
        if (claim < 0) {
            claim = 0; // nothing left to claim; the rest was already a shortfall.
        }
        reserved += claim;
    }

    return sample.stock - reserved;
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

} // namespace sos::model
