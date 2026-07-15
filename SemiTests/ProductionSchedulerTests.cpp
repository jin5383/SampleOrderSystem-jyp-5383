// Unit tests for AdvanceProductionQueue (PRD.md 5.5/7.5): FIFO ordering,
// WAITING->IN_PROGRESS promotion, startTime/endTime computation, DONE
// completion (stock update + PRODUCING->CONFIRMED transition), and the
// re-run/catch-up "혹시나 끝났다면 전부 done 처리" chained-completion rule.

#include <chrono>

#include "../Semi/Model/DataStore.h"
#include "../Semi/Model/ProductionScheduler.h"
#include "TestFramework.h"

using namespace std::chrono_literals;

using sos::model::AdvanceProductionQueue;
using sos::model::DataStore;
using sos::model::Order;
using sos::model::OrderStatus;
using sos::model::ProductionQueueItem;
using sos::model::ProductionQueueStatus;
using sos::model::Sample;
using sos::model::TimePoint;

namespace {

TimePoint Now() {
    return std::chrono::system_clock::now();
}

// Registers a sample + a PRODUCING order + a WAITING queue item for it, the
// same shape AppController::ApproveOrder produces (orderId/sampleId/
// producedQuantity filled in, status WAITING, no startTime/endTime yet).
struct Fixture {
    DataStore store;
    int sampleId = 0;
    int orderId = 0;

    Fixture(double avgProductionTime, int producedQuantity) {
        Sample sample = store.AddSample("Wafer", avgProductionTime, 1.0);
        sampleId = sample.id;
        Order order = store.AddOrder(sampleId, "Customer", producedQuantity);
        order.status = OrderStatus::PRODUCING;
        store.UpdateOrder(order);
        orderId = order.id;

        ProductionQueueItem item;
        item.orderId = orderId;
        item.sampleId = sampleId;
        item.producedQuantity = producedQuantity;
        item.status = ProductionQueueStatus::WAITING;
        store.AddProductionQueueItem(item);
    }
};

} // namespace

SEMI_TEST(ProductionScheduler_WaitingItem_PromotesToInProgressWithComputedEndTime) {
    // avgProductionTime 10 min/ea * producedQuantity 3 = 30 min total.
    Fixture fixture(/*avgProductionTime=*/10.0, /*producedQuantity=*/3);

    AdvanceProductionQueue(fixture.store);

    const auto& queue = fixture.store.GetProductionQueue();
    SEMI_CHECK_EQ(static_cast<int>(queue.size()), 1);
    const ProductionQueueItem& front = queue.front();
    SEMI_CHECK(front.status == ProductionQueueStatus::IN_PROGRESS);
    SEMI_CHECK(front.startTime.has_value());
    SEMI_CHECK(front.endTime.has_value());

    auto totalMinutes = std::chrono::duration_cast<std::chrono::duration<double, std::ratio<60>>>(
        *front.endTime - *front.startTime);
    SEMI_CHECK(totalMinutes.count() > 29.999 && totalMinutes.count() < 30.001);

    // Order stays PRODUCING; nothing is DONE yet.
    SEMI_CHECK(fixture.store.FindOrder(fixture.orderId)->status == OrderStatus::PRODUCING);
}

SEMI_TEST(ProductionScheduler_NotYetFinished_StaysInProgress_NoStockChange) {
    Fixture fixture(1000.0, 1); // huge duration so it cannot finish "now"
    AdvanceProductionQueue(fixture.store); // promote to IN_PROGRESS

    AdvanceProductionQueue(fixture.store); // re-entrant call: should be a no-op

    const auto& queue = fixture.store.GetProductionQueue();
    SEMI_CHECK_EQ(static_cast<int>(queue.size()), 1);
    SEMI_CHECK(queue.front().status == ProductionQueueStatus::IN_PROGRESS);
    SEMI_CHECK_EQ(fixture.store.FindSample(fixture.sampleId)->stock, 0);
    SEMI_CHECK(fixture.store.FindOrder(fixture.orderId)->status == OrderStatus::PRODUCING);
}

SEMI_TEST(ProductionScheduler_ElapsedItem_CompletesAndTransitionsOrderToConfirmed) {
    Fixture fixture(10.0, 5); // producedQuantity 5

    // Simulate an item that already started in the past and is due.
    ProductionQueueItem& item = fixture.store.GetProductionQueue().front();
    item.status = ProductionQueueStatus::IN_PROGRESS;
    item.startTime = Now() - 20min;
    item.endTime = Now() - 1min; // already passed

    AdvanceProductionQueue(fixture.store);

    SEMI_CHECK(fixture.store.GetProductionQueue().empty()); // removed once DONE
    SEMI_CHECK_EQ(fixture.store.FindSample(fixture.sampleId)->stock, 5); // producedQuantity added
    SEMI_CHECK(fixture.store.FindOrder(fixture.orderId)->status == OrderStatus::CONFIRMED);
}

SEMI_TEST(ProductionScheduler_ChainedCompletion_AdvancesMultipleDueItemsInOneCall) {
    // Two items: the first is already overdue; the second is still WAITING
    // and should be started immediately after the first is marked DONE (PRD
    // "혹시나 끝났다면 전부 done 처리"), and if its computed duration is 0 it
    // should also complete in the same call.
    DataStore store;
    Sample sample = store.AddSample("Wafer", /*avgProductionTime=*/0.0, 1.0);

    Order order1 = store.AddOrder(sample.id, "C1", 3);
    order1.status = OrderStatus::PRODUCING;
    store.UpdateOrder(order1);

    Order order2 = store.AddOrder(sample.id, "C2", 2);
    order2.status = OrderStatus::PRODUCING;
    store.UpdateOrder(order2);

    ProductionQueueItem item1;
    item1.orderId = order1.id;
    item1.sampleId = sample.id;
    item1.producedQuantity = 3;
    item1.status = ProductionQueueStatus::IN_PROGRESS;
    item1.startTime = Now() - 10min;
    item1.endTime = Now() - 1min; // overdue
    store.AddProductionQueueItem(item1);

    ProductionQueueItem item2;
    item2.orderId = order2.id;
    item2.sampleId = sample.id;
    item2.producedQuantity = 2;
    item2.status = ProductionQueueStatus::WAITING; // still waiting, FIFO behind item1
    store.AddProductionQueueItem(item2);

    AdvanceProductionQueue(store);

    // avgProductionTime is 0, so item2's total production time is 0 minutes:
    // its computed endTime equals its startTime (chained from item1's
    // endTime), which is already <= now, so it should also complete in the
    // same call ("연쇄적으로 DONE 처리").
    SEMI_CHECK(store.GetProductionQueue().empty());
    SEMI_CHECK_EQ(store.FindSample(sample.id)->stock, 5); // 3 + 2
    SEMI_CHECK(store.FindOrder(order1.id)->status == OrderStatus::CONFIRMED);
    SEMI_CHECK(store.FindOrder(order2.id)->status == OrderStatus::CONFIRMED);
}

SEMI_TEST(ProductionScheduler_FifoOrder_SecondItemDoesNotStartBeforeFirstFinishes) {
    // First item still genuinely in progress (endTime in the future): the
    // second (WAITING) item must remain WAITING, confirming only the front
    // of the queue can ever be IN_PROGRESS (PRD.md 7.5 FIFO 규칙).
    DataStore store;
    Sample sample = store.AddSample("Wafer", 5.0, 1.0);

    Order order1 = store.AddOrder(sample.id, "C1", 1);
    order1.status = OrderStatus::PRODUCING;
    store.UpdateOrder(order1);
    Order order2 = store.AddOrder(sample.id, "C2", 1);
    order2.status = OrderStatus::PRODUCING;
    store.UpdateOrder(order2);

    ProductionQueueItem item1;
    item1.orderId = order1.id;
    item1.sampleId = sample.id;
    item1.producedQuantity = 1;
    item1.status = ProductionQueueStatus::IN_PROGRESS;
    item1.startTime = Now();
    item1.endTime = Now() + 60min; // far in the future: not due
    store.AddProductionQueueItem(item1);

    ProductionQueueItem item2;
    item2.orderId = order2.id;
    item2.sampleId = sample.id;
    item2.producedQuantity = 1;
    item2.status = ProductionQueueStatus::WAITING;
    store.AddProductionQueueItem(item2);

    AdvanceProductionQueue(store);

    const auto& queue = store.GetProductionQueue();
    SEMI_CHECK_EQ(static_cast<int>(queue.size()), 2);
    SEMI_CHECK(queue[0].status == ProductionQueueStatus::IN_PROGRESS);
    SEMI_CHECK(queue[1].status == ProductionQueueStatus::WAITING); // untouched, still behind
}
