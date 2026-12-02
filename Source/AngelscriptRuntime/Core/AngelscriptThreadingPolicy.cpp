#include "Core/AngelscriptThreadingPolicy.h"

#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace AngelscriptThreadingPolicy_Private
{
	static TAutoConsoleVariable<int32> CVarThreadingEnabled(
		TEXT("as.Threading.Enabled"),
		1,
		TEXT("Master switch for AngelScript multithreading and async hot reload. ")
		TEXT("Set to 0 (or pass -AngelscriptSingleThreaded on the command line) to force single-threaded synchronous mode across all stages."),
		ECVF_Default);

	static TAutoConsoleVariable<bool> CVarCompilerParallelPreprocess(
		TEXT("as.Compiler.ParallelPreprocess"),
		true,
		TEXT("If true (default) and as.Threading.Enabled != 0, preprocess independent script sources in parallel."),
		ECVF_Default);

	static TAutoConsoleVariable<int32> CVarCompilerWorkerCount(
		TEXT("as.Compiler.WorkerCount"),
		0,
		TEXT("Worker count for AngelScript Wave compilation and asCBuilder. ")
		TEXT("0 (default) selects an automatic core-based worker count; 1 forces single-threaded compilation."),
		ECVF_Default);

	static TAutoConsoleVariable<bool> CVarHotReloadAsync(
		TEXT("as.HotReload.Async"),
		true,
		TEXT("If true (default) and as.Threading.Enabled != 0, Editor HotReload compiles candidates on a background worker and commits on GameThread safe points."),
		ECVF_Default);
}

bool FAngelscriptThreadingPolicy::IsCommandLineSingleThreaded()
{
	return FCommandLine::IsInitialized()
		&& FParse::Param(FCommandLine::Get(), TEXT("AngelscriptSingleThreaded"));
}

int32 FAngelscriptThreadingPolicy::ResolveDefaultAutoWorkerCount()
{
	const int32 LogicalCores = FPlatformMisc::NumberOfCoresIncludingHyperthreads();
	return FMath::Clamp(LogicalCores / 2, 1, 8);
}

bool FAngelscriptThreadingPolicy::IsThreadingEnabled(const FAngelscriptThreadingOptions* Override)
{
	if (Override && Override->bEnableThreading.IsSet())
	{
		return Override->bEnableThreading.GetValue();
	}
	if (IsCommandLineSingleThreaded())
	{
		return false;
	}
	return AngelscriptThreadingPolicy_Private::CVarThreadingEnabled.GetValueOnAnyThread() != 0;
}

bool FAngelscriptThreadingPolicy::ShouldParallelBindPrepare(const FAngelscriptThreadingOptions* Override)
{
	if (!IsThreadingEnabled(Override))
	{
		return false;
	}
	if (Override && Override->bParallelBindPrepare.IsSet())
	{
		return Override->bParallelBindPrepare.GetValue();
	}
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Bind.ParallelPrepare")))
	{
		return CVar->GetBool();
	}
	return true;
}

int32 FAngelscriptThreadingPolicy::ResolveBindWriteWorkerCount(const FAngelscriptThreadingOptions* Override)
{
	if (!IsThreadingEnabled(Override))
	{
		return 1;
	}
	if (Override && Override->BindWriteWorkers.IsSet())
	{
		const int32 Requested = Override->BindWriteWorkers.GetValue();
		return Requested <= 0 ? ResolveDefaultAutoWorkerCount() : FMath::Max(1, Requested);
	}
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Bind.WriteWorkers")))
	{
		const int32 Requested = CVar->GetInt();
		return Requested == 0 ? ResolveDefaultAutoWorkerCount() : FMath::Max(1, Requested);
	}
	return 1;
}

bool FAngelscriptThreadingPolicy::ShouldParallelPreprocess(const FAngelscriptThreadingOptions* Override)
{
	if (!IsThreadingEnabled(Override))
	{
		return false;
	}
	if (Override && Override->bParallelPreprocess.IsSet())
	{
		return Override->bParallelPreprocess.GetValue();
	}
	return AngelscriptThreadingPolicy_Private::CVarCompilerParallelPreprocess.GetValueOnAnyThread();
}

int32 FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount(const FAngelscriptThreadingOptions* Override)
{
	if (!IsThreadingEnabled(Override))
	{
		return 1;
	}
	const int32 Requested = (Override && Override->CompilerWorkerCount.IsSet())
		? Override->CompilerWorkerCount.GetValue()
		: AngelscriptThreadingPolicy_Private::CVarCompilerWorkerCount.GetValueOnAnyThread();
	if (Requested <= 0)
	{
		return ResolveDefaultAutoWorkerCount();
	}
	return FMath::Max(1, Requested);
}

bool FAngelscriptThreadingPolicy::ShouldUseAsyncHotReload(const FAngelscriptThreadingOptions* Override)
{
	if (!IsThreadingEnabled(Override))
	{
		return false;
	}
	if (Override && Override->bAsyncHotReload.IsSet())
	{
		return Override->bAsyncHotReload.GetValue();
	}
	return AngelscriptThreadingPolicy_Private::CVarHotReloadAsync.GetValueOnAnyThread();
}
