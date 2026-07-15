#pragma once

// Common domain model for a Sample (PRD.md 5.1). This interface is fixed by
// project-bootstrap and must not be changed by feat-* agents without
// re-approval (see CLAUDE.md 5장).

#include <string>

#include "Json.h"

namespace sos::model {

struct Sample {
    int id = 0;
    std::string name;
    double avgProductionTime = 0.0; // min/ea
    double yield = 1.0;             // 0~1, default 1.0
    int stock = 0;                  // ea

    json::Value ToJson() const;
    static Sample FromJson(const json::Value& value);
};

} // namespace sos::model
