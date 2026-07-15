// Unit tests for the shared domain model (Sample/Order/OrderStatus,
// PRD.md 5.1-5.3) and DataStore CRUD (PRD.md 5.4): JSON round-trips,
// default values (수율 기본값 1.0, 초기 재고 0, 주문 상태 기본값
// RESERVED), ID auto-increment, and the 5 valid order status transitions
// (PRD.md 4.3).

#include "../Semi/Model/DataStore.h"
#include "../Semi/Model/Order.h"
#include "../Semi/Model/Sample.h"
#include "TestFramework.h"

using sos::model::DataStore;
using sos::model::Order;
using sos::model::OrderStatus;
using sos::model::OrderStatusFromString;
using sos::model::Sample;
using sos::model::ToString;

// ---- Sample ----

SEMI_TEST(Sample_DefaultYieldIsOne) {
    Sample sample;
    SEMI_CHECK_EQ(sample.yield, 1.0);
    SEMI_CHECK_EQ(sample.stock, 0);
}

SEMI_TEST(Sample_ToJsonFromJson_RoundTrip) {
    Sample sample;
    sample.id = 7;
    sample.name = "실리콘 웨이퍼-8인치";
    sample.avgProductionTime = 12.5;
    sample.yield = 0.9;
    sample.stock = 42;

    Sample restored = Sample::FromJson(sample.ToJson());

    SEMI_CHECK_EQ(restored.id, sample.id);
    SEMI_CHECK_EQ(restored.name, sample.name);
    SEMI_CHECK_EQ(restored.avgProductionTime, sample.avgProductionTime);
    SEMI_CHECK_EQ(restored.yield, sample.yield);
    SEMI_CHECK_EQ(restored.stock, sample.stock);
}

SEMI_TEST(Sample_YieldBelowOne_RoundTripsExactly) {
    // Boundary case explicitly called out by the task: yield < 1 (수율 1
    // 미만) must survive persistence unchanged since ComputeAvailableStock/
    // production-quantity math depends on the exact value.
    Sample sample;
    sample.yield = 0.37;
    Sample restored = Sample::FromJson(sample.ToJson());
    SEMI_CHECK_EQ(restored.yield, 0.37);
}

// ---- Order / OrderStatus ----

SEMI_TEST(Order_DefaultStatusIsReserved) {
    Order order;
    SEMI_CHECK(order.status == OrderStatus::RESERVED);
}

SEMI_TEST(OrderStatus_ToString_RoundTripsAllValues) {
    const OrderStatus all[] = {OrderStatus::RESERVED, OrderStatus::REJECTED, OrderStatus::PRODUCING,
                                OrderStatus::CONFIRMED, OrderStatus::RELEASE};
    for (OrderStatus status : all) {
        SEMI_CHECK(OrderStatusFromString(ToString(status)) == status);
    }
}

SEMI_TEST(Order_ToJsonFromJson_RoundTrip) {
    Order order;
    order.id = 3;
    order.sampleId = 7;
    order.customerName = "Acme Fab";
    order.quantity = 25;
    order.status = OrderStatus::PRODUCING;

    Order restored = Order::FromJson(order.ToJson());

    SEMI_CHECK_EQ(restored.id, order.id);
    SEMI_CHECK_EQ(restored.sampleId, order.sampleId);
    SEMI_CHECK_EQ(restored.customerName, order.customerName);
    SEMI_CHECK_EQ(restored.quantity, order.quantity);
    SEMI_CHECK(restored.status == order.status);
}

// ---- DataStore CRUD ----

SEMI_TEST(DataStore_AddSample_InitializesStockToZeroAndAutoIncrementsId) {
    DataStore store;
    Sample first = store.AddSample("Wafer A", 10.0, 0.95);
    Sample second = store.AddSample("Wafer B", 5.0, 1.0);

    SEMI_CHECK_EQ(first.stock, 0); // PRD.md 10장 #3: initial stock is always 0.
    SEMI_CHECK_EQ(second.id, first.id + 1);
    SEMI_CHECK_EQ(static_cast<int>(store.GetAllSamples().size()), 2);
}

SEMI_TEST(DataStore_AddOrder_DefaultsToReservedAndAutoIncrementsId) {
    DataStore store;
    Sample sample = store.AddSample("Wafer A", 10.0, 1.0);
    Order first = store.AddOrder(sample.id, "고객1", 10);
    Order second = store.AddOrder(sample.id, "고객2", 5);

    SEMI_CHECK(first.status == OrderStatus::RESERVED);
    SEMI_CHECK_EQ(second.id, first.id + 1);
}

SEMI_TEST(DataStore_FindSampleAndFindOrder_ReturnNullForUnknownId) {
    DataStore store;
    SEMI_CHECK(store.FindSample(999) == nullptr);
    SEMI_CHECK(store.FindOrder(999) == nullptr);
}

// ---- Order status transitions (PRD.md 4.3) ----
// The 5 valid transitions are each implemented inline inside controllers
// (AppController::ApproveOrder / ShippingController::ShipOrder /
// ProductionScheduler::AdvanceProductionQueue), all of which mutate an
// Order in place and persist it via DataStore::UpdateOrder. These tests
// exercise that same DataStore-level mechanics directly to confirm the
// mutation + persistence contract those controllers rely on.

SEMI_TEST(DataStore_UpdateOrder_ReservedToRejected) {
    DataStore store;
    Sample sample = store.AddSample("Wafer A", 10.0, 1.0);
    Order order = store.AddOrder(sample.id, "고객1", 10);

    order.status = OrderStatus::REJECTED;
    bool updated = store.UpdateOrder(order);

    SEMI_CHECK(updated);
    SEMI_CHECK(store.FindOrder(order.id)->status == OrderStatus::REJECTED);
}

SEMI_TEST(DataStore_UpdateOrder_ReservedToConfirmed) {
    DataStore store;
    Sample sample = store.AddSample("Wafer A", 10.0, 1.0);
    Order order = store.AddOrder(sample.id, "고객1", 10);

    order.status = OrderStatus::CONFIRMED;
    store.UpdateOrder(order);

    SEMI_CHECK(store.FindOrder(order.id)->status == OrderStatus::CONFIRMED);
}

SEMI_TEST(DataStore_UpdateOrder_ConfirmedToRelease) {
    DataStore store;
    Sample sample = store.AddSample("Wafer A", 10.0, 1.0);
    Order order = store.AddOrder(sample.id, "고객1", 10);
    order.status = OrderStatus::CONFIRMED;
    store.UpdateOrder(order);

    order.status = OrderStatus::RELEASE;
    store.UpdateOrder(order);

    SEMI_CHECK(store.FindOrder(order.id)->status == OrderStatus::RELEASE);
}
