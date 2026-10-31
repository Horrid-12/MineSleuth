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

// Crash descriptions sometimes append debug fields ("Mode: fancy ...") that
// only add noise for a player. Keep the readable sentence.
inline std::string digestDescription(std::string description) {
    description = strings::trim(description);
    const std::size_t mode = description.find(" Mode:");
    if (mode != std::string::npos) {
        description = strings::trim(description.substr(0, mode));
    }
    if (description.size() > 220) {
        std::size_t stop = description.rfind(". ", 220);
        if (stop == std::string::npos) {
            stop = description.rfind(' ', 220);
        }
        if (stop != std::string::npos) {
            description = strings::trim(description.substr(0, stop)) + "...";
        }
    }
    return description;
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

// Plain-language copy for the common rules whose engine explanations still use
// terms such as "classpath", "heap", or "entrypoint".
inline bool applyCommonRuleCopy(const Diagnostic& diagnostic, const std::string& name,
                                bool thirdParty, DiagnosticSummary& summary) {
    if (diagnostic.ruleId == "out-of-memory") {
        summary.headline = "Minecraft ran out of memory";
        summary.detail =
            "Minecraft needed more memory (RAM) than your launcher allowed it to use.";
        summary.action =
            "In your launcher settings, give Minecraft more memory (for example 6 GB), close "
            "other apps, then try again.";
        return true;
    }

    if (diagnostic.ruleId == "class-not-found") {
        summary.headline = "A mod does not fit this Minecraft version";
        if (thirdParty && !name.empty()) {
            summary.detail =
                "The crash points at " + name +
                ", which tried to use a part of Minecraft or another mod that is not installed. "
                "This usually means the versions do not match.";
            summary.action =
                "Update " + name +
                " and its dependencies to versions made for your Minecraft version, then try "
                "again.";
        } else if (diagnostic.mod.isPlatform()) {
            summary.detail =
                "A mod tried to use a part of Minecraft that is not installed. This usually means "
                "the mod was made for a different Minecraft version.";
            summary.action =
                "Make sure every mod matches your exact Minecraft version, then update or remove "
                "the mod that crashed.";
        } else {
            summary.detail =
                "A mod tried to use a part of Minecraft or another mod that is not installed. "
                "This usually means a mod is missing or the versions do not match.";
            summary.action =
                "Make sure every mod matches your exact Minecraft version and that dependencies "
                "are installed, then try again.";
        }
        return true;
    }

    if (diagnostic.ruleId == "missing-mandatory-dependency") {
        summary.headline = "A required mod is missing";
        summary.detail =
            name.empty() ? "A mod needs another mod that is not installed."
                         : "This setup needs " + name + ", but it is not installed.";
        summary.action =
            name.empty()
                ? "Install the missing mod named in the error, then try again."
                : "Install " + name +
                      ", then try again. If you do not need the mod that requires it, remove "
                      "that mod instead.";
        return true;
    }

    if (diagnostic.ruleId == "entrypoint-failure") {
        summary.headline = "A mod failed to start";
        summary.detail =
            name.empty() ? "A mod crashed while Minecraft was starting up."
                         : name + " crashed while Minecraft was starting up.";
        summary.action =
            name.empty()
                ? "Update or reinstall the mod that failed, then try again."
                : "Update or reinstall " + name +
                      ". If it still fails, remove it to confirm it is the cause.";
        return true;
    }

    if (diagnostic.ruleId == "mixin-injection-failure") {
        summary.headline = "A mod conflicts with this Minecraft version";
        summary.detail =
            "A mod tried to change Minecraft code in a way this version does not allow. This "
            "usually means the mod is out of date or conflicts with another mod.";
        summary.action =
            name.empty()
                ? "Update your mods to versions made for this Minecraft version, then try again."
                : "Update " + name +
                      ", or remove it temporarily. Make sure all mods match your Minecraft "
                      "version.";
        return true;
    }

    if (diagnostic.ruleId == "unsupported-class-version") {
        summary.headline = "A mod needs a newer version of Java";
        summary.detail = "A mod was built for a newer version of Java than Minecraft is using.";
        summary.action =
            "In your launcher, switch to the Java version the mod needs, or install a build of "
            "the mod for your current Java version.";
        return true;
    }

    if (diagnostic.ruleId == "duplicate-mod-id") {
        summary.headline = "Two mods are using the same name";
        summary.detail =
            "Two mods use the same internal name, so Minecraft cannot tell them apart.";
        summary.action =
            name.empty()
                ? "Open your mods folder and remove the duplicate copy, then try again."
                : "Remove one copy of " + name + " from your mods folder, then try again.";
        return true;
    }

    if (diagnostic.ruleId == "repeated-error-cluster") {
        summary.headline = "The same error keeps happening";
        summary.detail = "MineSleuth saw this error " + std::to_string(diagnostic.occurrences) +
                         " times. Fixing the first one usually stops the rest.";
        summary.action = "Fix the first error, then check whether the repeats stop.";
        return true;
    }

    return false;
}

}  // namespace detail

inline DiagnosticSummary summarizeDiagnostic(const Diagnostic& diagnostic,
                                             const ModRegistry* registry = nullptr) {
    DiagnosticSummary summary;
    const std::string name = detail::displayName(diagnostic, registry);
    const bool thirdParty = detail::thirdPartyAttribution(diagnostic);

    if (diagnostic.ruleId == "unrecognized-error") {
        if (thirdParty && !name.empty()) {
            summary.headline = name + " is the most likely cause";
            summary.detail =
                "The crash points at " + name +
                "'s code. MineSleuth does not have a specific fix for this error yet.";
            summary.action = "Update " + name +
                             ", or remove it temporarily and try again. If the crash stops, that "
                             "mod was the cause.";
        } else if (diagnostic.mod.identified && diagnostic.mod.isPlatform()) {
            summary.headline = "Minecraft or its loader hit an unexpected error";
            summary.detail =
                "The error comes from Minecraft or its loader rather than a standalone mod. "
                "MineSleuth does not have a specific fix for this error yet.";
            summary.action =
                "Make sure every mod matches your exact Minecraft version, then try again. If it "
                "still crashes, remove mods you added recently.";
        } else {
            summary.headline = "Minecraft crashed unexpectedly";
            summary.detail =
                "MineSleuth could not match this crash to a known problem. It may be caused by a "
                "mod, a mod update, or another recent change. The exact error is in the Full Stack "
                "Trace tab if you need to ask for help.";
            summary.action =
                "If you added or updated a mod recently, undo that change and try again. If it "
                "still crashes, remove half of your mods and test. Keep narrowing it down until "
                "you find the culprit.";
        }
    } else if (diagnostic.ruleId == "crash-report-description") {
        const std::string description =
            detail::digestDescription(detail::crashDescription(diagnostic));
        if (detail::saysNotRelated(description)) {
            summary.headline = "This crash note is probably not the cause";
            summary.detail = "The game wrote: \"" + description +
                             "\". The game itself says this may not be related, so do not start "
                             "here.";
            summary.action =
                "Look at the main error first. Only come back to this note if that error mentions "
                "the feature named here.";
        } else {
            summary.headline = "The game reported a crash";
            summary.detail = "Minecraft's crash screen said: \"" + description +
                             "\". This tells you what the game was doing when it crashed.";
            summary.action =
                "Look at the first card for the main error. If this description names a mod or "
                "feature, start there.";
        }
    } else if (!detail::applyCommonRuleCopy(diagnostic, name, thirdParty, summary)) {
        summary.headline = diagnostic.title;
        summary.detail = diagnostic.explanation;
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
