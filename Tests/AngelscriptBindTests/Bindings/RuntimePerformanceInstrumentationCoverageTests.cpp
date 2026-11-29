#include "Core/AngelscriptPerformanceStats.h"

#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_ANGELSCRIPT_TESTS
namespace PerformanceInstrumentationCoveragePrivate
{
	static bool LoadPerformanceRuntimeSource(const TCHAR* RelativePath, FString& OutSource)
	{
		return FFileHelper::LoadFileToString(
			OutSource,
			*FPaths::Combine(
				FPaths::ProjectPluginsDir(),
				TEXT("Angelscript/Source/AngelscriptRuntime"),
				RelativePath));
	}

	static bool ExtractSourceRange(
		const FString& Source,
		const TCHAR* StartMarker,
		const TCHAR* EndMarker,
		FString& OutRange)
	{
		const int32 StartIndex = Source.Find(StartMarker);
		if (StartIndex == INDEX_NONE)
		{
			return false;
		}

		const int32 EndIndex = Source.Find(
			EndMarker,
			ESearchCase::CaseSensitive,
			ESearchDir::FromStart,
			StartIndex);
		if (EndIndex == INDEX_NONE || EndIndex <= StartIndex)
		{
			return false;
		}

		OutRange = Source.Mid(StartIndex, EndIndex - StartIndex);
		return true;
	}
struct FBindFixture_RuntimePerformanceInstrumentationCoverageTests_PerformanceInstrumentationCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PerformanceInstrumentationCoverage = FBindFixture_RuntimePerformanceInstrumentationCoverageTests_PerformanceInstrumentationCoverage_0;

public:
	void InstrumentationScopeCatalog()
	{
		const TArray<FName> ScopeNames = FAngelscriptPerformanceStats::GetKnownScopeNamesForTesting();
		const TSet<FName> UniqueScopeNames(ScopeNames);
		ASSERT_THAT(AreEqual(
			UniqueScopeNames.Num(),
			ScopeNames.Num(),
			TEXT("Performance instrumentation scope catalog should not contain duplicates")));

		const FName ExpectedScopes[] = {
			TEXT("Angelscript.Startup.BindDatabase"),
			TEXT("Angelscript.Startup.BindScriptTypes"),
			TEXT("Angelscript.Binds.ExecuteCallbacks"),
			TEXT("Angelscript.Compile.Initial"),
			TEXT("Angelscript.Compile.Modules"),
			TEXT("Angelscript.Reload.HotReload"),
			TEXT("Angelscript.ClassGenerator.Setup"),
			TEXT("Angelscript.ClassGenerator.Reload"),
			TEXT("Angelscript.RuntimeCall.BPVM.JIT"),
			TEXT("Angelscript.RuntimeCall.Parms.Context"),
			TEXT("Angelscript.StaticJIT.PrecompiledData"),
			TEXT("Angelscript.DebugServer.Tick"),
			TEXT("Angelscript.Dump.All"),
			TEXT("Angelscript.Commandlet.BlueprintImpact")
		};

		for (const FName& ExpectedScope : ExpectedScopes)
		{
			const bool bContainsScope = UniqueScopeNames.Contains(ExpectedScope);
			ASSERT_THAT(IsTrue(
				bContainsScope,
				*FString::Printf(TEXT("Performance instrumentation should register scope %s"), *ExpectedScope.ToString())));
		}

		const FName RemovedOrForbiddenBindingScopes[] = {
			TEXT("Angelscript.Binds.CallBinds"),
			TEXT("Angelscript.Binds.BuildBindings"),
			TEXT("Angelscript.Binds.ApplyBindings"),
			TEXT("Angelscript.RuntimeCall.BindDispatch"),
			TEXT("Angelscript.RuntimeCall.BindingTrace"),
		};
		for (const FName& ForbiddenScope : RemovedOrForbiddenBindingScopes)
		{
			ASSERT_THAT(IsFalse(
				UniqueScopeNames.Contains(ForbiddenScope),
				*FString::Printf(
					TEXT("Performance instrumentation should not retain or introduce scope %s"),
					*ForbiddenScope.ToString())));
		}
	}

};

TEST_CASE("AngelscriptBind.Bindings.PerformanceInstrumentationCoverage.InstrumentationScopeCatalog", "[Bindings][PerformanceInstrumentationCoverage]")
{
	FBindFixture_RuntimePerformanceInstrumentationCoverageTests_PerformanceInstrumentationCoverage_0 FixtureInstance;
	FixtureInstance.InstrumentationScopeCatalog();
}

}
#endif
