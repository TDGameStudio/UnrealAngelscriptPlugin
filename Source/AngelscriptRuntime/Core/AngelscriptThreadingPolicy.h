#pragma once

#include "CoreMinimal.h"
#include "Misc/Optional.h"

/**
 * Per-call threading overrides used by isolated tests and performance benchmarks
 * without mutating process-wide console variables.
 */
struct ANGELSCRIPTRUNTIME_API FAngelscriptThreadingOptions
{
	TOptional<bool> bEnableThreading;
	TOptional<bool> bParallelBindPrepare;
	TOptional<int32> BindWriteWorkers;
	TOptional<bool> bParallelPreprocess;
	TOptional<int32> CompilerWorkerCount;
	TOptional<bool> bAsyncHotReload;

	static FAngelscriptThreadingOptions ForceSingleThreaded()
	{
		FAngelscriptThreadingOptions Options;
		Options.bEnableThreading = false;
		Options.bParallelBindPrepare = false;
		Options.BindWriteWorkers = 1;
		Options.bParallelPreprocess = false;
		Options.CompilerWorkerCount = 1;
		Options.bAsyncHotReload = false;
		return Options;
	}
};

/**
 * Unified two-level threading control:
 * 1. Master switch: -AngelscriptSingleThreaded command line flag (highest priority)
 *    or CVar as.Threading.Enabled=0 forces every stage to single-threaded synchronous mode.
 * 2. Per-stage CVars: as.Bind.ParallelPrepare, as.Bind.WriteWorkers,
 *    as.Compiler.ParallelPreprocess, as.Compiler.WorkerCount, as.HotReload.Async.
 */
struct ANGELSCRIPTRUNTIME_API FAngelscriptThreadingPolicy
{
	static bool IsCommandLineSingleThreaded();
	static bool IsThreadingEnabled(const FAngelscriptThreadingOptions* Override = nullptr);
	static bool ShouldParallelBindPrepare(const FAngelscriptThreadingOptions* Override = nullptr);
	static int32 ResolveBindWriteWorkerCount(const FAngelscriptThreadingOptions* Override = nullptr);
	static bool ShouldParallelPreprocess(const FAngelscriptThreadingOptions* Override = nullptr);
	static int32 ResolveCompilerWorkerCount(const FAngelscriptThreadingOptions* Override = nullptr);
	static bool ShouldUseAsyncHotReload(const FAngelscriptThreadingOptions* Override = nullptr);
	static int32 ResolveDefaultAutoWorkerCount();
};
