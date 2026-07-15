#pragma once

// FIFO production queue advance/catch-up logic (PRD.md 5.5/7.5). This is the
// feat-production-line half of the interface contract shared with
// feat-order-approval (AppController::ApproveOrder only enqueues a WAITING
// item with orderId/sampleId/producedQuantity filled in; everything below —
// WAITING->IN_PROGRESS promotion, startTime/endTime calculation, DONE
// completion, Sample.stock/Order status updates — belongs here).
//
// Implemented as a free Model-layer function (not a DataStore member) so
// DataStore.h/cpp stays unchanged per CLAUDE.md 4장/6장.

#include "DataStore.h"

namespace sos::model {

// Advances the production queue to the current wall-clock time:
//  - If the front item is WAITING, promotes it to IN_PROGRESS and sets its
//    startTime (now, or the previous item's endTime if this promotion is a
//    direct continuation of a just-completed item) and endTime
//    (startTime + avgProductionTime * producedQuantity, in minutes).
//  - While the front item is IN_PROGRESS and its endTime has already passed,
//    marks it DONE: adds its producedQuantity to the sample's stock,
//    transitions its order PRODUCING -> CONFIRMED, removes it from the
//    queue, and repeats for the new front item (PRD.md 7.5 "혹시나 끝났다면
//    전부 done 처리").
// Safe to call repeatedly (e.g. on every entry to the production-line
// screen) and on startup right after DataStore::Load.
void AdvanceProductionQueue(DataStore& dataStore);

} // namespace sos::model
