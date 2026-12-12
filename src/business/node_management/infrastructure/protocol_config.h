#pragma once

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <utility>


// Protocol-specific fields are preserved as JSON. The parser should provide an object.
struct ProtocolConfig
    {
    nlohmann::json fields_ = nlohmann::json::object();

    explicit ProtocolConfig(nlohmann::json value = nlohmann::json::object())
        : fields_(std::move(value))
        {
        if (!fields_.is_object())
            {
            throw std::invalid_argument(
                "ProtocolConfig.fields must be a JSON object");
            }
        }
    };
