#include "AngelscriptTestCommandlet.h"
#include "AngelscriptEngine.h"
#include "Testing/AngelscriptScriptTestHotReloadRunner.h"

int32 UAngelscriptTestCommandlet::Main(const FString& Params)
{
	if (!FAngelscriptEngine::Get().bDidInitialCompileSucceed)
	{
		return 1;
	}

	FAngelscriptScriptTestRunOptions Options;
	FString ReportPath;
	ParseScriptTestCommandletParams(Params, Options, ReportPath);

	FAngelscriptScriptTestRunSummary Summary;
	const bool bPassed = RunAngelscriptScriptTests(
		FAngelscriptEngine::Get(),
		Options,
		&Summary);

	if (!ReportPath.IsEmpty())
	{
		WriteScriptTestSummaryJson(Summary, ReportPath);
	}

	if (!bPassed)
	{
		return 2;
	}

#if WITH_EDITOR
	if (!Options.bListOnly
		&& FStructUtils::AttemptToFindUninitializedScriptStructMembers() != 0)
	{
		return 3;
	}
#endif

	return 0;
}
