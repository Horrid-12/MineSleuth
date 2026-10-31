#include <gtest/gtest.h>

#include <string>

#include "models/diagnostic_summary.h"
#include "models/mod_registry.h"

using namespace minesleuth;

namespace {

Diagnostic unrecognizedDiagnostic() {
    Diagnostic diagnostic;
    diagnostic.ruleId = "unrecognized-error";
    diagnostic.title =
        "Unhandled java.lang.RuntimeException: java.lang.RuntimeException: "
        "org.bytedeco.javacv.FFmpegFrameRecorder$Exception: avcodec_open2() failed";
    diagnostic.explanation =
        "No known-issue rule matched this error with the available evidence, so no specific root "
        "cause can be claimed. The stack trace points at "
        "com.moulberry.flashback.exporting.ExportJob.run.";
    diagnostic.evidence =
        "java.lang.RuntimeException: org.bytedeco.javacv.FFmpegFrameRecorder$Exception: "
        "avcodec_open2() failed (log line 12)";
    diagnostic.severity = Severity::Error;
    diagnostic.confidence = Confidence::Unverified;
    return diagnostic;
}

}  // namespace

TEST(DiagnosticSummaryTest, UnrecognizedErrorUsesPlainLanguage) {
    Diagnostic diagnostic = unrecognizedDiagnostic();
    diagnostic.mod.identified = true;
    diagnostic.mod.modId = "flashback";
    diagnostic.mod.modName = "Flashback";
    diagnostic.mod.ownerPackage = "com.moulberry.flashback.exporting";

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic);

    EXPECT_EQ(summary.headline, "Flashback is the most likely cause");
    EXPECT_EQ(summary.detail.find("java.lang"), std::string::npos);
    EXPECT_EQ(summary.detail.find('$'), std::string::npos);
    EXPECT_NE(summary.detail.find("Flashback"), std::string::npos);
    EXPECT_NE(summary.action.find("Flashback"), std::string::npos);
    EXPECT_NE(summary.action.find("remove it temporarily"), std::string::npos);
    // The raw exception text stays available for the technical tooltip.
    EXPECT_NE(summary.technical.find("java.lang.RuntimeException"), std::string::npos);
}

TEST(DiagnosticSummaryTest, UnrecognizedErrorWithoutAttributionStaysHonest) {
    const DiagnosticSummary summary = summarizeDiagnostic(unrecognizedDiagnostic());

    EXPECT_EQ(summary.headline, "Minecraft crashed unexpectedly");
    EXPECT_NE(summary.detail.find("could not match"), std::string::npos);
    EXPECT_NE(summary.detail.find("Full Stack Trace"), std::string::npos);
    EXPECT_EQ(summary.detail.find("flashback"), std::string::npos);
    EXPECT_EQ(summary.action.find("Update or remove"), std::string::npos);
    EXPECT_NE(summary.action.find("remove half of your mods"), std::string::npos);
    EXPECT_NE(summary.action.find("added or updated a mod"), std::string::npos);
}

TEST(DiagnosticSummaryTest, UnrelatedCrashDescriptionIsDownplayed) {
    Diagnostic diagnostic;
    diagnostic.ruleId = "crash-report-description";
    diagnostic.title =
        "Crash: This section contains information related to dynamic lighting, this may not be "
        "related to your crash";
    diagnostic.explanation =
        "The game wrote its own description for this crash: \"This section contains information "
        "related to dynamic lighting, this may not be related to your crash. Mode: fancy Dynamic "
        "Light Sources: 0 Spatial Hash Occupancy: 0 / 1024\". Reported environment: Minecraft "
        "Version 1.21.11.";
    diagnostic.evidence = "This section contains information related to dynamic lighting";
    diagnostic.severity = Severity::Error;
    diagnostic.confidence = Confidence::Confirmed;

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic);

    EXPECT_EQ(summary.headline, "This crash note is probably not the cause");
    EXPECT_NE(summary.detail.find("may not be related"), std::string::npos);
    EXPECT_EQ(summary.detail.find("Mode:"), std::string::npos);
    EXPECT_EQ(summary.detail.find("Spatial Hash"), std::string::npos);
    EXPECT_NE(summary.action.find("main error"), std::string::npos);
    EXPECT_NE(summary.technical.find("Crash:"), std::string::npos);
}

TEST(DiagnosticSummaryTest, OutOfMemoryUsesEverydayWords) {
    Diagnostic diagnostic;
    diagnostic.ruleId = "out-of-memory";
    diagnostic.title = "Out of memory";
    diagnostic.explanation = "The JVM ran out of heap space.";
    diagnostic.suggestions = {"Increase the memory allocation in your launcher profile."};
    diagnostic.severity = Severity::Critical;
    diagnostic.confidence = Confidence::Confirmed;

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic);

    EXPECT_EQ(summary.headline, "Minecraft ran out of memory");
    EXPECT_NE(summary.detail.find("RAM"), std::string::npos);
    EXPECT_EQ(summary.detail.find("JVM"), std::string::npos);
    EXPECT_NE(summary.action.find("more memory"), std::string::npos);
}

TEST(DiagnosticSummaryTest, PlatformClassConflictGetsPlayerFacingHeadline) {
    Diagnostic diagnostic;
    diagnostic.ruleId = "class-not-found";
    diagnostic.title = "Class or member not found";
    diagnostic.explanation = "Code referenced a class that is not on the classpath.";
    diagnostic.mod.identified = true;
    diagnostic.mod.modId = "minecraft";
    diagnostic.mod.ownerPackage = "net.minecraft.class_1439";
    diagnostic.mod.frame = "net.minecraft.class_1439.method_37908";

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic);

    EXPECT_EQ(summary.headline, "A mod does not fit this Minecraft version");
    EXPECT_NE(summary.action.find("matches your exact Minecraft version"), std::string::npos);
    EXPECT_EQ(summary.action.find("Update or remove Minecraft"), std::string::npos);
}

TEST(DiagnosticSummaryTest, RegistryResolvesPackageToModName) {
    Diagnostic diagnostic = unrecognizedDiagnostic();
    diagnostic.mod.identified = true;
    diagnostic.mod.ownerPackage = "com.moulberry.flashback.exporting";

    ModRegistry registry;
    registry.add({"flashback", "Flashback", "1.0.0", "crash report"});

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic, &registry);

    EXPECT_NE(summary.headline.find("Flashback"), std::string::npos);
    EXPECT_NE(summary.action.find("Flashback"), std::string::npos);
}

TEST(DiagnosticSummaryTest, MissingDependencyExplainsWhatToInstall) {
    Diagnostic diagnostic;
    diagnostic.ruleId = "missing-mandatory-dependency";
    diagnostic.title = "Missing mod dependency";
    diagnostic.explanation = "The log explicitly reports a mod dependency that is absent.";
    diagnostic.mod.identified = true;
    diagnostic.mod.modId = "coolutil";
    diagnostic.mod.modName = "Cool Util";

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic);

    EXPECT_EQ(summary.headline, "A required mod is missing");
    EXPECT_NE(summary.detail.find("Cool Util"), std::string::npos);
    EXPECT_NE(summary.action.find("Install Cool Util"), std::string::npos);
}

TEST(DiagnosticSummaryTest, DuplicateModIdExplainsTheConflict) {
    Diagnostic diagnostic;
    diagnostic.ruleId = "duplicate-mod-id";
    diagnostic.title = "Duplicate mod id";
    diagnostic.explanation = "Two installed mods declare the same mod id.";
    diagnostic.mod.identified = true;
    diagnostic.mod.modId = "examplemod";
    diagnostic.mod.modName = "Example Mod";

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic);

    EXPECT_EQ(summary.headline, "Two mods are using the same name");
    EXPECT_NE(summary.detail.find("same internal name"), std::string::npos);
    EXPECT_NE(summary.action.find("Example Mod"), std::string::npos);
}
