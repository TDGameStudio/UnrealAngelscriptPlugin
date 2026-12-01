/*
   Clang `-verify` style diagnostic test suites covering Preprocessor, Parser, Sema,
   Typo Correction, AI Static Checks, Error Recovery, and Diagnostic Policies.
*/

#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "as_builder.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_verify_diagnostic_consumer.h"
#include "frontend/Sema/as_ast_checks.h"

#include "HAL/PlatformTime.h"

namespace ClangVerifySuitePrivate
{
	struct FVerifyRunResult
	{
		TSharedPtr<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Diagnostics;
		FString ClangRendered;
		FString VerifyError;
		bool bVerifyPassed = false;
	};

	static FVerifyRunResult CompileAndVerify(
		const TCHAR* Filename,
		const FString& Source,
		bool bRunStaticChecks = false,
		const AS_NAMESPACE_QUALIFIER asSDiagnosticOptions* CustomDiagOptions = nullptr)
	{
		FVerifyRunResult Out;
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = Filename;
		Options.PreprocessorFlags.Add(TEXT("EDITOR"));
		Options.PreprocessorFlags.Add(TEXT("TEST"));
		if (CustomDiagOptions != nullptr)
		{
			Options.Diagnostics = *CustomDiagOptions;
		}

		AS_NAMESPACE_QUALIFIER asCBuilder Builder(
			AngelscriptNativeEngineTest::MakeSourceList(Filename, Source),
			Options);
		Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed);

		if (bRunStaticChecks && Builder.GetCompilationSession() != nullptr)
		{
			AS_NAMESPACE_QUALIFIER asCASTCheckRunner Runner;
			Runner.AddDefaultAICodeChecks();
			Runner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
		}

		Out.Diagnostics = Builder.CaptureDiagnosticResult();
		const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
		AS_NAMESPACE_QUALIFIER asSDiagnosticRenderOptions RenderOptions;
		RenderOptions.bShowAdvice = true;
		Out.ClangRendered = Renderer.FormatAllClang(*Out.Diagnostics, RenderOptions);

		AS_NAMESPACE_QUALIFIER asCVerifyDiagnosticConsumer Verifier;
		Verifier.HandleDiagnosticResult(*Out.Diagnostics);
		Out.bVerifyPassed = Verifier.Passed();
		Out.VerifyError = Verifier.FormatReport();
		return Out;
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.CleanScriptNoDiagnostics", "[Diagnostics][ClangVerify]")
{
	const FString Source = TEXT(
		"// expected-no-diagnostics\n"
		"enum EState { Idle, Running }\n"
		"int Step(EState S)\n"
		"{\n"
		"    switch (S)\n"
		"    {\n"
		"    case EState::Idle: return 0;\n"
		"    case EState::Running: return 1;\n"
		"    }\n"
		"    return -1;\n"
		"}\n");

	const ClangVerifySuitePrivate::FVerifyRunResult Result =
		ClangVerifySuitePrivate::CompileAndVerify(TEXT("Clean.as"), Source, true);
	INFO(TCHAR_TO_UTF8(*Result.VerifyError));
	INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
	CHECK(Result.bVerifyPassed);
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.PreprocessorRestrictions", "[Diagnostics][ClangVerify]")
{
	{
		const FString Source = TEXT(
			"#restrict invalid_op allow Foo\n"
			"int A = 1;\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("RestrictOp.as"), Source);
		CHECK(Result.ClangRendered.Contains(TEXT("AS2010")));
		CHECK(Result.ClangRendered.Contains(TEXT("help:")));
	}
	{
		const FString Source = TEXT(
			"#restrict usage bogus_policy Foo\n"
			"int A = 1;\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("RestrictPolicy.as"), Source);
		CHECK(Result.ClangRendered.Contains(TEXT("AS2011")));
	}
	{
		const FString Source = TEXT(
			"#restrict usage allow\n"
			"int A = 1;\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("RestrictMissing.as"), Source);
		CHECK(Result.ClangRendered.Contains(TEXT("AS2012")));
	}
	{
		const FString Source = TEXT(
			"#restrict usage allow Foo Bar\n"
			"int A = 1;\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("RestrictExtra.as"), Source);
		CHECK(Result.ClangRendered.Contains(TEXT("AS2013")));
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.SemaWarningsAndTypoCorrection", "[Diagnostics][ClangVerify]")
{
	// AS4206 SwitchMissingEnumCases
	{
		const FString Source = TEXT(
			"enum EColor { Red, Green, Blue }\n"
			"int Pick(EColor C)\n"
			"{\n"
			"    switch (C) // expected-warning[AS4206] {{Switch is missing cases}}\n"
			"    {\n"
			"    case EColor::Red: return 1;\n"
			"    }\n"
			"    return 0;\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("SwitchEnumWarn.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
		CHECK(Result.bVerifyPassed);
		CHECK(Result.ClangRendered.Contains(TEXT("help:")));
	}

	// AS4207 UninitializedLocalVariable
	{
		const FString Source = TEXT(
			"int ReadUninit(bool bFlag)\n"
			"{\n"
			"    int Value;\n"
			"    if (bFlag) { Value = 10; }\n"
			"    return Value; // expected-warning[AS4207] {{may not be initialized}}\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("UninitWarn.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
		CHECK(Result.bVerifyPassed);
	}

	// Enhanced DidYouMean (AS6002): 2-edit typo + cascade suppression (no bogus AS4421!)
	{
		const FString Source = TEXT(
			"int Damage()\n"
			"{\n"
			"    int PlayerHealth = 100; // expected-note[AS6002] {{did you mean 'PlayerHealth'?}}\n"
			"    return PlyerHelth; // expected-error[AS4003] {{unresolved reference 'PlyerHelth'}}\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("TypoTwoEdit.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
		CHECK(Result.bVerifyPassed);
	}

	// Enhanced DidYouMean (AS6002): mixed-case + 1-char typo
	{
		const FString Source = TEXT(
			"int Heal()\n"
			"{\n"
			"    int PlayerHealth = 100; // expected-note[AS6002] {{did you mean 'PlayerHealth'?}}\n"
			"    return playerhealt; // expected-error[AS4003] {{unresolved reference 'playerhealt'}}\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("TypoCaseAndEdit.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
		CHECK(Result.bVerifyPassed);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.SemaInheritanceOverrideAndSwitch", "[Diagnostics][ClangVerify]")
{
	// AS4408 DuplicateBaseType
	{
		const FString Source = TEXT(
			"interface IFoo {}\n"
			"class CBar : IFoo, IFoo {} // expected-error[AS4408] {{duplicate base type}}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("DupBase.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		CHECK(Result.bVerifyPassed);
	}

	// AS4410 MultipleObjectBases
	{
		const FString Source = TEXT(
			"class A {}\n"
			"class B {}\n"
			"class C : A, B {} // expected-error[AS4410] {{multiple object bases}}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("MultiBase.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		CHECK(Result.bVerifyPassed);
	}

	// AS4411 InterfaceRequiresInterfaceBase
	{
		const FString Source = TEXT(
			"class A {}\n"
			"interface IB : A {} // expected-error[AS4411] {{interface requires an interface base}}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("IfaceBase.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		CHECK(Result.bVerifyPassed);
	}

	// AS4413 OverrideReturnMismatch
	{
		const FString Source = TEXT(
			"class Base { int Get() { return 1; } }\n"
			"class Derived : Base { float Get() override { return 1.0f; } } // expected-error[AS4413] {{override return type does not match}}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("OverrideRet.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		CHECK(Result.bVerifyPassed);
	}

	// AS4414 MethodDoesNotOverride
	{
		const FString Source = TEXT(
			"class Base { int Get() { return 1; } }\n"
			"class Derived : Base { int Missing() override { return 1; } } // expected-error[AS4414] {{method does not override}}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("NoOverride.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		CHECK(Result.bVerifyPassed);
	}

	// AS4433 IncrementRequiresModifiable
	{
		const FString Source = TEXT(
			"void BadInc()\n"
			"{\n"
			"    const int X = 1;\n"
			"    ++X; // expected-error[AS4433] {{increment requires a modifiable lvalue}}\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("BadInc.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		CHECK(Result.bVerifyPassed);
	}

	// AS4436 / AS4437 / AS4438 DuplicateDefault & Fallthrough errors
	{
		const FString Source = TEXT(
			"int BadSwitch(int X)\n"
			"{\n"
			"    switch (X)\n"
			"    {\n"
			"    case 1:\n"
			"        fallthrough; // expected-error[AS4437] {{fallthrough must terminate the case}}\n"
			"        X = 2;\n"
			"        break;\n"
			"    default:\n"
			"        break;\n"
			"    default: // expected-error[AS4436] {{duplicate default clause}}\n"
			"        fallthrough; // expected-error[AS4438] {{fallthrough from the last case}}\n"
			"    }\n"
			"    return X;\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("SwitchSema.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		CHECK(Result.bVerifyPassed);
	}

	// AS4440 ForeachRangeNotIterable
	{
		const FString Source = TEXT(
			"void BadLoop()\n"
			"{\n"
			"    int NotArray = 42;\n"
			"    foreach (int V : NotArray) {} // expected-error[AS4440] {{foreach range is not iterable}}\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("ForeachBad.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
		CHECK(Result.bVerifyPassed);
	}

	// AS4405 EnumConstantDependencyCycle
	{
		const FString Source = TEXT(
			"enum EBad\n"
			"{\n"
			"    A = B, // expected-error[AS4405] {{enumerator depends on an unresolved or cyclic value}}\n"
			"    B = A, // expected-error[AS4405] {{enumerator depends on an unresolved or cyclic value}}\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("EnumCycle.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		CHECK(Result.bVerifyPassed);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.StaticChecksComplete", "[Diagnostics][ClangVerify][StaticCheck]")
{
	// AS8004 UncheckedCastDereference + AS8002 EmptyForBody
	{
		const FString Source = TEXT(
			"class Base {}\n"
			"class Derived : Base { int Score = 0; }\n"
			"int ReadUnsafe(Base@ Obj)\n"
			"{\n"
			"    for (int I = 0; I < 3; ++I); // expected-warning[AS8002] {{empty 'for' statement body}}\n"
			"    return Cast<Derived@>(Obj).Score; // expected-warning[AS8004] {{result of 'Cast<Derived>' may be null}}\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("UncheckedCast.as"), Source, true);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
		CHECK(Result.bVerifyPassed);
		CHECK(Result.ClangRendered.Contains(TEXT("help:")));
	}

	// Safe Cast produces zero AS8004 warnings
	{
		const FString Source = TEXT(
			"// expected-no-diagnostics\n"
			"class Base {}\n"
			"class Derived : Base { int Score = 0; }\n"
			"int ReadSafe(Base@ Obj)\n"
			"{\n"
			"    Derived@ D = Cast<Derived@>(Obj);\n"
			"    if (D != nullptr)\n"
			"    {\n"
			"        return D.Score;\n"
			"    }\n"
			"    return 0;\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("SafeCast.as"), Source, true);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
		CHECK(Result.bVerifyPassed);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.EngineMechanicsRecoveryLimitAndPolicies", "[Diagnostics][ClangVerify]")
{
	// Error recovery keeps checking subsequent functions without cascading AS4421
	{
		const FString Source = TEXT(
			"void BrokenFunc()\n"
			"{\n"
			"    int X = 1 // expected-error[AS3221] {{expected ';' after local declaration}}\n"
			"}\n"
			"int SecondFunc()\n"
			"{\n"
			"    return UnknownSym; // expected-error[AS4003] {{unresolved reference 'UnknownSym'}}\n"
			"}\n");
		const ClangVerifySuitePrivate::FVerifyRunResult Result =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("Recovery.as"), Source);
		INFO(TCHAR_TO_UTF8(*Result.VerifyError));
		INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
		CHECK(Result.bVerifyPassed);
	}

	// Warning policy suppression (-Wno-unused) and promotion (-Werror)
	{
		const FString Source = TEXT(
			"int ReadUninit(bool bFlag)\n"
			"{\n"
			"    int Value;\n"
			"    if (bFlag) { Value = 10; }\n"
			"    return Value;\n"
			"}\n");

		AS_NAMESPACE_QUALIFIER asSDiagnosticOptions SuppressOpts;
		SuppressOpts.PerWarningGroupPolicy.Add(
			AS_NAMESPACE_QUALIFIER asEDiagnosticWarningGroup::Unused,
			AS_NAMESPACE_QUALIFIER asEDiagnosticPolicy::Ignored);
		const ClangVerifySuitePrivate::FVerifyRunResult Suppressed =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("PolicySuppress.as"), Source, false, &SuppressOpts);
		CHECK(Suppressed.Diagnostics->GetVisibleGroups().IsEmpty());

		AS_NAMESPACE_QUALIFIER asSDiagnosticOptions WErrorOpts;
		WErrorOpts.bWarningsAsErrors = true;
		const ClangVerifySuitePrivate::FVerifyRunResult Promoted =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("PolicyWerror.as"), Source, false, &WErrorOpts);
		REQUIRE(Promoted.Diagnostics->GetVisibleGroups().Num() == 1);
		CHECK(Promoted.Diagnostics->GetVisibleGroups()[0].Primary.Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error);
	}

	// Error report limit caps emitted diagnostics
	{
		const FString Source = TEXT(
			"int ManyErrors()\n"
			"{\n"
			"    int A = Missing1;\n"
			"    int B = Missing2;\n"
			"    int C = Missing3;\n"
			"    int D = Missing4;\n"
			"    return A + B + C + D;\n"
			"}\n");
		AS_NAMESPACE_QUALIFIER asSDiagnosticOptions LimitOpts;
		LimitOpts.ErrorReportLimit = 2;
		const ClangVerifySuitePrivate::FVerifyRunResult Limited =
			ClangVerifySuitePrivate::CompileAndVerify(TEXT("Limit.as"), Source, false, &LimitOpts);
		CHECK(Limited.Diagnostics->GetVisibleGroups().Num() <= 2);
		CHECK(Limited.Diagnostics->IsTruncated());
	}

	// Expanded diagnostic advice coverage across catalog
	{
		const TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticCatalogDescriptor> Catalog =
			AS_NAMESPACE_QUALIFIER asGetDiagnosticCatalog();
		int32 AdviceCount = 0;
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticCatalogDescriptor& Entry : Catalog)
		{
			if (const TCHAR* Advice = AS_NAMESPACE_QUALIFIER asFindDiagnosticAdvice(Entry.ID))
			{
				if (Advice[0] != TEXT('\0'))
				{
					++AdviceCount;
				}
			}
		}
		CHECK(AdviceCount >= 150);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.CascadeSuppressionSingleRootCause", "[Diagnostics][ClangVerify]")
{
	const FString Source = TEXT(
		"int CheckCascades()\n"
		"{\n"
		"    int A = UnknownA; // expected-error[AS4003] {{unresolved reference 'UnknownA'}}\n"
		"    if (UnknownB) {} // expected-error[AS4003] {{unresolved reference 'UnknownB'}}\n"
		"    int C = UnknownC + 1; // expected-error[AS4003] {{unresolved reference 'UnknownC'}}\n"
		"    return UnknownD; // expected-error[AS4003] {{unresolved reference 'UnknownD'}}\n"
		"}\n");

	const ClangVerifySuitePrivate::FVerifyRunResult Result =
		ClangVerifySuitePrivate::CompileAndVerify(TEXT("CascadeClean.as"), Source);
	INFO(TCHAR_TO_UTF8(*Result.VerifyError));
	INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
	CHECK(Result.bVerifyPassed);
	CHECK(Result.Diagnostics->GetVisibleGroups().Num() == 4);
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.StaticChecks4201To4205", "[Diagnostics][ClangVerify][StaticCheck]")
{
	const FString Source = TEXT(
		"class AHelper\n"
		"{\n"
		"    UFUNCTION(meta = (DeprecatedFunction))\n"
		"    void OldApi() {}\n"
		"    UFUNCTION(BlueprintPure)\n"
		"    int ComputeScore() const { return 42; }\n"
		"    int Run(int Mode)\n"
		"    {\n"
		"        int UnusedLocal = 7; // expected-warning[AS4201] {{unused name 'UnusedLocal'}}\n"
		"        int _IntentionalIgnore = 0;\n"
		"        OldApi(); // expected-warning[AS4204] {{deprecated function call}}\n"
		"        ComputeScore(); // expected-warning[AS4205] {{nodiscard call result unused}}\n"
		"        int UsedScore = ComputeScore();\n"
		"        switch (Mode)\n"
		"        {\n"
		"        case 1:\n"
		"            UsedScore += 1; // expected-warning[AS4203] {{implicit case fallthrough}}\n"
		"        case 2:\n"
		"            UsedScore += 2;\n"
		"            break;\n"
		"        default:\n"
		"            break;\n"
		"        }\n"
		"        return UsedScore;\n"
		"    }\n"
		"}\n");

	const ClangVerifySuitePrivate::FVerifyRunResult Result =
		ClangVerifySuitePrivate::CompileAndVerify(TEXT("StaticChecks420x.as"), Source, true);
	INFO(TCHAR_TO_UTF8(*Result.VerifyError));
	INFO(TCHAR_TO_UTF8(*Result.ClangRendered));
	CHECK(Result.bVerifyPassed);
}

TEST_CASE("AngelscriptCore.Diagnostics.ClangVerify.CompilePerformanceOverheadGuard", "[Diagnostics][ClangVerify][Perf]")
{
	// Generate a realistic ~1,200-line multi-class AngelScript module.
	FString LargeSource;
	LargeSource.Reserve(48 * 1024);
	LargeSource += TEXT("enum EUnitState { Idle, Moving, Attacking, Dead }\n");
	for (int32 ClassIdx = 0; ClassIdx < 40; ++ClassIdx)
	{
		LargeSource += FString::Printf(TEXT(
			"class AUnit_%d\n"
			"{\n"
			"    int Health = 100;\n"
			"    float Speed = 300.0f;\n"
			"    EUnitState State = EUnitState::Idle;\n"
			"    int ComputeDamage(int Base, int Bonus)\n"
			"    {\n"
			"        int Total = Base + Bonus;\n"
			"        for (int I = 0; I < 4; ++I) { Total += I; }\n"
			"        switch (State)\n"
			"        {\n"
			"        case EUnitState::Idle: return Total;\n"
			"        case EUnitState::Moving: return Total + 1;\n"
			"        case EUnitState::Attacking: return Total + 2;\n"
			"        case EUnitState::Dead: return 0;\n"
			"        }\n"
			"        return Total;\n"
			"    }\n"
			"    bool IsAlive() const { return Health > 0; }\n"
			"    void ApplyDelta(int Delta)\n"
			"    {\n"
			"        if (IsAlive()) { Health -= Delta; }\n"
			"    }\n"
			"}\n"), ClassIdx);
	}

	constexpr int32 Iterations = 5;
	double CompileSecondsTotal = 0.0;
	double CheckSecondsTotal = 0.0;

	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = TEXT("PerfBench.as");
		auto Inputs = AngelscriptNativeEngineTest::MakeSourceList(TEXT("PerfBench.as"), LargeSource);

		const double T0 = FPlatformTime::Seconds();
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(MoveTemp(Inputs), Options);
		Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed);
		const double T1 = FPlatformTime::Seconds();

		AS_NAMESPACE_QUALIFIER asCASTCheckRunner Runner;
		Runner.AddDefaultAICodeChecks();
		Runner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
		const double T2 = FPlatformTime::Seconds();

		CompileSecondsTotal += (T1 - T0);
		CheckSecondsTotal += (T2 - T1);

		const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Res =
			Builder.CaptureDiagnosticResult();
		REQUIRE(Res->GetVisibleGroups().IsEmpty());
	}

	const double MeanCompileMs = (CompileSecondsTotal / Iterations) * 1000.0;
	const double MeanCheckMs = (CheckSecondsTotal / Iterations) * 1000.0;
	const double RatioPct = MeanCompileMs > 0.0 ? (MeanCheckMs / MeanCompileMs) * 100.0 : 0.0;

	INFO("LargeModule (~1,080 lines) MeanCompileMs=" << MeanCompileMs
		<< " ms, MeanAll10StaticChecksMs=" << MeanCheckMs
		<< " ms (" << RatioPct << "% of compile)");

	// All 10 O(N) static checks combined must stay fast and lightweight (< 30% of compile time and < 50 ms).
	CHECK(MeanCheckMs < 50.0);
	CHECK(RatioPct < 30.0);
}
