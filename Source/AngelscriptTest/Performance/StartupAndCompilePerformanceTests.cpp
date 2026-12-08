#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Async/ParallelFor.h"
#include "Core/AngelscriptAsyncReloadCoordinator.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSourceProvider.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "Framework/Performance/PerformanceTestUtils.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "frontend/Unreal/AngelscriptFrontendContext.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"
#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "frontend/AST/as_type_context.h"
#include "EndAngelscriptHeaders.h"

namespace AngelscriptPerfBenchmark_Private
{
	FString CreatePerfModuleSet(int32 Wave0Count, int32 Wave1Count, int32 Wave2Count)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/perf-modules") / Id);
		IFileManager::Get().MakeDirectory(*Root, true);

		for (int32 i = 0; i < Wave0Count; ++i)
		{
			FString Code = FString::Printf(TEXT("UCLASS()\nclass UPerfW0_%03d : UObject\n{\n\tint Acc = %d;\n"), i, i);
			for (int32 f = 0; f < 6; ++f)
			{
				Code += FString::Printf(TEXT("\tUFUNCTION()\n\tint Compute%d(int X) const { return (X + Acc) * %d + %d; }\n"), f, f + 1, i);
			}
			Code += TEXT("}\n");
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("PerfW0_%03d.as"), i)));
		}

		for (int32 i = 0; i < Wave1Count; ++i)
		{
			const int32 BaseIdx = i % FMath::Max(1, Wave0Count);
			const FString Code = FString::Printf(
				TEXT("UCLASS()\nclass UPerfW1_%03d : UPerfW0_%03d\n{\n\tUFUNCTION()\n\tint MidCompute(int X) const { return Compute0(X) + Compute1(X) + %d; }\n}\n"),
				i, BaseIdx, i);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("PerfW1_%03d.as"), i)));
		}

		for (int32 i = 0; i < Wave2Count; ++i)
		{
			const int32 MidIdx = i % FMath::Max(1, Wave1Count);
			const FString Code = FString::Printf(
				TEXT("UCLASS()\nclass UPerfW2_%03d : UPerfW1_%03d\n{\n\tUFUNCTION()\n\tint TopCompute(int X) const { return MidCompute(X) * 2 + %d; }\n}\n"),
				i, MidIdx, i);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("PerfW2_%03d.as"), i)));
		}

		return Root;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptHostBindPerformanceTest,
	"Angelscript.Perf.HostBindSingleVsMultiWorker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptHostBindPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	constexpr int32 Iterations = 3;
	TArray<double> SingleSamplesMs;
	TArray<double> MultiSamplesMs;

	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		FAngelscriptHostBindOptions Opt1;
		Opt1.WriteWorkerCount = 1;
		FString Diag1;
		const double T0 = FPlatformTime::Seconds();
		TUniquePtr<FAngelscriptIsolatedHostSnapshot> Snap1 = FAngelscriptBind::BuildIsolatedHostSnapshot(Opt1, Diag1);
		const double Elapsed1Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
		if (!TestNotNull(TEXT("Single-worker host snapshot succeeded"), Snap1.Get()))
		{
			AddError(Diag1);
			return false;
		}
		SingleSamplesMs.Add(Elapsed1Ms);

		FAngelscriptHostBindOptions Opt4;
		Opt4.WriteWorkerCount = 4;
		FString Diag4;
		const double T1 = FPlatformTime::Seconds();
		TUniquePtr<FAngelscriptIsolatedHostSnapshot> Snap4 = FAngelscriptBind::BuildIsolatedHostSnapshot(Opt4, Diag4);
		const double Elapsed4Ms = (FPlatformTime::Seconds() - T1) * 1000.0;
		if (!TestNotNull(TEXT("4-worker host snapshot succeeded"), Snap4.Get()))
		{
			AddError(Diag4);
			return false;
		}
		MultiSamplesMs.Add(Elapsed4Ms);
	}

	const double Median1 = ComputeMedian(SingleSamplesMs);
	const double Median4 = ComputeMedian(MultiSamplesMs);
	const double Speedup = Median4 > 0.0 ? (Median1 / Median4) : 0.0;

	TArray<FAngelscriptPerformanceMetric> Metrics = {
		{TEXT("host_bind_write_workers_1"), SingleSamplesMs, Median1, TEXT("ms"), TEXT("BuildIsolatedHostSnapshot")},
		{TEXT("host_bind_write_workers_4"), MultiSamplesMs, Median4, TEXT("ms"), TEXT("BuildIsolatedHostSnapshot")},
		{TEXT("host_bind_speedup_4x_over_1x"), {Speedup}, Speedup, TEXT("ratio"), TEXT("Median1/Median4")},
	};
	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("host-bind-single-vs-multi"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		{FString::Printf(TEXT("Median1=%.2fms Median4=%.2fms Speedup=%.2fx"), Median1, Median4, Speedup)});

	AddInfo(FString::Printf(TEXT("[PERF][HostBind] 1-worker=%.2fms 4-worker=%.2fms speedup=%.2fx artifact=%s"),
		Median1, Median4, Speedup, *ArtifactPath));
	TestTrue(TEXT("Metrics artifact written"), IFileManager::Get().FileExists(*ArtifactPath));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptColdCompilePerformanceTest,
	"Angelscript.Perf.ColdCompileSingleVsMultiWorker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptColdCompilePerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	IConsoleVariable* WorkerCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Compiler.WorkerCount"));
	if (!TestNotNull(TEXT("as.Compiler.WorkerCount exists"), WorkerCVar))
	{
		return false;
	}
	const int32 SavedWorkers = WorkerCVar->GetInt();
	ON_SCOPE_EXIT
	{
		WorkerCVar->Set(SavedWorkers, ECVF_SetByCode);
	};

	const FString Root = AngelscriptPerfBenchmark_Private::CreatePerfModuleSet(32, 12, 4);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*Root, false, true);
	};

	constexpr int32 Iterations = 3;
	TArray<double> SingleSamplesMs;
	TArray<double> MultiSamplesMs;

	auto Measure = [&](int32 Workers, double& OutMs) -> bool
	{
		WorkerCVar->Set(Workers, ECVF_SetByCode);
		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/ASPerfCompile_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const double Start = FPlatformTime::Seconds();
		Engine.Start(Request);
		OutMs = (FPlatformTime::Seconds() - Start) * 1000.0;
		const bool bOk = Engine.IsReady() && Engine.GetPublishedModuleCount() == 48;
		if (!bOk)
		{
			AddError(FString::Printf(TEXT("ColdCompile Workers=%d failed: %s"), Workers, *Engine.GetDiagnostic()));
		}
		Engine.Stop();
		return bOk;
	};

	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		double Ms1 = 0.0, Ms4 = 0.0;
		if (!Measure(1, Ms1) || !Measure(4, Ms4))
		{
			return false;
		}
		SingleSamplesMs.Add(Ms1);
		MultiSamplesMs.Add(Ms4);
	}

	const double Median1 = ComputeMedian(SingleSamplesMs);
	const double Median4 = ComputeMedian(MultiSamplesMs);
	const double Speedup = Median4 > 0.0 ? (Median1 / Median4) : 0.0;

	TArray<FAngelscriptPerformanceMetric> Metrics = {
		{TEXT("cold_compile_48mod_workers_1"), SingleSamplesMs, Median1, TEXT("ms"), TEXT("FAngelscriptEngine::Start")},
		{TEXT("cold_compile_48mod_workers_4"), MultiSamplesMs, Median4, TEXT("ms"), TEXT("FAngelscriptEngine::Start")},
		{TEXT("cold_compile_speedup_4x_over_1x"), {Speedup}, Speedup, TEXT("ratio"), TEXT("Median1/Median4")},
	};
	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("cold-compile-48mod-single-vs-multi"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		{FString::Printf(TEXT("48 modules (32/12/4 waves): 1-worker=%.2fms 4-worker=%.2fms speedup=%.2fx"), Median1, Median4, Speedup)});

	AddInfo(FString::Printf(TEXT("[PERF][ColdCompile] 48 modules: 1-worker=%.2fms 4-worker=%.2fms speedup=%.2fx artifact=%s"),
		Median1, Median4, Speedup, *ArtifactPath));
	TestTrue(TEXT("Metrics artifact written"), IFileManager::Get().FileExists(*ArtifactPath));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptHotReloadPerformanceTest,
	"Angelscript.Perf.HotReloadSyncVsAsync",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptHotReloadPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	const FString Root = AngelscriptPerfBenchmark_Private::CreatePerfModuleSet(12, 4, 0);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*Root, false, true);
	};

	FAngelscriptEngine Engine;
	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.SourceRoots.Add(Root);
	Request.ScriptPackageName = TEXT("/Script/ASPerfReload_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	Engine.Start(Request);
	if (!TestTrue(TEXT("Engine ready for HotReload benchmark"), Engine.IsReady()))
	{
		AddError(Engine.GetDiagnostic());
		return false;
	}

	const FString TargetFile = Root / TEXT("PerfW0_000.as");
	TArray<double> SyncTotalSamplesMs;
	TArray<double> AsyncBgSamplesMs;
	TArray<double> AsyncErrorGtStallMs;

	// 1. Measure sync compatible hot reload (GameThread stalls for full duration)
	for (int32 Iter = 0; Iter < 3; ++Iter)
	{
		const FString Updated = FString::Printf(
			TEXT("UCLASS()\nclass UPerfW0_000 : UObject\n{\n\tint Acc = %d;\n\tUFUNCTION()\n\tint Compute0(int X) const { return X + Acc + %d; }\n\tUFUNCTION()\n\tint Compute1(int X) const { return X + %d; }\n\tUFUNCTION()\n\tint Compute2(int X) const { return X + 2; }\n\tUFUNCTION()\n\tint Compute3(int X) const { return X + 3; }\n\tUFUNCTION()\n\tint Compute4(int X) const { return X + 4; }\n\tUFUNCTION()\n\tint Compute5(int X) const { return X + 5; }\n}\n"),
			Iter + 10, Iter + 1, Iter + 2);
		FFileHelper::SaveStringToFile(Updated, *TargetFile);

		const double T0 = FPlatformTime::Seconds();
		const EAngelscriptSourceReloadResult Res = Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		const double ElapsedMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		if (!TestEqual(TEXT("Sync compatible reload succeeded"), Res, EAngelscriptSourceReloadResult::Applied))
		{
			AddError(Engine.GetDiagnostic());
			return false;
		}
		SyncTotalSamplesMs.Add(ElapsedMs);
	}

	// 2. Measure async Stage A error rejection (GameThread stall should be near 0ms)
	{
		FAngelscriptAsyncReloadConfig Config;
		Config.bUseBackgroundTask = true;
		Config.PrepareCandidate = [&](uint64 Revision, const TSharedRef<TAtomic<bool>, ESPMode::ThreadSafe>&)
		{
			FAngelscriptAsyncReloadCandidate Candidate;
			Candidate.SourceRevision = Revision;
			FAngelscriptPreprocessorContext PreCtx = FAngelscriptPreprocessorContext::CreateFromEngine(Engine);
			PreCtx.DiagnosticSink = [](const FString&, const FAngelscriptEngine::FDiagnostic&) {};
			PreCtx.StaticNameInterner = [](const FName&) { return 0; };
			FAngelscriptSource Bad = FAngelscriptSource::FromGameFile(TEXT("BadAsync.as"), TEXT("BadAsync.as"));
			Bad.SourceText = FUtf8String(TEXT("UCLASS()\nclass UBroken : NonExistentSuperClass { }\n"));
			Bad.bHasSourceText = true;
			TArray<FAngelscriptRawModuleBuildInput> RawInputs = { FAngelscriptRawModuleBuildInput{ &Bad, false } };
			TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
			FString ShellError;
			bool bSucceeded = FAngelscriptSinglePassASTLowering::BuildRawModuleShells(RawInputs, nullptr, Modules, ShellError, &PreCtx);
			if (bSucceeded && Modules.Num() == 1 && !Modules[0]->Code.IsEmpty() && Modules[0]->Code[0].PrebuiltUtf8Source.IsValid())
			{
				asSBuilderOptions Opts;
				Opts.StableScope = TEXT("perf-async-bad:") + Modules[0]->ModuleName;
				Opts.TypeContext = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(asSTypeContextOptions{});
				Opts.PreprocessorFlags = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(PreCtx);
				TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> BuilderSources;
				BuilderSources.Add(Modules[0]->Code[0].PrebuiltUtf8Source.ToSharedRef());
				asCBuilder Builder(BuilderSources, Opts);
				bSucceeded = Builder.RunThrough(asEBuilderStage::DeclarationsCollected);
				if (bSucceeded)
				{
					FAngelscriptSinglePassModuleUnit Unit;
					Unit.Module = &Modules[0].Get();
					Unit.Builder = &Builder;
					Unit.RelativeFilename = Modules[0]->Code[0].RelativeFilename;
					Unit.AbsoluteFilename = Modules[0]->Code[0].AbsoluteFilename;
					TArray<FAngelscriptSinglePassModuleUnit> Units = { Unit };
					FString LowerError;
					bSucceeded = FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(PreCtx, nullptr, Units, LowerError);
				}
			}
			Candidate.bCompileSucceeded = bSucceeded;
			Candidate.Diagnostic = TEXT("Background error caught off-GameThread");
			return Candidate;
		};
		Config.OnOutcome = [&](EAngelscriptAsyncReloadTickOutcome, const FAngelscriptAsyncReloadCandidate& Candidate)
		{
			AsyncBgSamplesMs.Add(Candidate.BackgroundDurationSeconds * 1000.0);
		};

		FAngelscriptAsyncReloadCoordinator Coordinator(MoveTemp(Config));
		for (int32 Iter = 0; Iter < 3; ++Iter)
		{
			const double Now = 100.0 + Iter * 10.0;
			Coordinator.NotifySourceChanged(Now, 0.0);
			const double GtDispatchStart = FPlatformTime::Seconds();
			Coordinator.Tick(Now + 0.01);
			double GtStallMs = (FPlatformTime::Seconds() - GtDispatchStart) * 1000.0;

			for (int32 Poll = 0; Poll < 200; ++Poll)
			{
				const double GtPollStart = FPlatformTime::Seconds();
				const auto Outcome = Coordinator.Tick(Now + 0.02 + Poll * 0.001);
				GtStallMs += (FPlatformTime::Seconds() - GtPollStart) * 1000.0;
				if (Outcome == EAngelscriptAsyncReloadTickOutcome::CompileFailed
					|| Outcome == EAngelscriptAsyncReloadTickOutcome::Committed)
				{
					break;
				}
				FPlatformProcess::Sleep(0.002f);
			}
			AsyncErrorGtStallMs.Add(GtStallMs);
		}
	}

	Engine.Stop();

	const double SyncMedian = ComputeMedian(SyncTotalSamplesMs);
	const double AsyncBgMedian = ComputeMedian(AsyncBgSamplesMs);
	const double AsyncErrGtMedian = ComputeMedian(AsyncErrorGtStallMs);

	TArray<FAngelscriptPerformanceMetric> Metrics = {
		{TEXT("hotreload_sync_total_ms"), SyncTotalSamplesMs, SyncMedian, TEXT("ms"), TEXT("ReloadSources(Compatible)")},
		{TEXT("hotreload_async_bg_stage_ms"), AsyncBgSamplesMs, AsyncBgMedian, TEXT("ms"), TEXT("Coordinator Stage A")},
		{TEXT("hotreload_async_error_gamethread_stall_ms"), AsyncErrorGtStallMs, AsyncErrGtMedian, TEXT("ms"), TEXT("Coordinator GameThread Tick")},
	};
	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("hotreload-sync-vs-async"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		{FString::Printf(TEXT("Sync=%.2fms AsyncBg=%.2fms AsyncErrorGTStall=%.3fms"), SyncMedian, AsyncBgMedian, AsyncErrGtMedian)});

	AddInfo(FString::Printf(TEXT("[PERF][HotReload] Sync=%.2fms AsyncBg=%.2fms AsyncErrorGTStall=%.3fms artifact=%s"),
		SyncMedian, AsyncBgMedian, AsyncErrGtMedian, *ArtifactPath));
	TestTrue(TEXT("Metrics artifact written"), IFileManager::Get().FileExists(*ArtifactPath));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptMTExecutionPerformanceTest,
	"Angelscript.Perf.MultithreadedScriptExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptMTExecutionPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString Root = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/perf-mt-exec") / Id);
	IFileManager::Get().MakeDirectory(*Root, true);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*Root, false, true);
	};

	const FString Code = TEXT(
		"UCLASS()\n"
		"class UPerfMTExec : UObject\n"
		"{\n"
		"\tUFUNCTION(Meta = (BlueprintThreadSafe))\n"
		"\tint ComputeHash(int Seed) const\n"
		"\t{\n"
		"\t\tint Acc = Seed;\n"
		"\t\tfor (int i = 0; i < 8; ++i)\n"
		"\t\t{\n"
		"\t\t\tAcc = (Acc * 31 + i) ^ (Acc >> 3);\n"
		"\t\t}\n"
		"\t\treturn Acc;\n"
		"\t}\n"
		"}\n");
	FFileHelper::SaveStringToFile(Code, *(Root / TEXT("PerfMTExec.as")));

	FAngelscriptEngine Engine;
	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.SourceRoots.Add(Root);
	Request.ScriptPackageName = TEXT("/Script/ASPerfMTExec_") + Id;
	Engine.Start(Request);
	if (!TestTrue(TEXT("MT execution engine ready"), Engine.IsReady()))
	{
		AddError(Engine.GetDiagnostic());
		return false;
	}

	UClass* ScriptClass = Engine.FindScriptClass(TEXT("UPerfMTExec"));
	if (!TestNotNull(TEXT("UPerfMTExec class found"), ScriptClass))
	{
		return false;
	}

	TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), ScriptClass));
	UFunction* Fn = Instance->FindFunction(TEXT("ComputeHash"));
	if (!TestNotNull(TEXT("ComputeHash function found"), Fn))
	{
		return false;
	}

	auto RunCalls = [&](int32 Threads, int32 CallsPerThread) -> double
	{
		const double Start = FPlatformTime::Seconds();
		ParallelFor(Threads, [&](int32 ThreadIdx)
		{
			struct FParams { int32 Seed; int32 ReturnValue; };
			for (int32 i = 0; i < CallsPerThread; ++i)
			{
				FParams Params{ThreadIdx * 1000 + i, 0};
				Instance->ProcessEvent(Fn, &Params);
			}
		}, Threads == 1 ? EParallelForFlags::ForceSingleThread : EParallelForFlags::Unbalanced);
		const double Elapsed = FPlatformTime::Seconds() - Start;
		return Elapsed > 0.0 ? (double(Threads * CallsPerThread) / Elapsed) : 0.0;
	};

	const double CallsPerSec1T = RunCalls(1, 2000);
	const double CallsPerSec2T = RunCalls(2, 2000);
	const double CallsPerSec4T = RunCalls(4, 2000);

	Engine.Stop();

	TArray<FAngelscriptPerformanceMetric> Metrics = {
		{TEXT("mt_exec_1t_calls_per_sec"), {CallsPerSec1T}, CallsPerSec1T, TEXT("calls/s"), TEXT("ProcessEvent BlueprintThreadSafe")},
		{TEXT("mt_exec_2t_calls_per_sec"), {CallsPerSec2T}, CallsPerSec2T, TEXT("calls/s"), TEXT("ProcessEvent BlueprintThreadSafe")},
		{TEXT("mt_exec_4t_calls_per_sec"), {CallsPerSec4T}, CallsPerSec4T, TEXT("calls/s"), TEXT("ProcessEvent BlueprintThreadSafe")},
	};
	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("mt-script-execution"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		{FString::Printf(TEXT("1T=%.0f/s 2T=%.0f/s 4T=%.0f/s"), CallsPerSec1T, CallsPerSec2T, CallsPerSec4T)});

	AddInfo(FString::Printf(TEXT("[PERF][MTExecution] 1T=%.0f/s 2T=%.0f/s 4T=%.0f/s artifact=%s"),
		CallsPerSec1T, CallsPerSec2T, CallsPerSec4T, *ArtifactPath));
	TestTrue(TEXT("Metrics artifact written"), IFileManager::Get().FileExists(*ArtifactPath));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptModuleCacheStatFastPathWarm500BenchmarkTest,
	"Angelscript.Perf.ModuleCacheStatFastPathWarm500",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptModuleCacheStatFastPathWarm500BenchmarkTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace UE::Angelscript::ModuleCache;

	struct FCountingBenchProvider final : IAngelscriptSourceProvider
	{
		FAngelscriptDiskSourceProvider Inner;
		std::atomic<int32> BodyReads{ 0 };
		virtual void FindSources(const TArray<FAngelscriptSourceRoot>& R, bool bDev, bool bEd, TArray<FAngelscriptSource>& Out) override { Inner.FindSources(R, bDev, bEd, Out); }
		virtual bool LoadSourceText(const FAngelscriptSource& S, FString& Out) override { BodyReads.fetch_add(1); return Inner.LoadSourceText(S, Out); }
		virtual bool LoadSourceBytes(const FAngelscriptSource& S, TArray<uint8>& Out) override { BodyReads.fetch_add(1); return Inner.LoadSourceBytes(S, Out); }
		virtual bool LoadSourceUtf8(const FAngelscriptSource& S, FUtf8String& Out) override { BodyReads.fetch_add(1); return Inner.LoadSourceUtf8(S, Out); }
		virtual bool QuerySourceState(const FAngelscriptSource& S, FAngelscriptSourceState& Out) override { return Inner.QuerySourceState(S, Out); }
		virtual bool QuerySourceDescriptor(const FAngelscriptSource& S, FAngelscriptSourceProviderDescriptor& Out) override { return Inner.QuerySourceDescriptor(S, Out); }
		virtual bool QuerySourceFileStat(const FAngelscriptSource& S, int64& Sz, int64& Mt) override { return Inner.QuerySourceFileStat(S, Sz, Mt); }
	};

	constexpr int32 ModuleCount = 500;
	const FString RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString SrcRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/module-cache-stat-fast-path/bench500-src") / RunId);
	const FString CacheRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/module-cache-stat-fast-path/bench500-cache") / RunId);
	IFileManager::Get().MakeDirectory(*SrcRoot, true);
	IFileManager::Get().MakeDirectory(*CacheRoot, true);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*SrcRoot, false, true);
		IFileManager::Get().DeleteDirectory(*CacheRoot, false, true);
	};

	const FDateTime SafeOldTime = FDateTime::UtcNow() - FTimespan::FromSeconds(60);
	for (int32 i = 0; i < ModuleCount; ++i)
	{
		const FString FilePath = SrcRoot / FString::Printf(TEXT("StatBench_%03d.as"), i);
		const FString Code = FString::Printf(
			TEXT("// StatFastPath 500-file benchmark module %d\n")
			TEXT("namespace StatBench_%03d { int Compute(int x) { return x * 3 + %d; } }\n"),
			i, i, i);
		FFileHelper::SaveStringToFile(Code, *FilePath);
		IFileManager::Get().SetTimeStamp(*FilePath, SafeOldTime);
	}

	TSharedRef<FCountingBenchProvider> Provider = MakeShared<FCountingBenchProvider>();
	auto MakeReq = [&](const TCHAR* Tag, bool bStrict)
	{
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.bEnableModuleCache = true;
		Req.CacheOverlayRootOverride = CacheRoot;
		Req.bAllowCacheWrites = true;
		Req.bSynchronousCacheWrite = true;
		Req.bStrictCacheSourceHash = bStrict;
		Req.SourceProvider = Provider;
		Req.SourceRoots.Add(SrcRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/%s_%s"), Tag, *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		return Req;
	};

	// Cold start to populate 500-module v2 cache
	{
		FAngelscriptEngine Cold;
		Cold.Start(MakeReq(TEXT("ASStatBenchCold"), false));
		ON_SCOPE_EXIT { Cold.Stop(); };
		if (!TestTrue(TEXT("Bench500 cold ready"), Cold.IsReady())) return false;
	}

	constexpr int32 Iterations = 3;
	TArray<double> StrictSourceHashMs;
	TArray<double> FastSourceHashMs;
	int32 FastBodyReads = -1;
	int32 StrictBodyReads = -1;

	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		Provider->BodyReads.store(0);
		{
			FAngelscriptEngine StrictEng;
			StrictEng.Start(MakeReq(TEXT("ASStatBenchStrict"), true));
			ON_SCOPE_EXIT { StrictEng.Stop(); };
			if (!TestTrue(TEXT("Bench500 strict warm ready"), StrictEng.IsReady())) return false;
			const FModuleCacheStats& S = StrictEng.GetLastModuleCacheStats();
			TestEqual(TEXT("Strict StatFastPathFiles == 0"), S.StatFastPathFiles, 0);
			TestEqual(TEXT("Strict HashedFallbackFiles == 500"), S.HashedFallbackFiles, ModuleCount);
			StrictSourceHashMs.Add(S.SourceHashMs);
			StrictBodyReads = Provider->BodyReads.load();
		}

		Provider->BodyReads.store(0);
		{
			FAngelscriptEngine FastEng;
			FastEng.Start(MakeReq(TEXT("ASStatBenchFast"), false));
			ON_SCOPE_EXIT { FastEng.Stop(); };
			if (!TestTrue(TEXT("Bench500 fast warm ready"), FastEng.IsReady())) return false;
			const FModuleCacheStats& S = FastEng.GetLastModuleCacheStats();
			TestEqual(TEXT("Fast StatFastPathFiles == 500"), S.StatFastPathFiles, ModuleCount);
			TestEqual(TEXT("Fast HashedFallbackFiles == 0"), S.HashedFallbackFiles, 0);
			TestEqual(TEXT("Fast TotalHits == 500"), S.TotalHits(), ModuleCount);
			FastSourceHashMs.Add(S.SourceHashMs);
			FastBodyReads = Provider->BodyReads.load();
		}
	}

	TestEqual(TEXT("Stat fast-path performs zero file-body reads"), FastBodyReads, 0);
	TestEqual(TEXT("Strict mode reads all 500 file bodies"), StrictBodyReads, ModuleCount);

	const double MedianStrictMs = ComputeMedian(StrictSourceHashMs);
	const double MedianFastMs = ComputeMedian(FastSourceHashMs);
	const double Speedup = MedianFastMs > 0.0 ? (MedianStrictMs / MedianFastMs) : 0.0;

	const FString ReportJson = FString::Printf(
		TEXT("{\n  \"moduleCount\": %d,\n  \"iterations\": %d,\n  \"strictMedianSourceHashMs\": %.3f,\n  \"statFastPathMedianSourceHashMs\": %.3f,\n  \"speedup\": %.2f,\n  \"strictBodyReads\": %d,\n  \"statFastPathBodyReads\": %d\n}\n"),
		ModuleCount, Iterations, MedianStrictMs, MedianFastMs, Speedup, StrictBodyReads, FastBodyReads);
	const FString ReportPath = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectSavedDir() / TEXT("AgentTemp/module-cache-stat-fast-path/perf-stat-fast-path-500.json"));
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(ReportPath), true);
	TestTrue(TEXT("Save 500-file Stat fast-path benchmark report"), FFileHelper::SaveStringToFile(ReportJson, *ReportPath));

	AddInfo(FString::Printf(
		TEXT("[PERF][StatFastPath500] Strict=%.3fms (reads=%d) Fast=%.3fms (reads=%d) Speedup=%.2fx"),
		MedianStrictMs, StrictBodyReads, MedianFastMs, FastBodyReads, Speedup));
	return !HasAnyErrors();
}
#endif
