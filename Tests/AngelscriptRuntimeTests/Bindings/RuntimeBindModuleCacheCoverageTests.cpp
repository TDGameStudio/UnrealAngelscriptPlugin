#include "Core/AngelscriptBinds.h"

#include "BindTestHarness.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeBindModuleCacheCoverageTests_BindModuleCacheCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
static FString MakeBindModuleCacheAutomationDirectory()
{
	return FPaths::Combine(
		FPaths::ProjectSavedDir(),
		TEXT("AgentTemp"),
		TEXT("ue-integration"),
		TEXT("bind-module-list"),
		FGuid::NewGuid().ToString(EGuidFormats::Digits));
}

static TArray<FString> MakeExpectedBindModules()
{
	return {
		TEXT("ASRuntimeBind_Alpha"),
		TEXT("ASEditorBind_Beta"),
		TEXT("ASRuntimeBind_Gamma"),
	};
}

static bool ExpectBindModuleSequence(
	FAutomationTestBase& Test,
	const TCHAR* Context,
	const TArray<FString>& Actual,
	const TArray<FString>& Expected)
{
	FNoDiscardAsserter LocalAssert(Test);
	bool bOk = true;
	bOk &= LocalAssert.AreEqual(
		Expected.Num(),
		Actual.Num(),
		*FString::Printf(TEXT("%s should preserve the bind module count"), Context));

	for (int32 Index = 0; Index < FMath::Min(Actual.Num(), Expected.Num()); ++Index)
	{
		bOk &= LocalAssert.AreEqual(
			Expected[Index],
			Actual[Index],
			*FString::Printf(TEXT("%s should preserve the bind module at index %d"), Context, Index));
	}

	return bOk;
}

public:
	void RoundTripsOrderAndClearsOnMissingFile()
	{
const TArray<FString> ExpectedBindModules = MakeExpectedBindModules();
		const FString CacheDirectory = MakeBindModuleCacheAutomationDirectory();
		const FString CachePath = FPaths::Combine(CacheDirectory, TEXT("BindModules.Cache"));
		const FString MissingCachePath = FPaths::Combine(CacheDirectory, TEXT("MissingBindModules.Cache"));

		IFileManager::Get().MakeDirectory(*CacheDirectory, true);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*CacheDirectory, false, true);
		};

		TArray<FString> BindModuleNames = ExpectedBindModules;
		FAngelscriptBinds::SaveBindModules(CachePath, BindModuleNames);

		if (!this->Assert.IsTrue(
				IFileManager::Get().FileExists(*CachePath),
				TEXT("BindModuleCache should write BindModules.Cache to the automation directory")))
		{
			return;
		}

		TArray<FString> SavedLines;
		if (!this->Assert.IsTrue(
				FFileHelper::LoadFileToStringArray(SavedLines, *CachePath),
				TEXT("BindModuleCache should persist BindModules.Cache as readable string lines")))
		{
			return;
		}

		if (!ExpectBindModuleSequence(
				*TestRunner,
				TEXT("BindModuleCache save path"),
				SavedLines,
				ExpectedBindModules))
		{
			return;
		}

		BindModuleNames.Reset();
		if (!this->Assert.AreEqual(
				0,
				BindModuleNames.Num(),
				TEXT("BindModuleCache reset should clear the in-memory bind module list before reload")))
		{
			return;
		}

		FAngelscriptBinds::LoadBindModules(CachePath, BindModuleNames);
		if (!ExpectBindModuleSequence(
				*TestRunner,
				TEXT("BindModuleCache round-trip"),
				BindModuleNames,
				ExpectedBindModules))
		{
			return;
		}

		BindModuleNames = {
			TEXT("ASRuntimeBind_Stale"),
			TEXT("ASEditorBind_Stale"),
		};

		if (!this->Assert.IsFalse(
				IFileManager::Get().FileExists(*MissingCachePath),
				TEXT("BindModuleCache missing-file coverage should use a path that does not exist")))
		{
			return;
		}

		FAngelscriptBinds::LoadBindModules(MissingCachePath, BindModuleNames);
		ASSERT_THAT(AreEqual(
			0,
			BindModuleNames.Num(),
			TEXT("BindModuleCache missing-file load should clear stale in-memory bind module names")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.BindModuleCacheCoverage.RoundTripsOrderAndClearsOnMissingFile", "[Bindings][BindModuleCacheCoverage]")
{
	FBindFixture_RuntimeBindModuleCacheCoverageTests_BindModuleCacheCoverage_0 FixtureInstance;
	FixtureInstance.RoundTripsOrderAndClearsOnMissingFile();
}

#endif
