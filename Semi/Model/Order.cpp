#include "Order.h"

#include <stdexcept>

namespace sos::model {

std::string ToString(OrderStatus status) {
    switch (status) {
        case OrderStatus::RESERVED: return "RESERVED";
        case OrderStatus::REJECTED: return "REJECTED";
        case OrderStatus::PRODUCING: return "PRODUCING";
        case OrderStatus::CONFIRMED: return "CONFIRMED";
        case OrderStatus::RELEASE: return "RELEASE";
    }
    return "RESERVED";
}

OrderStatus OrderStatusFromString(const std::string& text) {
    if (text == "RESERVED") return OrderStatus::RESERVED;
    if (text == "REJECTED") return OrderStatus::REJECTED;
    if (text == "PRODUCING") return OrderStatus::PRODUCING;
    if (text == "CONFIRMED") return OrderStatus::CONFIRMED;
    if (text == "RELEASE") return OrderStatus::RELEASE;
    // Unknown/legacy values default to RESERVED rather than throwing, so a
    // corrupt data file does not crash the whole application on load.
    return OrderStatus::RESERVED;
}

json::Value Order::ToJson() const {
    json::Value value = json::Value::MakeObject();
    value.Set("id", id);
    value.Set("sampleId", sampleId);
    value.Set("customerName", customerName);
    value.Set("quantity", quantity);
    value.Set("status", ToString(status));
    return value;
}

Order Order::FromJson(const json::Value& value) {
    Order order;
    if (const json::Value* field = value.Get("id")) {
        order.id = field->AsInt();
    }
    if (const json::Value* field = value.Get("sampleId")) {
        order.sampleId = field->AsInt();
    }
    if (const json::Value* field = value.Get("customerName")) {
        order.customerName = field->AsString();
    }
    if (const json::Value* field = value.Get("quantity")) {
        order.quantity = field->AsInt();
    }
    if (const json::Value* field = value.Get("status")) {
        order.status = OrderStatusFromString(field->AsString());
    }
    return order;
}

} // namespace sos::model
