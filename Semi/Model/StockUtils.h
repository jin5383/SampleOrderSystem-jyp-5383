#pragma once

// Shared "available stock" calculation (PRD.md 7.3.1, 12장 #1/#2). Reused by
// feat-order-approval (승인 시 충분/부족 판단) and feat-monitoring (재고
// 여유/부족/고갈 판정) so the derivation logic lives in a single place
// (CLAUDE.md 7장 "중복 제거" 원칙). Sample/Order are read-only here; no
// reservation amount is stored on either struct — it is always re-derived
// from the current order list.

#include <vector>

#include "Order.h"
#include "Sample.h"

namespace sos::model {

// Computes how much of `sample`'s physical stock (Sample::stock) is still
// free to cover a new order, after subtracting what other CONFIRMED/
// PRODUCING orders for the same sample have already claimed.
//
// Reservation rule (PRD.md 7.3.1, 12장 #2): orders for the same sample that
// are currently CONFIRMED or PRODUCING (i.e. approved but not yet RELEASEd)
// are walked in ascending Order::id order (the order they were originally
// approved in) and each one claims min(order.quantity, stock still
// unclaimed at that point) — not necessarily its full quantity, since any
// shortfall for a PRODUCING order was already routed to the production
// queue rather than reserved against Sample::stock.
//
// The result can be negative (e.g. Sample::stock was reduced by a RELEASE
// after an earlier order already claimed against it); callers that only
// care about "enough vs. not enough" should compare directly against the
// requested quantity rather than clamping to zero.
int ComputeAvailableStock(const Sample& sample, const std::vector<Order>& allOrders);

// Computes how much of `sample`'s physical stock the single order
// identified by `orderId` actually claimed, using the exact same
// simulation as ComputeAvailableStock (same-sample CONFIRMED/PRODUCING
// orders walked in ascending Order::id order, each claiming
// min(order.quantity, stock still unclaimed at that point) — PRD.md 7.3.1,
// 12장 #2). Used by feat-shipping (PRD.md 7.6) to know exactly how much to
// subtract from Sample::stock when a CONFIRMED order is RELEASEd.
//
// Returns 0 if `orderId` does not refer to a CONFIRMED/PRODUCING order for
// this sample (nothing claimed). By construction, summing this function's
// result over every CONFIRMED/PRODUCING order for `sample` equals
// `sample.stock - ComputeAvailableStock(sample, allOrders)`.
int ComputeClaimedQuantity(const Sample& sample, const std::vector<Order>& allOrders, int orderId);

// Computes the total quantity "demanded" against `sample`'s physical stock
// by orders that have been approved but not yet shipped: the sum of
// Order::quantity across all CONFIRMED + PRODUCING orders for this sample
// (PRD.md 7.4, 12장 #1). Used by feat-monitoring to decide 여유/부족/고갈
// (this is the same order set as ComputeAvailableStock's reservation walk,
// but reports the raw demand total rather than the derived available
// stock).
int ComputeReservedDemand(const Sample& sample, const std::vector<Order>& allOrders);

// Computes 실생산량 = ceil(shortage / yield) (PRD.md 7.3). `yield` is
// documented as being in (0, 1] with a default of 1.0 (PRD.md 5.1); a
// degenerate value <= 0 is treated as 1.0 so this never divides by zero.
// Shared by feat-order-approval (실제 승인 처리) and the 승인 확인 화면
// 미리보기 (동일 공식이 두 곳에서 어긋나지 않도록, CLAUDE.md 7장 "중복 제거").
int ComputeProducedQuantity(int shortage, double yield);

} // namespace sos::model
