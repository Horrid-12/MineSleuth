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

    EXPECT_EQ(summary.headline, "Flashback ran into an unexpected error");
    EXPECT_EQ(summary.detail.find("java.lang"), std::string::npos);
    EXPECT_EQ(summary.detail.find('$'), std::string::npos);
    EXPECT_NE(summary.detail.find("Flashback"), std::string::npos);
    EXPECT_NE(summary.action.find("Flashback"), std::string::npos);
    EXPECT_NE(summary.action.find("Update"), std::string::npos);
    // The raw exception text stays available for the technical tooltip.
    EXPECT_NE(summary.technical.find("java.lang.RuntimeException"), std::string::npos);
}

TEST(DiagnosticSummaryTest, UnrecognizedErrorWithoutAttributionStaysHonest) {
    const DiagnosticSummary summary = summarizeDiagnostic(unrecognizedDiagnostic());

    EXPECT_EQ(summary.headline, "Minecraft hit an unexpected error");
    EXPECT_NE(summary.detail.find("cannot confirm"), std::string::npos);
    EXPECT_EQ(summary.detail.find("flashback"), std::string::npos);
    EXPECT_EQ(summary.action.find("Update or remove"), std::string::npos);
    EXPECT_NE(summary.action.find("Full Stack Trace"), std::string::npos);
}

TEST(DiagnosticSummaryTest, UnrelatedCrashDescriptionIsDownplayed) {
    Diagnostic diagnostic;
    diagnostic.ruleId = "crash-report-description";
    diagnostic.title =
        "Crash: This section contains information related to dynamic lighting, this may not be "
        "related to your crash";
    diagnostic.explanation =
        "The game wrote its own description for this crash: \"This section contains information "
        "related to dynamic lighting, this may not be related to your crash.\" Reported "
        "environment: Minecraft Version 1.21.11.";
    diagnostic.evidence = "This section contains information related to dynamic lighting";
    diagnostic.severity = Severity::Error;
    diagnostic.confidence = Confidence::Confirmed;

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic);

    EXPECT_EQ(summary.headline, "The game reported a crash");
    EXPECT_NE(summary.detail.find("may not be the cause"), std::string::npos);
    EXPECT_NE(summary.action.find("Full Stack Trace"), std::string::npos);
    EXPECT_NE(summary.technical.find("Crash:"), std::string::npos);
}

TEST(DiagnosticSummaryTest, RecognizedRuleKeepsSpecificHeadlineAndAdvice) {
    Diagnostic diagnostic;
    diagnostic.ruleId = "out-of-memory";
    diagnostic.title = "Out of memory";
    diagnostic.explanation = "The JVM ran out of heap space.";
    diagnostic.suggestions = {"Increase the memory allocation in your launcher profile."};
    diagnostic.severity = Severity::Critical;
    diagnostic.confidence = Confidence::Confirmed;

    const DiagnosticSummary summary = summarizeDiagnostic(diagnostic);

    EXPECT_EQ(summary.headline, "Minecraft ran out of memory");
    EXPECT_EQ(summary.detail, diagnostic.explanation);
    EXPECT_EQ(summary.action, diagnostic.suggestions.front());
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

    EXPECT_EQ(summary.headline, "A mod does not match this Minecraft version");
    EXPECT_NE(summary.action.find("different Minecraft version"), std::string::npos);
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
