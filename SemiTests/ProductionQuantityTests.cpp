// Unit tests for the 실생산량 (actual production quantity) formula defined
// in PRD.md 7.3/7.5: 실생산량 = ceil(부족분 / 수율).
//
// NOTE on what this file does and does not cover: the only production-code
// implementation of this formula lives in
// AppController::ApproveOrder (Controller/AppController.cpp), as a private
// method that is reached exclusively through the interactive
// std::cin-driven menu loop (ConsoleView reads directly from std::cin with
// no injectable abstraction - see View/ConsoleView.cpp). That makes it
// unreachable from an isolated unit test without either redirecting stdin
// for a full interactive scenario or changing AppController's access
// modifiers/structure, neither of which is this test-writer agent's place
// to do unilaterally (CLAUDE.md 6장: structural changes to a feat-*
// agent's files are out of scope here).
//
// AppController::ApproveOrder's formula, verbatim (as of this writing):
//   int shortage = order.quantity - availableStock;
//   double yield = (sample->yield > 0.0) ? sample->yield : 1.0;
//   int producedQuantity = static_cast<int>(std::ceil(shortage / yield));
//
// This file pins down that formula's boundary behavior as an explicit
// spec/regression check (PRD.md 7.3/7.5), and ProductionSchedulerTests.cpp
// separately verifies that once a producedQuantity value reaches the
// production queue (regardless of how it was computed), FIFO
// advance/completion handles it correctly. If AppController's formula is
// ever changed to disagree with PRD.md 7.3/7.5, that is a defect in
// feat-order-approval's code, not in this test.

#include <cmath>

#include "TestFramework.h"

namespace {

// Mirrors AppController::ApproveOrder's shortage/yield/ceil computation
// exactly (see file header) so PRD.md's boundary rules can be pinned down
// in an isolated, fast unit test.
int ComputeProducedQuantity(int quantity, int availableStock, double yield) {
    int shortage = quantity - availableStock;
    double effectiveYield = (yield > 0.0) ? yield : 1.0;
    return static_cast<int>(std::ceil(static_cast<double>(shortage) / effectiveYield));
}

} // namespace

SEMI_TEST(ProducedQuantity_YieldOne_EqualsShortageExactly) {
    SEMI_CHECK_EQ(ComputeProducedQuantity(/*quantity=*/70, /*availableStock=*/50, /*yield=*/1.0), 20);
}

SEMI_TEST(ProducedQuantity_ExactDivision_NoRoundingUp) {
    // shortage=20, yield=0.5 -> 20/0.5 = 40 exactly, ceil should not add 1.
    SEMI_CHECK_EQ(ComputeProducedQuantity(70, 50, 0.5), 40);
}

SEMI_TEST(ProducedQuantity_YieldBelowOne_RoundsUpRemainder) {
    // shortage=20, yield=0.9 -> 22.222..., must ceil up to 23, not truncate.
    SEMI_CHECK_EQ(ComputeProducedQuantity(70, 50, 0.9), 23);
}

SEMI_TEST(ProducedQuantity_ShortageOfOne_LowYield_StillCeils) {
    // shortage=1, yield=0.3 -> 3.33.. -> ceil 4.
    SEMI_CHECK_EQ(ComputeProducedQuantity(51, 50, 0.3), 4);
}

SEMI_TEST(ProducedQuantity_ZeroShortage_ProducesZero) {
    // Boundary: availableStock == quantity means no shortfall at all.
    SEMI_CHECK_EQ(ComputeProducedQuantity(50, 50, 0.5), 0);
}

SEMI_TEST(ProducedQuantity_DegenerateZeroYield_FallsBackToOne) {
    // Sample::yield is documented as being in (0,1]; a stray 0 must not
    // divide by zero (PRD.md 5.1 / AppController's defensive fallback).
    SEMI_CHECK_EQ(ComputeProducedQuantity(70, 50, 0.0), 20);
}

SEMI_TEST(ProducedQuantity_ShortageOfExactlyOne_YieldOne) {
    // Smallest possible positive shortage: still must be produced as 1 whole
    // unit even with a perfect yield.
    SEMI_CHECK_EQ(ComputeProducedQuantity(51, 50, 1.0), 1);
}
