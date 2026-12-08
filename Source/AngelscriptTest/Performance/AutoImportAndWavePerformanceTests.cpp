#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSourceProvider.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "Framework/Performance/PerformanceTestUtils.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "ModuleCache/AngelscriptModuleCacheWriter.h"
#include "frontend/Unreal/AngelscriptFrontendContext.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"
#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "frontend/AST/as_type_context.h"
#include "EndAngelscriptHeaders.h"

namespace AngelscriptAutoImportPerf_Private
{
	FString GetPlanPerfDir()
	{
		const FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Saved"), TEXT("AgentTemp"), TEXT("remove-import-keyword")));
		IFileManager::Get().MakeDirectory(*Dir, true);
		return Dir;
	}

	FString CopyArtifactToPlanPerfDir(const FString& SourceMetricsPath, const FString& TargetFileName)
	{
		const FString TargetPath = FPaths::Combine(GetPlanPerfDir(), TargetFileName);
		IFileManager::Get().Copy(*TargetPath, *SourceMetricsPath, true, true);
		return TargetPath;
	}

	FString CreateTempDir(const TCHAR* Prefix)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration") / Prefix / Id);
		IFileManager::Get().MakeDirectory(*Root, true);
		return Root;
	}

	// Build a N-module non-inheritance cross-module dependency graph:
	// Half are providers (Z_Prov_NNN.as, reverse alphabetical so Kahn wave inference MUST reorder them),
	// Half are consumers (A_Cons_NNN.as) calling sibling provider functions and reading provider enums/structs.
	FString CreateCrossModuleScalabilitySet(int32 TotalModules)
	{
		const FString Root = CreateTempDir(TEXT("perf-auto-import-scale"));
		const int32 ProviderCount = FMath::Max(1, TotalModules / 2);
		const int32 ConsumerCount = FMath::Max(1, TotalModules - ProviderCount);

		for (int32 i = 0; i < ProviderCount; ++i)
		{
			const FString Code = FString::Printf(
				TEXT("enum EScaleProvKind_%03d { KindA = %d, KindB = %d }\n"
				     "struct FScaleProvData_%03d { int Value = %d; }\n"
				     "int ScaleProvCompute_%03d(int X) { return X + %d; }\n"),
				i, i, i + 1, i, i * 3, i, i + 7);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("Z_ScaleProv_%03d.as"), i)));
		}

		for (int32 i = 0; i < ConsumerCount; ++i)
		{
			const int32 P0 = i % ProviderCount;
			const int32 P1 = (i + 1) % ProviderCount;
			const FString Code = FString::Printf(
				TEXT("int ScaleConsRun_%03d(int X)\n"
				     "{\n"
				     "\tFScaleProvData_%03d D;\n"
				     "\tint K = int(EScaleProvKind_%03d::KindA);\n"
				     "\treturn ScaleProvCompute_%03d(X + D.Value + K) + ScaleProvCompute_%03d(X);\n"
				     "}\n"),
				i, P0, P0, P0, P1);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("A_ScaleCons_%03d.as"), i)));
		}

		return Root;
	}

	// Build a dense 3-tier non-inheritance cross-module DAG (60 modules: 20 W0 + 20 W1 + 20 W2 diamond).
	FString CreateDenseCrossModuleDagSet(int32 W0Count, int32 W1Count, int32 W2Count)
	{
		const FString Root = CreateTempDir(TEXT("perf-auto-import-dag"));

		for (int32 i = 0; i < W0Count; ++i)
		{
			const FString Code = FString::Printf(
				TEXT("const int GDagScale_%03d = %d;\n"
				     "enum EDagMode_%03d { ModeZero = 0, ModeOne = %d }\n"
				     "struct FDagPayload_%03d { int A = %d; int B = %d; }\n"
				     "int DagW0Compute_%03d(int X) { return (X * GDagScale_%03d) + %d; }\n"),
				i, (i % 5) + 1, i, i + 1, i, i, i + 2, i, i, i);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("Z_DagW0_%03d.as"), i)));
		}

		for (int32 i = 0; i < W1Count; ++i)
		{
			const int32 A = i % W0Count;
			const int32 B = (i + 3) % W0Count;
			const FString Code = FString::Printf(
				TEXT("int DagW1Combine_%03d(int X)\n"
				     "{\n"
				     "\tFDagPayload_%03d P;\n"
				     "\tint M = int(EDagMode_%03d::ModeOne);\n"
				     "\treturn DagW0Compute_%03d(X + P.A) + DagW0Compute_%03d(X + M);\n"
				     "}\n"),
				i, A, B, A, B);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("M_DagW1_%03d.as"), i)));
		}

		for (int32 i = 0; i < W2Count; ++i)
		{
			const int32 M0 = i % W1Count;
			const int32 M1 = (i + 5) % W1Count;
			const int32 W0 = i % W0Count;
			const FString Code = FString::Printf(
				TEXT("int DagW2Top_%03d(int X)\n"
				     "{\n"
				     "\treturn DagW1Combine_%03d(X) + DagW1Combine_%03d(X + 1) + DagW0Compute_%03d(X + 2);\n"
				     "}\n"),
				i, M0, M1, W0);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("A_DagW2_%03d.as"), i)));
		}

		return Root;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAutoImportScalabilityPerformanceTest,
	"Angelscript.Perf.AutoImportDependencyScalability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptAutoImportScalabilityPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace AngelscriptAutoImportPerf_Private;

	const TArray<int32> ModuleCounts = { 100, 250, 500 };
	TArray<FAngelscriptPerformanceMetric> Metrics;
	TArray<FString> Notes;

	for (const int32 Count : ModuleCounts)
	{
		const FString Root = CreateCrossModuleScalabilitySet(Count);
		ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root, false, true); };

		TArray<double> SamplesMs;
		constexpr int32 Iterations = 2;
		for (int32 Iter = 0; Iter < Iterations; ++Iter)
		{
			FAngelscriptEngine Engine;
			FAngelscriptEngineStartupRequest Request;
			Request.bHostModulesReady = true;
			Request.bEngineInitialized = true;
			Request.bEnableModuleCache = false;
			Request.SourceRoots.Add(Root);
			Request.ScriptPackageName = TEXT("/Script/ASPerfScale_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);

			const double T0 = FPlatformTime::Seconds();
			Engine.Start(Request);
			const double ElapsedMs = (FPlatformTime::Seconds() - T0) * 1000.0;
			const bool bOk = Engine.IsReady() && Engine.GetPublishedModuleCount() == Count;
			if (!bOk)
			{
				AddError(FString::Printf(TEXT("Scalability Count=%d Iter=%d failed (published=%d): %s"),
					Count, Iter, Engine.GetPublishedModuleCount(), *Engine.GetDiagnostic()));
				Engine.Stop();
				return false;
			}
			Engine.Stop();
			SamplesMs.Add(ElapsedMs);
		}

		const double MedianMs = ComputeMedian(SamplesMs);
		Metrics.Add({
			FString::Printf(TEXT("auto_import_cold_compile_%d_modules"), Count),
			SamplesMs,
			MedianMs,
			TEXT("ms"),
			TEXT("FAngelscriptEngine::Start")
		});
		Notes.Add(FString::Printf(TEXT("%d modules: median=%.2fms"), Count, MedianMs));
		AddInfo(FString::Printf(TEXT("[PERF][AutoImportScale] %d modules: median=%.2fms"), Count, MedianMs));
	}

	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("auto-import-dependency-scalability"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		Notes);
	const FString PlanArtifact = CopyArtifactToPlanPerfDir(ArtifactPath, TEXT("perf-auto-import-scalability.json"));
	TestTrue(TEXT("Scalability metrics artifact written"), IFileManager::Get().FileExists(*PlanArtifact));

	const FString UnifiedDir = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Saved"), TEXT("AgentTemp"), TEXT("unified-dep-graph")));
	IFileManager::Get().MakeDirectory(*UnifiedDir, true);
	IFileManager::Get().Copy(*(UnifiedDir / TEXT("perf-twophase-scale-100-250-500.json")), *ArtifactPath, true, true);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptUnifiedGraph500ModuleHotReloadPerformanceTest,
	"Angelscript.Perf.UnifiedGraph500ModuleSingleFileHotReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptUnifiedGraph500ModuleHotReloadPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace AngelscriptAutoImportPerf_Private;

	constexpr int32 TotalModules = 500;
	const FString Root = CreateCrossModuleScalabilitySet(TotalModules);
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root, false, true); };

	FAngelscriptEngine Engine;
	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.bEnableModuleCache = false;
	Request.SourceRoots.Add(Root);
	Request.ScriptPackageName = TEXT("/Script/ASPerfHR500_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);

	const double ColdStartT0 = FPlatformTime::Seconds();
	Engine.Start(Request);
	const double ColdCompileMs = (FPlatformTime::Seconds() - ColdStartT0) * 1000.0;
	ON_SCOPE_EXIT { Engine.Stop(); };

	if (!TestTrue(FString::Printf(TEXT("500-module cold compile ready: %s"), *Engine.GetDiagnostic()),
		Engine.IsReady() && Engine.GetPublishedModuleCount() == TotalModules))
	{
		return false;
	}
	TestEqual(TEXT("In-memory ModuleDependencyIndex has 500 modules"), Engine.GetModuleDependencyIndex().Num(), TotalModules);

	TArray<double> ReloadSamplesMs;
	constexpr int32 Iterations = 5;
	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		const FString EditedCode = FString::Printf(
			TEXT("enum EScaleProvKind_000 { KindA = 0, KindB = 1 }\n"
			     "struct FScaleProvData_000 { int Value = 0; }\n"
			     "int ScaleProvCompute_000(int X) { return X + %d; }\n"),
			100 + Iter);
		TestTrue(TEXT("Write edited Z_ScaleProv_000.as"),
			FFileHelper::SaveStringToFile(EditedCode, *(Root / TEXT("Z_ScaleProv_000.as"))));

		const double T0 = FPlatformTime::Seconds();
		const EAngelscriptSourceReloadResult Res = Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		const double ElapsedMs = (FPlatformTime::Seconds() - T0) * 1000.0;

		if (!TestEqual(TEXT("500-module single-file HotReload applied"), Res, EAngelscriptSourceReloadResult::Applied))
		{
			return false;
		}
		TestEqual(TEXT("500-module single-file body-only HotReload recompiled exactly 1 module"),
			Engine.GetLastHotReloadCompiledModuleCount(), 1);
		ReloadSamplesMs.Add(ElapsedMs);
	}

	const double MedianReloadMs = ComputeMedian(ReloadSamplesMs);
	TArray<FAngelscriptPerformanceMetric> Metrics;
	Metrics.Add({ TEXT("cold_compile_500_modules"), { ColdCompileMs }, ColdCompileMs, TEXT("ms"), TEXT("FAngelscriptEngine::Start") });
	Metrics.Add({ TEXT("single_file_hotreload_500_modules"), ReloadSamplesMs, MedianReloadMs, TEXT("ms"), TEXT("FAngelscriptEngine::ReloadSources") });

	TArray<FString> Notes;
	Notes.Add(FString::Printf(TEXT("500 modules cold=%.2fms, single-file body-only HotReload median=%.2fms (recompiled=1/500)"),
		ColdCompileMs, MedianReloadMs));
	AddInfo(FString::Printf(TEXT("[PERF][UnifiedGraphHR500] cold=%.2fms hotreload_median=%.2fms (recompiled=1/500)"),
		ColdCompileMs, MedianReloadMs));

	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("unified-graph-500-hotreload"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		Notes);
	const FString UnifiedDir = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Saved"), TEXT("AgentTemp"), TEXT("unified-dep-graph")));
	IFileManager::Get().MakeDirectory(*UnifiedDir, true);
	const FString TargetArtifact = UnifiedDir / TEXT("perf-hotreload-500.json");
	IFileManager::Get().Copy(*TargetArtifact, *ArtifactPath, true, true);
	TestTrue(TEXT("500-module HotReload perf artifact written"), IFileManager::Get().FileExists(*TargetArtifact));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAutoImportDenseDagPerformanceTest,
	"Angelscript.Perf.AutoImportDenseDagSingleVsMultiWorker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptAutoImportDenseDagPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace AngelscriptAutoImportPerf_Private;

	IConsoleVariable* WorkerCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Compiler.WorkerCount"));
	if (!TestNotNull(TEXT("as.Compiler.WorkerCount exists"), WorkerCVar))
	{
		return false;
	}
	const int32 SavedWorkers = WorkerCVar->GetInt();
	ON_SCOPE_EXIT { WorkerCVar->Set(SavedWorkers, ECVF_SetByCode); };

	constexpr int32 W0 = 20, W1 = 20, W2 = 20;
	constexpr int32 TotalModules = W0 + W1 + W2;
	const FString Root = CreateDenseCrossModuleDagSet(W0, W1, W2);
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root, false, true); };

	TArray<double> SingleSamplesMs;
	TArray<double> MultiSamplesMs;

	auto Measure = [&](int32 Workers, double& OutMs) -> bool
	{
		WorkerCVar->Set(Workers, ECVF_SetByCode);
		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.bEnableModuleCache = false;
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/ASPerfDag_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);

		const double T0 = FPlatformTime::Seconds();
		Engine.Start(Request);
		OutMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		const bool bOk = Engine.IsReady() && Engine.GetPublishedModuleCount() == TotalModules;
		if (!bOk)
		{
			AddError(FString::Printf(TEXT("DenseDag Workers=%d failed (published=%d): %s"),
				Workers, Engine.GetPublishedModuleCount(), *Engine.GetDiagnostic()));
		}
		Engine.Stop();
		return bOk;
	};

	for (int32 Iter = 0; Iter < 3; ++Iter)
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
		{TEXT("dense_dag_60mod_workers_1"), SingleSamplesMs, Median1, TEXT("ms"), TEXT("FAngelscriptEngine::Start")},
		{TEXT("dense_dag_60mod_workers_4"), MultiSamplesMs, Median4, TEXT("ms"), TEXT("FAngelscriptEngine::Start")},
		{TEXT("dense_dag_speedup_4x_over_1x"), {Speedup}, Speedup, TEXT("ratio"), TEXT("Median1/Median4")},
	};
	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("auto-import-dense-dag-workers"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		{FString::Printf(TEXT("60 modules (20/20/20 non-inheritance DAG): 1-worker=%.2fms 4-worker=%.2fms speedup=%.2fx"), Median1, Median4, Speedup)});
	const FString PlanArtifact = CopyArtifactToPlanPerfDir(ArtifactPath, TEXT("perf-dense-dag-workers.json"));

	AddInfo(FString::Printf(TEXT("[PERF][DenseDag] 60 modules: 1-worker=%.2fms 4-worker=%.2fms speedup=%.2fx artifact=%s"),
		Median1, Median4, Speedup, *PlanArtifact));
	TestTrue(TEXT("Dense DAG metrics artifact written"), IFileManager::Get().FileExists(*PlanArtifact));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptModuleCacheShadowingPerformanceTest,
	"Angelscript.Perf.ModuleCacheShadowingInvalidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptModuleCacheShadowingPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace AngelscriptAutoImportPerf_Private;

	constexpr int32 ProviderCount = 10;
	constexpr int32 ConsumerCount = 90;
	constexpr int32 TotalModules = ProviderCount + ConsumerCount;

	const FString SourceRoot = CreateTempDir(TEXT("perf-cache-shadow-src"));
	const FString CacheRoot = CreateTempDir(TEXT("perf-cache-shadow-overlay"));
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		IFileManager::Get().DeleteDirectory(*CacheRoot, false, true);
	};

	for (int32 i = 0; i < ProviderCount; ++i)
	{
		const FString Code = FString::Printf(
			TEXT("int CacheProvFn_%03d(int X) { return X + %d; }\n"), i, i + 1);
		FFileHelper::SaveStringToFile(Code, *(SourceRoot / FString::Printf(TEXT("Z_CacheProv_%03d.as"), i)));
	}
	for (int32 i = 0; i < ConsumerCount; ++i)
	{
		const int32 P = i % ProviderCount;
		const FString Code = FString::Printf(
			TEXT("int CacheConsFn_%03d(int X) { return CacheProvFn_%03d(X) + %d; }\n"), i, P, i);
		FFileHelper::SaveStringToFile(Code, *(SourceRoot / FString::Printf(TEXT("A_CacheCons_%03d.as"), i)));
	}

	auto RunStart = [&](double& OutMs, UE::Angelscript::ModuleCache::FModuleCacheStats& OutStats) -> bool
	{
		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.bEnableModuleCache = true;
		Request.CacheOverlayRootOverride = CacheRoot;
		Request.bAllowCacheWrites = true;
		Request.bSynchronousCacheWrite = true;
		Request.SourceRoots.Add(SourceRoot);
		Request.ScriptPackageName = TEXT("/Script/ASPerfCacheShadow_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);

		const double T0 = FPlatformTime::Seconds();
		Engine.Start(Request);
		OutMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		OutStats = Engine.GetLastModuleCacheStats();
		const bool bOk = Engine.IsReady() && Engine.GetPublishedModuleCount() == TotalModules;
		if (!bOk)
		{
			AddError(FString::Printf(TEXT("ModuleCacheShadowing Start failed (published=%d): %s"),
				Engine.GetPublishedModuleCount(), *Engine.GetDiagnostic()));
		}
		Engine.Stop();
		return bOk;
	};

	double ColdMs = 0.0, WarmMs = 0.0, BodyEditMs = 0.0, ShadowAddMs = 0.0;
	UE::Angelscript::ModuleCache::FModuleCacheStats ColdStats, WarmStats, BodyEditStats, ShadowAddStats;

	// 1. Cold build populates overlay cache
	if (!RunStart(ColdMs, ColdStats)) return false;

	// 2. Warm full-cache hit
	if (!RunStart(WarmMs, WarmStats)) return false;
	TestEqual(TEXT("Warm run hits all 100 modules"), WarmStats.TotalHits(), TotalModules);

	// 3. Body-only edit in Z_CacheProv_000 (early cutoff preserves consumers)
	FFileHelper::SaveStringToFile(
		TEXT("int CacheProvFn_000(int X) { return X + 100; }\n"),
		*(SourceRoot / TEXT("Z_CacheProv_000.as")));
	if (!RunStart(BodyEditMs, BodyEditStats)) return false;
	TestEqual(TEXT("Body-only edit recompiles only 1 provider"), BodyEditStats.CompiledModules, 1);

	// 4. Add a new top-level symbol in Z_CacheProv_001 that collides with CacheProvFn_000 name-shadowing risk
	//    (or add a brand-new symbol that triggers delta top-level name propagation)
	FFileHelper::SaveStringToFile(
		TEXT("int CacheProvFn_001(int X) { return X + 2; }\nint CacheShadowExtra(int Y) { return Y * 2; }\n"),
		*(SourceRoot / TEXT("Z_CacheProv_001.as")));
	if (!RunStart(ShadowAddMs, ShadowAddStats)) return false;
	TestTrue(TEXT("Top-level symbol add recompiles modified provider"), ShadowAddStats.CompiledModules >= 1);

	TArray<FAngelscriptPerformanceMetric> Metrics = {
		{TEXT("cache_100mod_cold_ms"), {ColdMs}, ColdMs, TEXT("ms"), TEXT("FAngelscriptEngine::Start")},
		{TEXT("cache_100mod_warm_hit_ms"), {WarmMs}, WarmMs, TEXT("ms"), TEXT("FAngelscriptEngine::Start")},
		{TEXT("cache_100mod_body_edit_ms"), {BodyEditMs}, BodyEditMs, TEXT("ms"), TEXT("FAngelscriptEngine::Start")},
		{TEXT("cache_100mod_symbol_add_ms"), {ShadowAddMs}, ShadowAddMs, TEXT("ms"), TEXT("FAngelscriptEngine::Start")},
	};
	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("module-cache-shadowing-invalidation"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		{FString::Printf(TEXT("100 modules: cold=%.2fms warm=%.2fms(hits=%d) bodyEdit=%.2fms(compiled=%d) symbolAdd=%.2fms(compiled=%d)"),
			ColdMs, WarmMs, WarmStats.TotalHits(), BodyEditMs, BodyEditStats.CompiledModules, ShadowAddMs, ShadowAddStats.CompiledModules)});
	const FString PlanArtifact = CopyArtifactToPlanPerfDir(ArtifactPath, TEXT("perf-module-cache-shadowing.json"));

	AddInfo(FString::Printf(TEXT("[PERF][ModuleCacheShadow] cold=%.2fms warm=%.2fms bodyEdit=%.2fms symbolAdd=%.2fms artifact=%s"),
		ColdMs, WarmMs, BodyEditMs, ShadowAddMs, *PlanArtifact));
	TestTrue(TEXT("ModuleCache shadowing metrics artifact written"), IFileManager::Get().FileExists(*PlanArtifact));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptPreprocessorThroughputPerformanceTest,
	"Angelscript.Perf.PreprocessorThroughputNoProcessImports",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptPreprocessorThroughputPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace AngelscriptAutoImportPerf_Private;

	constexpr int32 FileCount = 200;
	TArray<TPair<FString, FString>> SourceSpecs;
	SourceSpecs.Reserve(FileCount);
	for (int32 i = 0; i < FileCount; ++i)
	{
		const FString VirtualPath = FString::Printf(TEXT("/Angelscript/Memory/PerfPreproc/File_%03d.as"), i);
		const FString Code = FString::Printf(
			TEXT("// Benchmark file %03d without legacy import statements\n"
			     "enum EPreprocKind_%03d { First = 0, Second = 1 }\n"
			     "USTRUCT()\n"
			     "struct FPreprocData_%03d\n"
			     "{\n"
			     "\tUPROPERTY()\n"
			     "\tint Count = %d;\n"
			     "\tUPROPERTY()\n"
			     "\tFString Label = \"Item_%03d\";\n"
			     "}\n"
			     "UCLASS()\n"
			     "class UPreprocActor_%03d : UObject\n"
			     "{\n"
			     "\tUPROPERTY()\n"
			     "\tint Score = %d;\n"
			     "\tUFUNCTION()\n"
			     "\tint Eval(int InVal) const { return InVal + Score; }\n"
			     "}\n"),
			i, i, i, i, i, i, i);
		SourceSpecs.Emplace(VirtualPath, Code);
	}

	TArray<double> SamplesMs;
	constexpr int32 Iterations = 5;
	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		FAngelscriptPreprocessorContext Ctx;
		Ctx.bDefaultFunctionBlueprintCallable = true;
		Ctx.bScriptFloatIsFloat64 = true;

		TArray<FAngelscriptSource> Sources;
		Sources.Reserve(SourceSpecs.Num());
		TArray<FAngelscriptRawModuleBuildInput> RawInputs;
		RawInputs.Reserve(SourceSpecs.Num());
		for (const TPair<FString, FString>& Spec : SourceSpecs)
		{
			FAngelscriptSource Src = FAngelscriptSource::FromMemorySource(Spec.Key, Spec.Value);
			Src.RelativeFilename = Spec.Key;
			Src.AbsoluteFilename = Spec.Key;
			Sources.Add(MoveTemp(Src));
		}
		for (const FAngelscriptSource& Src : Sources)
		{
			RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Src, false });
		}

		const double T0 = FPlatformTime::Seconds();
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		FString ShellError;
		bool bOk = FAngelscriptSinglePassASTLowering::BuildRawModuleShells(RawInputs, nullptr, Modules, ShellError, &Ctx);
		if (bOk)
		{
			const TMap<FString, bool> FlagMap = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(Ctx);
			auto TypeContext = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(asSTypeContextOptions{});
			TArray<TUniquePtr<asCBuilder>> Builders;
			Builders.Reserve(Modules.Num());
			TArray<FAngelscriptSinglePassModuleUnit> Units;
			Units.Reserve(Modules.Num());
			for (const TSharedRef<FAngelscriptModuleDesc>& Mod : Modules)
			{
				if (Mod->Code.IsEmpty() || !Mod->Code[0].PrebuiltUtf8Source.IsValid()) continue;
				asSBuilderOptions Opts;
				Opts.StableScope = TEXT("perf-single-pass:") + Mod->ModuleName;
				Opts.TypeContext = TypeContext;
				Opts.PreprocessorFlags = FlagMap;
				TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> BuilderSources;
				BuilderSources.Add(Mod->Code[0].PrebuiltUtf8Source.ToSharedRef());
				TUniquePtr<asCBuilder> Builder = MakeUnique<asCBuilder>(BuilderSources, Opts);
				if (!Builder->RunThrough(asEBuilderStage::DeclarationsCollected))
				{
					bOk = false;
					break;
				}
				FAngelscriptSinglePassModuleUnit& Unit = Units.AddDefaulted_GetRef();
				Unit.Module = &Mod.Get();
				Unit.Builder = Builder.Get();
				Unit.RelativeFilename = Mod->Code[0].RelativeFilename;
				Unit.AbsoluteFilename = Mod->Code[0].AbsoluteFilename;
				Builders.Add(MoveTemp(Builder));
			}
			if (bOk)
			{
				FString LowerError;
				bOk = FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(Ctx, nullptr, Units, LowerError);
			}
		}
		const double ElapsedMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		if (!TestTrue(TEXT("Single-pass AST lowering succeeded on 200 files"), bOk))
		{
			return false;
		}
		SamplesMs.Add(ElapsedMs);
	}

	const double MedianMs = ComputeMedian(SamplesMs);
	const double FilesPerSec = MedianMs > 0.0 ? (static_cast<double>(FileCount) / (MedianMs / 1000.0)) : 0.0;

	TArray<FAngelscriptPerformanceMetric> Metrics = {
		{TEXT("preprocessor_200files_ms"), SamplesMs, MedianMs, TEXT("ms"), TEXT("FAngelscriptSinglePassASTLowering::LowerAndProjectBatch")},
		{TEXT("preprocessor_200files_throughput"), {FilesPerSec}, FilesPerSec, TEXT("files/sec"), TEXT("FileCount/MedianSec")},
	};
	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("preprocessor-throughput-no-process-imports"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		{FString::Printf(TEXT("200 files (5 iterations): median=%.2fms throughput=%.1f files/sec"), MedianMs, FilesPerSec)});
	const FString PlanArtifact = CopyArtifactToPlanPerfDir(ArtifactPath, TEXT("perf-preprocessor-throughput.json"));

	AddInfo(FString::Printf(TEXT("[PERF][Preprocessor] 200 files: median=%.2fms (%.1f files/sec) artifact=%s"),
		MedianMs, FilesPerSec, *PlanArtifact));
	TestTrue(TEXT("Preprocessor throughput metrics artifact written"), IFileManager::Get().FileExists(*PlanArtifact));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptPreprocessorParallelThroughputPerformanceTest,
	"Angelscript.Perf.PreprocessorThroughputParallelComparison",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptPreprocessorParallelThroughputPerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace AngelscriptAutoImportPerf_Private;

	const TArray<int32> Counts = { 200, 500 };
	TArray<FAngelscriptPerformanceMetric> Metrics;
	TArray<FString> Notes;

	FAngelscriptThreadingOptions ParallelOpt;
	ParallelOpt.bEnableThreading = true;
	ParallelOpt.bParallelPreprocess = true;

	for (const int32 FileCount : Counts)
	{
		TArray<TPair<FString, FString>> SourceSpecs;
		SourceSpecs.Reserve(FileCount);
		for (int32 i = 0; i < FileCount; ++i)
		{
			const FString Code = FString::Printf(TEXT(
				"UCLASS()\n"
				"class UParPerfCls_%04d : UObject\n"
				"{\n"
				"\tUPROPERTY()\n"
				"\tint Value_%04d = %d;\n\n"
				"\tUFUNCTION(BlueprintEvent)\n"
				"\tint OnEval_%04d(int X) { return X + Value_%04d; }\n\n"
				"\tUFUNCTION()\n"
				"\tint Compute(const TArray<int>& Nums)\n"
				"\t{\n"
				"\t\tint Acc = 0;\n"
				"\t\tfor (int N : Nums) { Acc += N; }\n"
				"\t\tFName Tag = FName(\"PerfTag_%04d\");\n"
				"\t\tFString Msg = FString::Format(\"Acc={}\", Acc);\n"
				"\t\treturn Acc + Value_%04d;\n"
				"\t}\n"
				"}\n"),
				i, i, i, i, i, i, i);
			SourceSpecs.Emplace(FString::Printf(TEXT("/Angelscript/Memory/ParPerf/ParPerf_%04d.as"), i), Code);
		}

		auto MeasureMode = [&](const FAngelscriptThreadingOptions& Opt, TArray<double>& OutSamples, uint64& OutCombinedHash) -> bool
		{
			constexpr int32 Iterations = 3;
			OutCombinedHash = 0;
			for (int32 Iter = 0; Iter < Iterations; ++Iter)
			{
				TMap<FName, int32> NameMap;
				FAngelscriptPreprocessorContext Ctx;
				Ctx.bDefaultFunctionBlueprintCallable = true;
				Ctx.bScriptFloatIsFloat64 = true;
				Ctx.ThreadingOptions = Opt;
				Ctx.ClassLookup = [](const FString&, TSharedPtr<FAngelscriptModuleDesc>*) { return TSharedPtr<FAngelscriptClassDesc>(); };
				Ctx.StaticNameInterner = [&NameMap](const FName& Name) -> int32
				{
					if (const int32* Found = NameMap.Find(Name)) return *Found;
					const int32 Idx = NameMap.Num();
					NameMap.Add(Name, Idx);
					return Idx;
				};

				TArray<FAngelscriptSource> Sources;
				Sources.Reserve(SourceSpecs.Num());
				TArray<FAngelscriptRawModuleBuildInput> RawInputs;
				RawInputs.Reserve(SourceSpecs.Num());
				for (const TPair<FString, FString>& Spec : SourceSpecs)
				{
					FAngelscriptSource Src = FAngelscriptSource::FromMemorySource(Spec.Key, Spec.Value);
					Src.RelativeFilename = Spec.Key;
					Src.AbsoluteFilename = Spec.Key;
					Sources.Add(MoveTemp(Src));
				}
				for (const FAngelscriptSource& Src : Sources)
				{
					RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Src, false });
				}

				const double T0 = FPlatformTime::Seconds();
				TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
				FString ShellError;
				bool bOk = FAngelscriptSinglePassASTLowering::BuildRawModuleShells(RawInputs, nullptr, Modules, ShellError, &Ctx);
				if (bOk)
				{
					const TMap<FString, bool> FlagMap = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(Ctx);
					auto TypeContext = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(asSTypeContextOptions{});
					TArray<TUniquePtr<asCBuilder>> Builders;
					Builders.Reserve(Modules.Num());
					TArray<FAngelscriptSinglePassModuleUnit> Units;
					Units.Reserve(Modules.Num());
					for (const TSharedRef<FAngelscriptModuleDesc>& Mod : Modules)
					{
						if (Mod->Code.IsEmpty() || !Mod->Code[0].PrebuiltUtf8Source.IsValid()) continue;
						asSBuilderOptions Opts;
						Opts.StableScope = TEXT("perf-single-pass-par:") + Mod->ModuleName;
						Opts.TypeContext = TypeContext;
						Opts.PreprocessorFlags = FlagMap;
						TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> BuilderSources;
						BuilderSources.Add(Mod->Code[0].PrebuiltUtf8Source.ToSharedRef());
						TUniquePtr<asCBuilder> Builder = MakeUnique<asCBuilder>(BuilderSources, Opts);
						if (!Builder->RunThrough(asEBuilderStage::DeclarationsCollected))
						{
							bOk = false;
							break;
						}
						FAngelscriptSinglePassModuleUnit& Unit = Units.AddDefaulted_GetRef();
						Unit.Module = &Mod.Get();
						Unit.Builder = Builder.Get();
						Unit.RelativeFilename = Mod->Code[0].RelativeFilename;
						Unit.AbsoluteFilename = Mod->Code[0].AbsoluteFilename;
						Builders.Add(MoveTemp(Builder));
					}
					if (bOk)
					{
						FString LowerError;
						bOk = FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(Ctx, nullptr, Units, LowerError);
					}
				}
				const double ElapsedMs = (FPlatformTime::Seconds() - T0) * 1000.0;
				if (!TestTrue(FString::Printf(TEXT("Single-pass lower %d files succeeded"), FileCount), bOk))
				{
					return false;
				}
				OutSamples.Add(ElapsedMs);
				if (Iter == 0)
				{
					for (const TSharedRef<FAngelscriptModuleDesc>& Mod : Modules)
					{
						OutCombinedHash ^= Mod->CodeHash;
					}
				}
			}
			return true;
		};

		TArray<double> SerialSamples, ParallelSamples;
		uint64 SerialHash = 0, ParallelHash = 0;
		if (!MeasureMode(FAngelscriptThreadingOptions::ForceSingleThreaded(), SerialSamples, SerialHash)
			|| !MeasureMode(ParallelOpt, ParallelSamples, ParallelHash))
		{
			return false;
		}
		TestEqual(FString::Printf(TEXT("%d files combined CodeHash matches serial vs parallel"), FileCount), ParallelHash, SerialHash);

		const double SerialMed = ComputeMedian(SerialSamples);
		const double ParallelMed = ComputeMedian(ParallelSamples);
		const double Speedup = ParallelMed > 0.0 ? (SerialMed / ParallelMed) : 0.0;
		const double SerialFps = SerialMed > 0.0 ? (FileCount / (SerialMed / 1000.0)) : 0.0;
		const double ParallelFps = ParallelMed > 0.0 ? (FileCount / (ParallelMed / 1000.0)) : 0.0;

		Metrics.Add({FString::Printf(TEXT("preprocess_%d_serial_ms"), FileCount), SerialSamples, SerialMed, TEXT("ms"), TEXT("FAngelscriptSinglePassASTLowering(serial)")});
		Metrics.Add({FString::Printf(TEXT("preprocess_%d_parallel_ms"), FileCount), ParallelSamples, ParallelMed, TEXT("ms"), TEXT("FAngelscriptSinglePassASTLowering(parallel)")});
		Metrics.Add({FString::Printf(TEXT("preprocess_%d_speedup"), FileCount), {Speedup}, Speedup, TEXT("ratio"), TEXT("Serial/Parallel")});
		Notes.Add(FString::Printf(TEXT("%d files: serial=%.2fms (%.0f files/s) parallel=%.2fms (%.0f files/s) speedup=%.2fx"),
			FileCount, SerialMed, SerialFps, ParallelMed, ParallelFps, Speedup));
	}

	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("parallel-unreal-preprocessor-throughput"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		Notes);
	const FString PlanPerfDir = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Saved"), TEXT("AgentTemp"), TEXT("parallel-unreal-preprocessor")));
	IFileManager::Get().MakeDirectory(*PlanPerfDir, true);
	const FString PlanArtifact = FPaths::Combine(PlanPerfDir, TEXT("perf-preprocess-200-500.json"));
	IFileManager::Get().Copy(*PlanArtifact, *ArtifactPath);

	for (const FString& Note : Notes)
	{
		AddInfo(TEXT("[PERF][ParallelPreprocess] ") + Note);
	}
	TestTrue(TEXT("Parallel preprocessor benchmark artifact written"), IFileManager::Get().FileExists(*PlanArtifact));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAsyncModuleCachePersistencePerformanceTest,
	"Angelscript.Perf.AsyncModuleCachePersistenceLatency",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::PerfFilter)

bool FAngelscriptAsyncModuleCachePersistencePerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace AngelscriptAutoImportPerf_Private;
	using namespace UE::Angelscript::ModuleCache;

	const FCompatFingerprint Compat = FModuleCacheStore::ComputeCompatFingerprint({});

	auto MakeRealisticArtifacts = [](int32 Count, uint8 RevByte) -> TArray<FModuleCacheArtifact>
	{
		TArray<FModuleCacheArtifact> Out;
		Out.Reserve(Count);
		for (int32 i = 0; i < Count; ++i)
		{
			FModuleCacheArtifact Art;
			Art.Header.ModuleName = FString::Printf(TEXT("AsyncBenchMod_%04d"), i);
			Art.ModuleDescBytes.SetNumZeroed(1024);
			Art.DefinitionsBytes.SetNumZeroed(4096);
			Art.ByteCodeImageBytes.SetNumZeroed(8192);
			Art.ModuleDescBytes[0] = RevByte;
			Art.DefinitionsBytes[0] = static_cast<uint8>(i & 0xFF);
			Art.ByteCodeImageBytes[0] = RevByte;
			Out.Add(MoveTemp(Art));
		}
		return Out;
	};

	const TArray<int32> ModuleCounts = { 100, 250, 500 };
	TArray<FAngelscriptPerformanceMetric> Metrics;
	TArray<FString> Notes;

	// 1. Cold-start persistence main-thread latency: 100 / 250 / 500 modules (sync CommitOverlayBatch vs async Enqueue)
	for (const int32 TotalModules : ModuleCounts)
	{
		TArray<double> SyncSamples, AsyncSamples;
		constexpr int32 Iterations = 5;
		for (int32 Iter = 0; Iter < Iterations; ++Iter)
		{
			const FString SyncOverlay = CreateTempDir(*FString::Printf(TEXT("perf-cache-sync-%d-%d"), TotalModules, Iter));
			const FString AsyncOverlay = CreateTempDir(*FString::Printf(TEXT("perf-cache-async-%d-%d"), TotalModules, Iter));
			ON_SCOPE_EXIT
			{
				IFileManager::Get().DeleteDirectory(*SyncOverlay, false, true);
				IFileManager::Get().DeleteDirectory(*AsyncOverlay, false, true);
			};

			FModuleCacheStoreConfig SyncCfg{ SyncOverlay, FString(), Compat, true };
			FModuleCacheStoreConfig AsyncCfg{ AsyncOverlay, FString(), Compat, true };

			TSharedRef<FAsyncModuleCacheWriter, ESPMode::ThreadSafe> SyncWriter = MakeShared<FAsyncModuleCacheWriter, ESPMode::ThreadSafe>();
			FModuleCacheWriteBatch SyncBatch;
			SyncBatch.StoreConfig = SyncCfg;
			SyncBatch.UpdatedArtifacts = MakeRealisticArtifacts(TotalModules, 0x11);
			const double S0 = FPlatformTime::Seconds();
			SyncWriter->Enqueue(MoveTemp(SyncBatch), /*bSynchronous=*/ true);
			SyncSamples.Add((FPlatformTime::Seconds() - S0) * 1000.0);

			TSharedRef<FAsyncModuleCacheWriter, ESPMode::ThreadSafe> AsyncWriter = MakeShared<FAsyncModuleCacheWriter, ESPMode::ThreadSafe>();
			FModuleCacheWriteBatch AsyncBatch;
			AsyncBatch.StoreConfig = AsyncCfg;
			AsyncBatch.UpdatedArtifacts = MakeRealisticArtifacts(TotalModules, 0x22);
			const double A0 = FPlatformTime::Seconds();
			AsyncWriter->Enqueue(MoveTemp(AsyncBatch), /*bSynchronous=*/ false);
			AsyncSamples.Add((FPlatformTime::Seconds() - A0) * 1000.0);
			AsyncWriter->Flush();

			// Verify disk consistency on the last iteration
			if (Iter == Iterations - 1)
			{
				FModuleCacheStore Reader(AsyncCfg);
				FModuleCacheArtifact CheckArt;
				TestTrue(TEXT("Async cold-start artifact readable after Flush"), Reader.ReadArtifact(TEXT("AsyncBenchMod_0000"), CheckArt));
				TestTrue(TEXT("Async cold-start artifact tag matches"), !CheckArt.ModuleDescBytes.IsEmpty() && CheckArt.ModuleDescBytes[0] == 0x22);
			}
		}

		const double SyncMed = ComputeMedian(SyncSamples);
		const double AsyncMed = ComputeMedian(AsyncSamples);
		const double Speedup = AsyncMed > 0.0 ? (SyncMed / AsyncMed) : 0.0;
		TestTrue(FString::Printf(TEXT("Cold %d modules async main-thread enqueue (%.3fms) < sync write (%.3fms)"), TotalModules, AsyncMed, SyncMed), AsyncMed < SyncMed);

		Metrics.Add({FString::Printf(TEXT("cold_%d_persist_sync_ms"), TotalModules), SyncSamples, SyncMed, TEXT("ms"), TEXT("FAsyncModuleCacheWriter::Enqueue(sync)")});
		Metrics.Add({FString::Printf(TEXT("cold_%d_persist_async_ms"), TotalModules), AsyncSamples, AsyncMed, TEXT("ms"), TEXT("FAsyncModuleCacheWriter::Enqueue(async)")});
		Metrics.Add({FString::Printf(TEXT("cold_%d_persist_speedup"), TotalModules), {Speedup}, Speedup, TEXT("ratio"), TEXT("Sync/Async")});
		Notes.Add(FString::Printf(TEXT("cold %d modules main-thread persist: sync=%.3fms async=%.3fms speedup=%.1fx"), TotalModules, SyncMed, AsyncMed, Speedup));
	}

	// 2. Single-file (1 mod) and multi-file (20 mods) HotReload main-thread persistence latency on a 500-module overlay
	for (const int32 ReloadCount : TArray<int32>{ 1, 20 })
	{
		const FString SyncOverlay = CreateTempDir(*FString::Printf(TEXT("perf-hr-sync-%d"), ReloadCount));
		const FString AsyncOverlay = CreateTempDir(*FString::Printf(TEXT("perf-hr-async-%d"), ReloadCount));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SyncOverlay, false, true);
			IFileManager::Get().DeleteDirectory(*AsyncOverlay, false, true);
		};

		FModuleCacheStoreConfig SyncCfg{ SyncOverlay, FString(), Compat, true };
		FModuleCacheStoreConfig AsyncCfg{ AsyncOverlay, FString(), Compat, true };

		// Seed 500-module overlay packs first
		FModuleCacheStore(SyncCfg).CommitOverlayBatch(MakeRealisticArtifacts(500, 0x01), {});
		FModuleCacheStore(AsyncCfg).CommitOverlayBatch(MakeRealisticArtifacts(500, 0x01), {});

		TSharedRef<FAsyncModuleCacheWriter, ESPMode::ThreadSafe> SyncWriter = MakeShared<FAsyncModuleCacheWriter, ESPMode::ThreadSafe>();
		TSharedRef<FAsyncModuleCacheWriter, ESPMode::ThreadSafe> AsyncWriter = MakeShared<FAsyncModuleCacheWriter, ESPMode::ThreadSafe>();

		TArray<double> SyncSamples, AsyncSamples;
		constexpr int32 Iterations = 5;
		for (int32 Iter = 0; Iter < Iterations; ++Iter)
		{
			const uint8 Rev = static_cast<uint8>(0x30 + Iter);
			FModuleCacheWriteBatch SyncBatch;
			SyncBatch.StoreConfig = SyncCfg;
			SyncBatch.UpdatedArtifacts = MakeRealisticArtifacts(ReloadCount, Rev);
			const double S0 = FPlatformTime::Seconds();
			SyncWriter->Enqueue(MoveTemp(SyncBatch), /*bSynchronous=*/ true);
			SyncSamples.Add((FPlatformTime::Seconds() - S0) * 1000.0);

			FModuleCacheWriteBatch AsyncBatch;
			AsyncBatch.StoreConfig = AsyncCfg;
			AsyncBatch.UpdatedArtifacts = MakeRealisticArtifacts(ReloadCount, Rev);
			const double A0 = FPlatformTime::Seconds();
			AsyncWriter->Enqueue(MoveTemp(AsyncBatch), /*bSynchronous=*/ false);
			AsyncSamples.Add((FPlatformTime::Seconds() - A0) * 1000.0);
			AsyncWriter->Flush();
		}

		// Verify post-flush disk consistency reflects the final revision
		FModuleCacheStore Reader(AsyncCfg);
		FModuleCacheArtifact LastArt;
		const FString CheckName = FString::Printf(TEXT("AsyncBenchMod_%04d"), ReloadCount - 1);
		TestTrue(TEXT("HotReload artifact readable after Flush"), Reader.ReadArtifact(CheckName, LastArt));
		TestEqual(TEXT("HotReload artifact reflects final revision"), int32(LastArt.ModuleDescBytes.IsEmpty() ? 0 : LastArt.ModuleDescBytes[0]), int32(0x30 + Iterations - 1));

		const double SyncMed = ComputeMedian(SyncSamples);
		const double AsyncMed = ComputeMedian(AsyncSamples);
		const double Speedup = AsyncMed > 0.0 ? (SyncMed / AsyncMed) : 0.0;
		TestTrue(FString::Printf(TEXT("HotReload %d-file async enqueue (%.3fms) < sync commit (%.3fms)"), ReloadCount, AsyncMed, SyncMed), AsyncMed < SyncMed);

		Metrics.Add({FString::Printf(TEXT("hotreload_%dmod_sync_ms"), ReloadCount), SyncSamples, SyncMed, TEXT("ms"), TEXT("FAsyncModuleCacheWriter::Enqueue(sync)")});
		Metrics.Add({FString::Printf(TEXT("hotreload_%dmod_async_ms"), ReloadCount), AsyncSamples, AsyncMed, TEXT("ms"), TEXT("FAsyncModuleCacheWriter::Enqueue(async)")});
		Metrics.Add({FString::Printf(TEXT("hotreload_%dmod_speedup"), ReloadCount), {Speedup}, Speedup, TEXT("ratio"), TEXT("Sync/Async")});
		Notes.Add(FString::Printf(TEXT("hotreload %d file(s) on 500-mod overlay: sync=%.3fms async=%.3fms speedup=%.1fx"), ReloadCount, SyncMed, AsyncMed, Speedup));
	}

	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("async-module-cache-persistence"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		Notes);
	const FString PlanPerfDir = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Saved"), TEXT("AgentTemp"), TEXT("async-module-cache-persistence")));
	IFileManager::Get().MakeDirectory(*PlanPerfDir, true);
	const FString PlanArtifact = FPaths::Combine(PlanPerfDir, TEXT("perf-async-cache-persistence.json"));
	IFileManager::Get().Copy(*PlanArtifact, *ArtifactPath);

	for (const FString& Note : Notes)
	{
		AddInfo(TEXT("[PERF][AsyncCache] ") + Note);
	}
	TestTrue(TEXT("Async cache persistence benchmark artifact written"), IFileManager::Get().FileExists(*PlanArtifact));
	return !HasAnyErrors();
}
#endif
