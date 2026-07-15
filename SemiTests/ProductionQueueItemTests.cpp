// Unit tests for ProductionQueueItem's JSON (de)serialization and absolute
// epoch-second time conversions (PRD.md 5.5): required for the "재실행 시
// 진행률/완료 처리" rule, which depends on startTime/endTime surviving a
// save/load round trip as absolute times, not relative durations.

#include "../Semi/Model/ProductionQueueItem.h"
#include "TestFramework.h"

using sos::model::FromEpochSeconds;
using sos::model::ProductionQueueItem;
using sos::model::ProductionQueueStatus;
using sos::model::ToEpochSeconds;

SEMI_TEST(ProductionQueueItem_EpochRoundTrip_PreservesSecondPrecision) {
    auto now = std::chrono::system_clock::now();
    long long epoch = ToEpochSeconds(now);
    auto restored = FromEpochSeconds(epoch);
    SEMI_CHECK_EQ(ToEpochSeconds(restored), epoch);
}

SEMI_TEST(ProductionQueueItem_ToJsonFromJson_WaitingItem_HasNullTimes) {
    ProductionQueueItem item;
    item.orderId = 3;
    item.sampleId = 7;
    item.producedQuantity = 12;
    item.status = ProductionQueueStatus::WAITING;
    // startTime/endTime intentionally left as std::nullopt (not yet started).

    ProductionQueueItem restored = ProductionQueueItem::FromJson(item.ToJson());

    SEMI_CHECK_EQ(restored.orderId, item.orderId);
    SEMI_CHECK_EQ(restored.sampleId, item.sampleId);
    SEMI_CHECK_EQ(restored.producedQuantity, item.producedQuantity);
    SEMI_CHECK(restored.status == ProductionQueueStatus::WAITING);
    SEMI_CHECK(!restored.startTime.has_value());
    SEMI_CHECK(!restored.endTime.has_value());
}

SEMI_TEST(ProductionQueueItem_ToJsonFromJson_InProgressItem_RoundTripsAbsoluteTimes) {
    ProductionQueueItem item;
    item.orderId = 3;
    item.sampleId = 7;
    item.producedQuantity = 12;
    item.status = ProductionQueueStatus::IN_PROGRESS;
    item.startTime = std::chrono::system_clock::now();
    item.endTime = *item.startTime + std::chrono::minutes(45);

    ProductionQueueItem restored = ProductionQueueItem::FromJson(item.ToJson());

    SEMI_CHECK(restored.status == ProductionQueueStatus::IN_PROGRESS);
    SEMI_CHECK(restored.startTime.has_value());
    SEMI_CHECK(restored.endTime.has_value());
    SEMI_CHECK_EQ(ToEpochSeconds(*restored.startTime), ToEpochSeconds(*item.startTime));
    SEMI_CHECK_EQ(ToEpochSeconds(*restored.endTime), ToEpochSeconds(*item.endTime));
}

SEMI_TEST(ProductionQueueStatus_ToString_RoundTripsAllValues) {
    const ProductionQueueStatus all[] = {ProductionQueueStatus::WAITING, ProductionQueueStatus::IN_PROGRESS,
                                          ProductionQueueStatus::DONE};
    for (ProductionQueueStatus status : all) {
        SEMI_CHECK(sos::model::ProductionQueueStatusFromString(sos::model::ToString(status)) == status);
    }
}
