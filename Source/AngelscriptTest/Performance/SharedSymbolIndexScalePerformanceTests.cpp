#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "Framework/Performance/PerformanceTestUtils.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "as_builder.h"
#include "frontend/Compile/as_shared_symbol_index.h"

namespace AngelscriptSharedSymbolIndexScalePerf_Private
{
	FString GetPlanDir()
	{
		const FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Saved"), TEXT("AgentTemp"), TEXT("shared-symbol-index")));
		IFileManager::Get().MakeDirectory(*Dir, true);
		return Dir;
	}

	FString CreateCrossModuleScaleCorpus(int32 TotalModules)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/perf-shared-index-scale") / Id);
		IFileManager::Get().MakeDirectory(*Root, true);

		const int32 ProviderCount = FMath::Max(1, TotalModules / 2);
		const int32 ConsumerCount = FMath::Max(1, TotalModules - ProviderCount);

		for (int32 i = 0; i < ProviderCount; ++i)
		{
			const FString Code = FString::Printf(
				TEXT("enum ESharedScaleKind_%03d { KindA = %d, KindB = %d }\n"
				     "struct FSharedScaleData_%03d { int Value = %d; }\n"
				     "int SharedScaleCompute_%03d(int X) { return X + %d; }\n"),
				i, i, i + 1, i, i * 3, i, i + 7);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("Z_SharedScaleProv_%03d.as"), i)));
		}

		for (int32 i = 0; i < ConsumerCount; ++i)
		{
			const int32 P0 = i % ProviderCount;
			const int32 P1 = (i + 1) % ProviderCount;
			const FString Code = FString::Printf(
				TEXT("int SharedScaleCons_%03d(int X)\n"
				     "{\n"
				     "\tFSharedScaleData_%03d D;\n"
				     "\tint K = int(ESharedScaleKind_%03d::KindA);\n"
				     "\treturn SharedScaleCompute_%03d(X + D.Value + K) + SharedScaleCompute_%03d(X);\n"
				     "}\n"),
				i, P0, P0, P0, P1);
			FFileHelper::SaveStringToFile(Code, *(Root / FString::Printf(TEXT("A_SharedScaleCons_%03d.as"), i)));
		}

		return Root;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptSharedSymbolIndexScalePerformanceTest,
	"Angelscript.UnitTest.Performance.SharedSymbolIndexScale100_250_500",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptSharedSymbolIndexScalePerformanceTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptPerformanceTestUtils;
	using namespace AngelscriptSharedSymbolIndexScalePerf_Private;

	IConsoleVariable* WorkerCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Compiler.WorkerCount"));
	if (!TestNotNull(TEXT("as.Compiler.WorkerCount exists"), WorkerCVar))
	{
		return false;
	}
	const int32 SavedWorkers = WorkerCVar->GetInt();
	ON_SCOPE_EXIT { WorkerCVar->Set(SavedWorkers, ECVF_SetByCode); };

	const TArray<int32> ModuleCounts = { 100, 250, 500 };
	TArray<FAngelscriptPerformanceMetric> Metrics;
	TArray<FString> Notes;

	TMap<int32, double> Median1WByCount;
	TMap<int32, double> Median4WByCount;

	for (const int32 Count : ModuleCounts)
	{
		const FString Root = CreateCrossModuleScaleCorpus(Count);
		ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root, false, true); };

		auto Measure = [&](int32 Workers, TArray<double>& OutSamples) -> bool
		{
			WorkerCVar->Set(Workers, ECVF_SetByCode);
			constexpr int32 Iterations = 2;
			for (int32 Iter = 0; Iter < Iterations; ++Iter)
			{
				FAngelscriptEngine Engine;
				FAngelscriptEngineStartupRequest Request;
				Request.bHostModulesReady = true;
				Request.bEngineInitialized = true;
				Request.bEnableModuleCache = false;
				Request.SourceRoots.Add(Root);
				Request.ScriptPackageName = TEXT("/Script/ASPerfSharedIdx_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);

				const double T0 = FPlatformTime::Seconds();
				Engine.Start(Request);
				const double ElapsedMs = (FPlatformTime::Seconds() - T0) * 1000.0;
				const bool bOk = Engine.IsReady() && Engine.GetPublishedModuleCount() == Count;
				if (!bOk)
				{
					AddError(FString::Printf(TEXT("SharedSymbolIndexScale Count=%d Workers=%d Iter=%d failed (published=%d): %s"),
						Count, Workers, Iter, Engine.GetPublishedModuleCount(), *Engine.GetDiagnostic()));
					Engine.Stop();
					return false;
				}
				Engine.Stop();
				OutSamples.Add(ElapsedMs);
			}
			return true;
		};

		TArray<double> Samples1W, Samples4W;
		if (!Measure(1, Samples1W) || !Measure(4, Samples4W))
		{
			return false;
		}

		const double Med1 = ComputeMedian(Samples1W);
		const double Med4 = ComputeMedian(Samples4W);
		const double Speedup = Med4 > 0.0 ? (Med1 / Med4) : 0.0;
		Median1WByCount.Add(Count, Med1);
		Median4WByCount.Add(Count, Med4);

		Metrics.Add({ FString::Printf(TEXT("shared_index_cold_%d_mod_1w"), Count), Samples1W, Med1, TEXT("ms"), TEXT("FAngelscriptEngine::Start") });
		Metrics.Add({ FString::Printf(TEXT("shared_index_cold_%d_mod_4w"), Count), Samples4W, Med4, TEXT("ms"), TEXT("FAngelscriptEngine::Start") });
		Metrics.Add({ FString::Printf(TEXT("shared_index_speedup_%d_mod"), Count), { Speedup }, Speedup, TEXT("ratio"), TEXT("Med1/Med4") });

		const FString Note = FString::Printf(TEXT("%d modules: 1w=%.2fms 4w=%.2fms speedup=%.2fx"), Count, Med1, Med4, Speedup);
		Notes.Add(Note);
		AddInfo(FString::Printf(TEXT("[PERF][SharedSymbolIndexScale] %s"), *Note));
	}

	const double Ratio500Over100_1W = Median1WByCount[100] > 0.0 ? (Median1WByCount[500] / Median1WByCount[100]) : 0.0;
	const double Ratio500Over100_4W = Median4WByCount[100] > 0.0 ? (Median4WByCount[500] / Median4WByCount[100]) : 0.0;
	Metrics.Add({ TEXT("scaling_ratio_500_over_100_1w"), { Ratio500Over100_1W }, Ratio500Over100_1W, TEXT("ratio"), TEXT("Med500_1w/Med100_1w") });
	Metrics.Add({ TEXT("scaling_ratio_500_over_100_4w"), { Ratio500Over100_4W }, Ratio500Over100_4W, TEXT("ratio"), TEXT("Med500_4w/Med100_4w") });
	Notes.Add(FString::Printf(TEXT("500/100 scaling ratio: 1w=%.2fx 4w=%.2fx (target <= 6.5x)"), Ratio500Over100_1W, Ratio500Over100_4W));
	AddInfo(FString::Printf(TEXT("[PERF][SharedSymbolIndexScale] 500/100 ratio: 1w=%.2fx 4w=%.2fx"), Ratio500Over100_1W, Ratio500Over100_4W));

	// Measure per-module DeclarationsCollected mounting cost directly against 100 vs 500 indexed sets
	{
		auto TypeContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
		AS_NAMESPACE_QUALIFIER asCSharedSymbolIndex SharedIndex(TypeContext);
		TArray<TUniquePtr<AS_NAMESPACE_QUALIFIER asCBuilder>> Builders;
		double MountAt100Us = 0.0;
		double MountAt500Us = 0.0;

		auto MeasureMountUs = [&](const TSharedRef<const AS_NAMESPACE_QUALIFIER asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>& Snap) -> double
		{
			TArray<double> MountSamplesUs;
			const FString Code = TEXT("int Probe() { return ProbeFn_000(1); }\n");
			const FTCHARToUTF8 Utf8(*Code);
			for (int32 Iter = 0; Iter < 10; ++Iter)
			{
				TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Srcs;
				Srcs.Add(MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(TEXT("Probe.as"), FUtf8String(Utf8.Get(), Utf8.Length())));
				AS_NAMESPACE_QUALIFIER asSBuilderOptions Opts;
				Opts.StableScope = TEXT("mount-probe");
				Opts.TypeContext = TypeContext;
				Opts.SharedSymbolIndex = Snap;
				AS_NAMESPACE_QUALIFIER asCBuilder ProbeBuilder(Srcs, Opts);
				ProbeBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed);
				const double T0 = FPlatformTime::Seconds();
				ProbeBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected);
				MountSamplesUs.Add((FPlatformTime::Seconds() - T0) * 1e6);
			}
			return ComputeMedian(MountSamplesUs);
		};

		for (int32 i = 0; i < 500; ++i)
		{
			const FString Code = FString::Printf(TEXT("struct FProbe_%03d { int X = %d; } int ProbeFn_%03d(int A) { return A + %d; }\n"), i, i, i, i);
			const FTCHARToUTF8 Utf8(*Code);
			TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Srcs;
			Srcs.Add(MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(FString::Printf(TEXT("Probe_%03d.as"), i), FUtf8String(Utf8.Get(), Utf8.Length())));
			AS_NAMESPACE_QUALIFIER asSBuilderOptions Opts;
			Opts.StableScope = FString::Printf(TEXT("probe:%03d"), i);
			Opts.TypeContext = TypeContext;
			auto B = MakeUnique<AS_NAMESPACE_QUALIFIER asCBuilder>(Srcs, Opts);
			if (!TestTrue(TEXT("Probe provider builds"), B->RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)))
			{
				return false;
			}
			SharedIndex.AppendDefinitions(B->GetDefinitions());
			Builders.Add(MoveTemp(B));
			if (i == 99) MountAt100Us = MeasureMountUs(SharedIndex.FreezeSnapshot());
			if (i == 499) MountAt500Us = MeasureMountUs(SharedIndex.FreezeSnapshot());
		}

		Metrics.Add({ TEXT("declarations_collected_mount_100_sets_us"), { MountAt100Us }, MountAt100Us, TEXT("us"), TEXT("asCBuilder::DeclarationsCollected") });
		Metrics.Add({ TEXT("declarations_collected_mount_500_sets_us"), { MountAt500Us }, MountAt500Us, TEXT("us"), TEXT("asCBuilder::DeclarationsCollected") });
		Notes.Add(FString::Printf(TEXT("DeclarationsCollected mount: 100 sets=%.1fus, 500 sets=%.1fus"), MountAt100Us, MountAt500Us));
		AddInfo(FString::Printf(TEXT("[PERF][SharedSymbolIndexMount] 100 sets=%.1fus, 500 sets=%.1fus"), MountAt100Us, MountAt500Us));
	}

	const FString ArtifactPath = WritePerformanceMetricsArtifact(
		TEXT("shared-symbol-index-scale-100-250-500"),
		TEXT("Angelscript.UnitTest.Performance"),
		Metrics,
		Notes);
	const FString PlanArtifact = FPaths::Combine(GetPlanDir(), TEXT("perf-scale-100-250-500.json"));
	IFileManager::Get().Copy(*PlanArtifact, *ArtifactPath, true, true);

	TestTrue(TEXT("Scale perf artifact written"), IFileManager::Get().FileExists(*PlanArtifact));
	TestTrue(
		FString::Printf(TEXT("500-vs-100 4-worker scaling ratio (%.2fx) should be <= 6.5x"), Ratio500Over100_4W),
		Ratio500Over100_4W <= 6.5);
	return !HasAnyErrors();
}
#endif
