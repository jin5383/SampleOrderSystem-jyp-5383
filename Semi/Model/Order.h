#pragma once

// Common domain model for an Order and its OrderStatus (PRD.md 5.2/5.3).
// This interface is fixed by project-bootstrap and must not be changed by
// feat-* agents without re-approval (see CLAUDE.md 5장).

#include <string>

#include "Json.h"

namespace sos::model {

enum class OrderStatus {
    RESERVED,
    REJECTED,
    PRODUCING,
    CONFIRMED,
    RELEASE
};

std::string ToString(OrderStatus status);
OrderStatus OrderStatusFromString(const std::string& text);

struct Order {
    int id = 0;
    int sampleId = 0;
    std::string customerName;
    int quantity = 0;
    OrderStatus status = OrderStatus::RESERVED;

    json::Value ToJson() const;
    static Order FromJson(const json::Value& value);
};

} // namespace sos::model
