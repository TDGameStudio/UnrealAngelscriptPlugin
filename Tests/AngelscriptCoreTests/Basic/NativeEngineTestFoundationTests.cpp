#include "TestHarness.h"

#include "NativeEngineTestSupport.h"

#ifndef WITH_ANGELSCRIPT_UNITTESTS
#error WITH_ANGELSCRIPT_UNITTESTS must be defined by AngelscriptRuntime.Build.cs.
#endif

#ifndef WITH_ANGELSCRIPT_TESTS
#error WITH_ANGELSCRIPT_TESTS must be defined by AngelscriptRuntime.Build.cs.
#endif

static_assert(WITH_ANGELSCRIPT_TESTS == 1, "Replacement NativeEngine tests require the replacement test gate.");
static_assert(WITH_ANGELSCRIPT_UNITTESTS == 0, "Replacement NativeEngine tests must not enable the legacy test gate.");

TEST_CASE("AngelscriptCore.Basic.Foundation.ReplacementGateEnabledAndLegacyDisabled", "[Basic][Foundation]")
{
	CHECK(WITH_ANGELSCRIPT_TESTS == 1);
	CHECK(WITH_ANGELSCRIPT_UNITTESTS == 0);
}

TEST_CASE("AngelscriptCore.Basic.Foundation.SourceInputOwnsUtf8Bytes", "[Basic][Foundation]")
{
	FString MutableSource = TEXT("class C {}");
	const AngelscriptNativeEngineTest::FSourceInput Input =
		AngelscriptNativeEngineTest::FSourceInput::FromText(TEXT("/Game/Foundation.as"), MutableSource);
	MutableSource[0] = TEXT('X');

	const ANSICHAR Expected[] = "class C {}";
	const TConstArrayView<uint8> Bytes = Input.GetUtf8Bytes();
	CHECK(Input.GetLogicalPath() == FString(TEXT("/Game/Foundation.as")));
	REQUIRE(Bytes.Num() == static_cast<int32>(sizeof(Expected) - 1));
	CHECK(FMemory::Memcmp(Bytes.GetData(), Expected, Bytes.Num()) == 0);
}

TEST_CASE("AngelscriptCore.Basic.Foundation.DiagnosticCapturePreservesOrderAndResets", "[Basic][Foundation]")
{
	AngelscriptNativeEngineTest::FDiagnosticCapture Capture;
	Capture.Add(AngelscriptNativeEngineTest::EDiagnosticSeverity::Warning, 7, TEXT("first"));
	Capture.Add(AngelscriptNativeEngineTest::EDiagnosticSeverity::Error, 19, TEXT("second"));

	const TConstArrayView<AngelscriptNativeEngineTest::FDiagnosticObservation> Observations =
		Capture.GetObservations();
	REQUIRE(Observations.Num() == 2);
	CHECK(Observations[0].Severity == AngelscriptNativeEngineTest::EDiagnosticSeverity::Warning);
	CHECK(Observations[0].ByteOffset == 7);
	CHECK(Observations[0].Message == FString(TEXT("first")));
	CHECK(Observations[1].Severity == AngelscriptNativeEngineTest::EDiagnosticSeverity::Error);
	CHECK(Observations[1].ByteOffset == 19);
	CHECK(Observations[1].Message == FString(TEXT("second")));

	Capture.Reset();
	CHECK(Capture.GetObservations().Num() == 0);
}
