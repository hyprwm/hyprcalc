#include "app/App.hpp"
#include "helpers/Logger.hpp"

#include <hyprutils/cli/ArgumentParser.hpp>

#include <array>
#include <format>
#include <optional>
#include <print>
#include <string_view>

using namespace Hyprutils::CLI;

static bool registerOptions(CArgumentParser& parser) {
    return parser.registerStringOption("mode", "m", "Start in a mode: basic, scientific or graphing") && parser.registerBoolOption("verbose", "", "Enable more logging") &&
        parser.registerBoolOption("help", "h", "Show the help menu");
}

// in the order of eMode
constexpr std::array<std::string_view, 3> MODE_NAMES = {"basic", "scientific", "graphing"};

static std::optional<eMode>               modeNamed(std::string_view name) {
    for (size_t i = 0; i < MODE_NAMES.size(); ++i) {
        if (MODE_NAMES[i] == name)
            return sc<eMode>(i);
    }

    return std::nullopt;
}

int main(int argc, const char** argv) {
    CArgumentParser parser({argv, sc<size_t>(argc)});

    g_logger->setLogLevel(LOG_WARN);

    if (!registerOptions(parser)) {
        g_logger->log(LOG_CRIT, "Failed registering arguments");
        return 1;
    }

    if (const auto RET = parser.parse(); !RET) {
        g_logger->log(LOG_ERR, "Failed parsing arguments: {}", RET.error());
        return 1;
    }

    if (parser.getBool("help").value_or(false)) {
        std::println("{}", parser.getDescription(std::format("hyprcalc v{}", HYPRCALC_VERSION)));
        return 0;
    }

    if (parser.getBool("verbose").value_or(false))
        g_logger->setLogLevel(LOG_TRACE);

    const auto NAME = parser.getString("mode").value_or("basic");
    const auto MODE = modeNamed(NAME);

    if (!MODE) {
        g_logger->log(LOG_ERR, "There's no mode named {}, it can be basic, scientific or graphing", NAME);
        return 1;
    }

    return CApp{*MODE}.run();
}
