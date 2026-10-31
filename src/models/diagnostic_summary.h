#pragma once

#include <cctype>
#include <string>
#include <string_view>
#include <vector>

#include "models/diagnostic.h"
#include "models/mod_registry.h"
#include "utils/strings.h"

namespace minesleuth {

// Presentation-only view of a Diagnostic. The engine keeps precise rule ids,
// titles, and evidence; this turns them into wording that makes sense to a
// player who does not know Java exception syntax.
struct DiagnosticSummary {
    std::string headline;
    std::string detail;
    std::string action;
    std::string technical;
};

namespace detail {

inline std::string prettifyId(std::string_view id) {
    std::string out;
    bool capitalize = true;
    for (char c : id) {
        if (c == '-' || c == '_' || c == '.') {
            if (!out.empty() && out.back() != ' ') {
                out.push_back(' ');
            }
            capitalize = true;
            continue;
        }
        out.push_back(capitalize ? static_cast<char>(std::toupper(static_cast<unsigned char>(c))) : c);
        capitalize = false;
    }
    return strings::trim(out);
}

inline std::string quotedText(std::string_view text) {
    const std::size_t open = text.find('"');
    if (open == std::string_view::npos) {
        return {};
    }
    const std::size_t close = text.find('"', open + 1);
    if (close == std::string_view::npos || close <= open + 1) {
        return {};
    }
    return std::string(text.substr(open + 1, close - open - 1));
}

inline std::string crashDescription(const Diagnostic& diagnostic) {
    const std::string quoted = quotedText(diagnostic.explanation);
    if (!quoted.empty()) {
        return quoted;
    }
    std::string title = diagnostic.title;
    for (const char* prefix : {"Crash: ", "Game-Reported Crash: "}) {
        if (strings::startsWith(title, prefix)) {
            title.erase(0, std::string_view(prefix).size());
            break;
        }
    }
    return strings::trim(title);
}

inline bool saysNotRelated(std::string_view description) {
    const std::string lower = strings::toLower(description);
    return lower.find("may not be related") != std::string::npos ||
           lower.find("not related to your crash") != std::string::npos ||
           lower.find("not necessarily") != std::string::npos;
}

inline std::string displayName(const Diagnostic& diagnostic, const ModRegistry* registry) {
    const ModAttribution& mod = diagnostic.mod;
    if (!mod.modName.empty() && mod.modName != mod.modId) {
        return mod.modName;
    }
    if (!mod.modId.empty()) {
        return prettifyId(mod.modId);
    }
    if (!mod.ownerPackage.empty() && registry != nullptr) {
        if (const ModRef* known = registry->matchPackage(mod.ownerPackage)) {
            return known->name.empty() ? prettifyId(known->id) : known->name;
        }
    }
    return {};
}

inline bool thirdPartyAttribution(const Diagnostic& diagnostic) {
    return diagnostic.mod.identified && !diagnostic.mod.isPlatform();
}

}  // namespace detail

inline DiagnosticSummary summarizeDiagnostic(const Diagnostic& diagnostic,
                                             const ModRegistry* registry = nullptr) {
    DiagnosticSummary summary;
    const std::string name = detail::displayName(diagnostic, registry);
    const bool thirdParty = detail::thirdPartyAttribution(diagnostic);

    if (diagnostic.ruleId == "unrecognized-error") {
        summary.headline = thirdParty && !name.empty()
                               ? name + " ran into an unexpected error"
                               : "Minecraft hit an unexpected error";
        summary.detail =
            "MineSleuth does not have a rule for this exact error yet, so it cannot confirm one "
            "root cause.";
        if (thirdParty && !name.empty()) {
            summary.detail += " The stack trace points at " + name + ", so start there.";
        } else if (diagnostic.mod.identified && diagnostic.mod.isPlatform()) {
            summary.detail +=
                " The error touches Minecraft or its loader rather than a standalone mod.";
        } else {
            summary.detail +=
                " The full trace may still help you spot the mod or library involved.";
        }
        summary.action =
            thirdParty && !name.empty()
                ? "Update or temporarily remove " + name +
                      ", then reproduce the crash. If it still happens, check the Full Stack Trace "
                      "tab for the deepest mod frame you recognise."
                : "Update your mods and check the Full Stack Trace tab for the deepest frame you "
                  "recognise.";
    } else if (diagnostic.ruleId == "crash-report-description") {
        const std::string description = detail::crashDescription(diagnostic);
        summary.headline = "The game reported a crash";
        summary.detail = "Minecraft's own crash screen said: \"" + description + "\".";
        if (detail::saysNotRelated(description)) {
            summary.detail +=
                " The game itself suggests this may not be the cause, so treat it as a hint rather "
                "than a diagnosis.";
            summary.action =
                "Check the main exception in the Full Stack Trace tab first. Only revisit this note "
                "if that trace points at the same feature.";
        } else {
            summary.detail +=
                " That wording comes from the game, so treat it as a hint rather than a confirmed "
                "cause.";
            summary.action =
                "Start with the feature or mod named in the description, then reproduce the crash "
                "with a smaller mod set.";
        }
    } else {
        summary.headline = diagnostic.title;
        summary.detail = diagnostic.explanation;
        if (diagnostic.ruleId == "class-not-found" && diagnostic.mod.isPlatform()) {
            summary.headline = "A mod does not match this Minecraft version";
        } else if (diagnostic.ruleId == "out-of-memory") {
            summary.headline = "Minecraft ran out of memory";
        } else if (diagnostic.ruleId == "missing-mandatory-dependency") {
            summary.headline = "A required mod is missing";
        } else if (diagnostic.ruleId == "entrypoint-failure") {
            summary.headline = "A mod failed to start";
        }
        summary.action = diagnostic.mod.actionStep(diagnostic.ruleId);
        if (summary.action.empty() && !diagnostic.suggestions.empty()) {
            summary.action = diagnostic.suggestions.front();
        }
    }

    if (summary.headline.empty()) {
        summary.headline = "Issue detected";
    }

    summary.technical = diagnostic.title;
    if (!diagnostic.evidence.empty()) {
        if (!summary.technical.empty()) {
            summary.technical += '\n';
        }
        summary.technical += "Evidence: " + diagnostic.evidence;
    }
    if (diagnostic.mod.identified) {
        summary.technical += "\nLead: " + diagnostic.mod.label();
        if (diagnostic.mod.basisText()[0] != '\0') {
            summary.technical += " (" + std::string(diagnostic.mod.basisText()) + ")";
        }
    }
    return summary;
}

}  // namespace minesleuth
