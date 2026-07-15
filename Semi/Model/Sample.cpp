#include "Sample.h"

namespace sos::model {

json::Value Sample::ToJson() const {
    json::Value value = json::Value::MakeObject();
    value.Set("id", id);
    value.Set("name", name);
    value.Set("avgProductionTime", avgProductionTime);
    value.Set("yield", yield);
    value.Set("stock", stock);
    return value;
}

Sample Sample::FromJson(const json::Value& value) {
    Sample sample;
    if (const json::Value* field = value.Get("id")) {
        sample.id = field->AsInt();
    }
    if (const json::Value* field = value.Get("name")) {
        sample.name = field->AsString();
    }
    if (const json::Value* field = value.Get("avgProductionTime")) {
        sample.avgProductionTime = field->AsNumber();
    }
    if (const json::Value* field = value.Get("yield")) {
        sample.yield = field->AsNumber();
    }
    if (const json::Value* field = value.Get("stock")) {
        sample.stock = field->AsInt();
    }
    return sample;
}

} // namespace sos::model
