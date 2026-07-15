// Unit tests for StockUtils (PRD.md 7.3.1 "가용 재고"/재고 예약 규칙, and
// 7.4 모니터링 집계). Covers the exact PRD example, boundary cases (stock
// 0, quantity 0), and the 12장 #2 clarification that a PRODUCING order only
// reserves min(quantity, stock-at-approval-time), not its full quantity.

#include "../Semi/Model/Sample.h"
#include "../Semi/Model/StockUtils.h"
#include "TestFramework.h"

using sos::model::ComputeAvailableStock;
using sos::model::ComputeClaimedQuantity;
using sos::model::ComputeReservedDemand;
using sos::model::Order;
using sos::model::OrderStatus;
using sos::model::Sample;

namespace {

Sample MakeSample(int id, int stock) {
    Sample sample;
    sample.id = id;
    sample.stock = stock;
    return sample;
}

Order MakeOrder(int id, int sampleId, int quantity, OrderStatus status) {
    Order order;
    order.id = id;
    order.sampleId = sampleId;
    order.quantity = quantity;
    order.status = status;
    return order;
}

} // namespace

SEMI_TEST(StockUtils_NoOrders_AvailableStockEqualsPhysicalStock) {
    Sample sample = MakeSample(1, 50);
    std::vector<Order> orders;
    SEMI_CHECK_EQ(ComputeAvailableStock(sample, orders), 50);
    SEMI_CHECK_EQ(ComputeReservedDemand(sample, orders), 0);
}

SEMI_TEST(StockUtils_PrdExample_FirstOrderClaimsMinQuantityStock) {
    // PRD.md 7.3.1 example: stock 50, 주문① 70 -> claims min(70,50)=50, then
    // 주문② 30 sees 0 available (PRD.md 12장 #2 (a)).
    Sample sample = MakeSample(1, 50);
    std::vector<Order> orders = {
        MakeOrder(1, 1, 70, OrderStatus::PRODUCING), // shortfall (20) already routed to prod. queue
        MakeOrder(2, 1, 30, OrderStatus::RESERVED),  // not yet approved; not counted
    };

    SEMI_CHECK_EQ(ComputeClaimedQuantity(sample, orders, 1), 50);
    SEMI_CHECK_EQ(ComputeAvailableStock(sample, orders), 0);

    // Now approve 주문②: once it too is CONFIRMED/PRODUCING, available stock
    // stays at 0 and it claims nothing further.
    orders[1].status = OrderStatus::PRODUCING;
    SEMI_CHECK_EQ(ComputeAvailableStock(sample, orders), 0);
    SEMI_CHECK_EQ(ComputeClaimedQuantity(sample, orders, 2), 0);
    SEMI_CHECK_EQ(ComputeReservedDemand(sample, orders), 100); // 70 + 30, raw demand (7.4)
}

SEMI_TEST(StockUtils_ZeroStock_EverythingIsShortfall) {
    Sample sample = MakeSample(1, 0);
    std::vector<Order> orders = {MakeOrder(1, 1, 10, OrderStatus::PRODUCING)};
    SEMI_CHECK_EQ(ComputeClaimedQuantity(sample, orders, 1), 0);
    SEMI_CHECK_EQ(ComputeAvailableStock(sample, orders), 0);
}

SEMI_TEST(StockUtils_ReleaseOrders_AreExcludedFromReservation) {
    Sample sample = MakeSample(1, 50);
    std::vector<Order> orders = {
        MakeOrder(1, 1, 50, OrderStatus::RELEASE), // already shipped: no longer reserving anything
    };
    SEMI_CHECK_EQ(ComputeAvailableStock(sample, orders), 50);
    SEMI_CHECK_EQ(ComputeReservedDemand(sample, orders), 0);
}

SEMI_TEST(StockUtils_RejectedAndReservedOrders_DoNotReserveStock) {
    Sample sample = MakeSample(1, 20);
    std::vector<Order> orders = {
        MakeOrder(1, 1, 15, OrderStatus::REJECTED),
        MakeOrder(2, 1, 15, OrderStatus::RESERVED),
    };
    SEMI_CHECK_EQ(ComputeAvailableStock(sample, orders), 20);
    SEMI_CHECK_EQ(ComputeReservedDemand(sample, orders), 0);
}

SEMI_TEST(StockUtils_OrdersForOtherSamples_AreIgnored) {
    Sample sample = MakeSample(1, 20);
    std::vector<Order> orders = {MakeOrder(1, 2 /* other sample */, 15, OrderStatus::CONFIRMED)};
    SEMI_CHECK_EQ(ComputeAvailableStock(sample, orders), 20);
    SEMI_CHECK_EQ(ComputeClaimedQuantity(sample, orders, 1), 0);
}

SEMI_TEST(StockUtils_ClaimsAreOrderedByAscendingOrderId_NotListOrder) {
    // Later-appearing-in-vector but lower id order should still claim first
    // (approval order, PRD.md 7.3.1), regardless of vector iteration order.
    Sample sample = MakeSample(1, 10);
    std::vector<Order> orders = {
        MakeOrder(5, 1, 8, OrderStatus::CONFIRMED),  // appears first in vector, higher id
        MakeOrder(2, 1, 8, OrderStatus::CONFIRMED),  // lower id: approved earlier
    };
    SEMI_CHECK_EQ(ComputeClaimedQuantity(sample, orders, 2), 8); // claims first: 10-8=2 left
    SEMI_CHECK_EQ(ComputeClaimedQuantity(sample, orders, 5), 2); // only 2 left for the later one
}
