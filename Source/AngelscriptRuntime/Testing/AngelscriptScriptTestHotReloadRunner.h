#pragma once

#include "CoreMinimal.h"
#include "Testing/AngelscriptScriptTestRegistry.h"

struct FAngelscriptEngine;
class FAngelscriptScriptTestExecutionContext;
class FAutomationTestBase;
struct FAngelscriptModuleDesc;
class UAngelscriptTestSuite;

struct ANGELSCRIPTRUNTIME_API FAngelscriptScriptTestRunOptions
{
	FString Filter;
	bool bListOnly = false;
	bool bStopOnFirstFailure = false;
	bool bRequireCommandletContext = true;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptScriptTestCaseResult
{
	FString FullName;
	FString DisplayName;
	FString ModuleName;
	FString SuiteName;
	FString MethodName;
	FString SourceFile;
	int32 SourceLine = 0;
	bool bPassed = false;
	bool bSkipped = false;
	double DurationMs = 0.0;
	TArray<FString> Errors;
	TArray<FString> Warnings;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptScriptTestRunSummary
{
	int32 Selected = 0;
	int32 Executed = 0;
	int32 Passed = 0;
	int32 Failed = 0;
	int32 Skipped = 0;
	double TotalDurationMs = 0.0;
	bool bListOnly = false;
	TArray<FAngelscriptScriptTestCaseResult> Cases;

	bool IsSuccessful() const
	{
		if (bListOnly)
		{
			return Failed == 0;
		}
		return Selected > 0
			&& Executed == Selected
			&& Passed + Failed == Executed
			&& Failed == 0;
	}
};

/** Match a script test descriptor against an optional wildcard/substring filter. */
ANGELSCRIPTRUNTIME_API bool MatchesScriptTestFilter(
	const FAngelscriptScriptTestDescriptor& Descriptor,
	const FString& Filter);

/** Serialize a script test run summary to JSON (compatible with spec-workflow json proof format). */
ANGELSCRIPTRUNTIME_API FString FormatScriptTestSummaryJson(
	const FAngelscriptScriptTestRunSummary& Summary);

/** Write a script test run summary JSON report to disk. */
ANGELSCRIPTRUNTIME_API bool WriteScriptTestSummaryJson(
	const FAngelscriptScriptTestRunSummary& Summary,
	const FString& ReportPath);

/** Parse -Filter=, -List, -StopOnFirstFailure, and -Report= from commandlet parameters. */
ANGELSCRIPTRUNTIME_API void ParseScriptTestCommandletParams(
	const FString& Params,
	FAngelscriptScriptTestRunOptions& OutOptions,
	FString& OutReportPath);

/** Rebuild the script test registry for an initialized engine (honoring UAngelscriptTestSettings). */
ANGELSCRIPTRUNTIME_API FAngelscriptScriptTestRegistryBuildResult DiscoverAngelscriptScriptTests(
	FAngelscriptEngine& Engine);

/** Run the current reflected registry synchronously in a commandlet or headless runner. */
ANGELSCRIPTRUNTIME_API bool RunAngelscriptScriptTests(
	FAngelscriptEngine& Engine);

/** Run the current reflected registry synchronously with explicit options and structured summary. */
ANGELSCRIPTRUNTIME_API bool RunAngelscriptScriptTests(
	FAngelscriptEngine& Engine,
	const FAngelscriptScriptTestRunOptions& Options,
	FAngelscriptScriptTestRunSummary* OutSummary = nullptr);

/**
 * Asynchronous automatic-test scheduler used after a successful script hot
 * reload. Pending work contains stable IDs only; suite objects, commands and
 * Worlds remain owned by the active leaf and are never migrated to a newer
 * generation.
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptScriptTestHotReloadRunner
{
public:
	FAngelscriptScriptTestHotReloadRunner();
	~FAngelscriptScriptTestHotReloadRunner();

	void PrepareTests(
		const TArray<TSharedRef<FAngelscriptModuleDesc>>&
			CompiledModules);
	void CancelModulesBeforeReload(
		const TSet<FString>& ModuleNames);
	bool RunTests(FAngelscriptEngine* Engine);
	bool RunCurrentRegistrySynchronously(
		FAngelscriptEngine& Engine,
		FAngelscriptScriptTestRunSummary* OutSummary = nullptr);
	bool RunCurrentRegistrySynchronously(
		FAngelscriptEngine& Engine,
		const FAngelscriptScriptTestRunOptions& Options,
		FAngelscriptScriptTestRunSummary* OutSummary = nullptr);
	bool ShouldRunTestsOnHotReload() const;

	bool HasWork() const
	{
		return bRunInProgress
			|| ActiveContext.IsValid()
			|| !PendingTests.IsEmpty();
	}

#if WITH_DEV_AUTOMATION_TESTS
	int32 GetPendingCountForTesting() const
	{
		return PendingTests.Num();
	}

	bool HasSuiteSessionForTesting() const
	{
		return SuiteSession.IsValid();
	}

	void SetSuiteSessionClosedObserverForTesting(
		TFunction<void(bool)> Observer)
	{
		SuiteSessionClosedObserverForTesting = MoveTemp(Observer);
	}
#endif

private:
	struct FSuiteSession;

	void CancelOlderWork();
	void CompleteActive();
	bool CompletePreparedRun();
	bool EnsureSuiteSession(
		const FAngelscriptScriptTestId& Id,
		uint64 Generation,
		FAutomationTestBase& Result);
	void CloseSuiteSession();

	TArray<FAngelscriptScriptTestId> PendingTests;
	TSharedPtr<FAngelscriptScriptTestExecutionContext>
		ActiveContext;
	TUniquePtr<FAutomationTestBase> ActiveResult;
	TUniquePtr<FSuiteSession> SuiteSession;
	uint64 PreparedGeneration = 0;
	int32 CompletedSinceGarbageCollection = 0;
	bool bAllPassed = true;
	bool bRunInProgress = false;
#if WITH_DEV_AUTOMATION_TESTS
	TFunction<void(bool)> SuiteSessionClosedObserverForTesting;
#endif
};
