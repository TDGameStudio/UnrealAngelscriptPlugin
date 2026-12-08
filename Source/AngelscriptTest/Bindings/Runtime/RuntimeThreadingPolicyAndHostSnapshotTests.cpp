#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Async/Async.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindWriteWorkers.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "frontend/Unreal/AngelscriptFrontendContext.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_definitions.h"
#include "frontend/AST/as_type_context.h"
#include "EndAngelscriptHeaders.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptThreadingMasterSwitchTest,
	"Angelscript.UnitTest.Threading.MasterSwitchOverridesStageSwitches",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptThreadingMasterSwitchTest::RunTest(const FString& Parameters)
{
	FAngelscriptThreadingOptions ForcedSingle = FAngelscriptThreadingOptions::ForceSingleThreaded();
	TestFalse(TEXT("ForceSingleThreaded disables threading"), FAngelscriptThreadingPolicy::IsThreadingEnabled(&ForcedSingle));
	TestFalse(TEXT("ForceSingleThreaded disables parallel bind prepare"), FAngelscriptThreadingPolicy::ShouldParallelBindPrepare(&ForcedSingle));
	TestEqual(TEXT("ForceSingleThreaded sets bind write workers to 1"), FAngelscriptThreadingPolicy::ResolveBindWriteWorkerCount(&ForcedSingle), 1);
	TestFalse(TEXT("ForceSingleThreaded disables parallel preprocess"), FAngelscriptThreadingPolicy::ShouldParallelPreprocess(&ForcedSingle));
	TestEqual(TEXT("ForceSingleThreaded sets compiler worker count to 1"), FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount(&ForcedSingle), 1);
	TestFalse(TEXT("ForceSingleThreaded disables async hot reload"), FAngelscriptThreadingPolicy::ShouldUseAsyncHotReload(&ForcedSingle));

	// Verify CVar master switch overrides enabled sub-stage CVars.
	IConsoleVariable* MasterCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Threading.Enabled"));
	if (!TestNotNull(TEXT("as.Threading.Enabled CVar exists"), MasterCVar))
	{
		return false;
	}
	const int32 SavedMaster = MasterCVar->GetInt();
	ON_SCOPE_EXIT
	{
		MasterCVar->Set(SavedMaster, ECVF_SetByCode);
	};

	MasterCVar->Set(0, ECVF_SetByCode);
	TestFalse(TEXT("Master CVar=0 disables parallel bind prepare"), FAngelscriptThreadingPolicy::ShouldParallelBindPrepare());
	TestEqual(TEXT("Master CVar=0 forces bind write workers to 1"), FAngelscriptThreadingPolicy::ResolveBindWriteWorkerCount(), 1);
	TestFalse(TEXT("Master CVar=0 disables parallel preprocess"), FAngelscriptThreadingPolicy::ShouldParallelPreprocess());
	TestEqual(TEXT("Master CVar=0 forces compiler workers to 1"), FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount(), 1);
	TestFalse(TEXT("Master CVar=0 disables async hot reload"), FAngelscriptThreadingPolicy::ShouldUseAsyncHotReload());

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptOffThreadPreprocessorTest,
	"Angelscript.UnitTest.Threading.PreprocessorRunsOffGameThreadWithoutTLS",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptOffThreadPreprocessorTest::RunTest(const FString& Parameters)
{
	TFuture<bool> Future = Async(EAsyncExecution::ThreadPool, []()
	{
		if (IsInGameThread() || FAngelscriptEngine::TryGetCurrentEngine() != nullptr)
		{
			return false;
		}

		FAngelscriptPreprocessorContext Context;
		TArray<FString> CapturedDiagnostics;
		FCriticalSection DiagLock;
		Context.ClassLookup = [](const FString&, TSharedPtr<FAngelscriptModuleDesc>*)
		{
			return TSharedPtr<FAngelscriptClassDesc>();
		};
		Context.DiagnosticSink = [&CapturedDiagnostics, &DiagLock](const FString& File, const FAngelscriptEngine::FDiagnostic& Diag)
		{
			FScopeLock Lock(&DiagLock);
			CapturedDiagnostics.Add(FString::Printf(TEXT("%s:%d %s"), *File, Diag.Row, *Diag.Message));
		};
		Context.StaticNameInterner = [](const FName&)
		{
			return 0;
		};

		auto RunSinglePassOffThread = [](const FAngelscriptPreprocessorContext& Ctx, TConstArrayView<FAngelscriptSource> Sources, TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules) -> bool
		{
			TArray<FAngelscriptRawModuleBuildInput> RawInputs;
			RawInputs.Reserve(Sources.Num());
			for (const FAngelscriptSource& S : Sources) RawInputs.Add(FAngelscriptRawModuleBuildInput{ &S, false });
			FString ShellError;
			if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(RawInputs, nullptr, OutModules, ShellError, &Ctx))
			{
				return false;
			}
			const TMap<FString, bool> FlagMap = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(Ctx);
			auto TypeContext = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(asSTypeContextOptions{});
			TArray<TUniquePtr<asCBuilder>> Builders;
			TArray<FAngelscriptSinglePassModuleUnit> Units;
			for (const TSharedRef<FAngelscriptModuleDesc>& Mod : OutModules)
			{
				if (Mod->Code.IsEmpty() || !Mod->Code[0].PrebuiltUtf8Source.IsValid()) continue;
				asSBuilderOptions Opts;
				Opts.StableScope = TEXT("off-thread-test:") + Mod->ModuleName;
				Opts.TypeContext = TypeContext;
				Opts.PreprocessorFlags = FlagMap;
				TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> BuilderSources;
				BuilderSources.Add(Mod->Code[0].PrebuiltUtf8Source.ToSharedRef());
				TUniquePtr<asCBuilder> Builder = MakeUnique<asCBuilder>(BuilderSources, Opts);
				if (!Builder->RunThrough(asEBuilderStage::DeclarationsCollected))
				{
					return false;
				}
				FAngelscriptSinglePassModuleUnit& Unit = Units.AddDefaulted_GetRef();
				Unit.Module = &Mod.Get();
				Unit.Builder = Builder.Get();
				Unit.RelativeFilename = Mod->Code[0].RelativeFilename;
				Unit.AbsoluteFilename = Mod->Code[0].AbsoluteFilename;
				Builders.Add(MoveTemp(Builder));
			}
			FString LowerError;
			return FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(Ctx, nullptr, Units, LowerError);
		};

		FAngelscriptSource Source = FAngelscriptSource::FromGameFile(TEXT("OffThreadTest.as"), TEXT("OffThreadTest.as"));
		Source.SourceText = FUtf8String(TEXT("UCLASS()\nclass UOffThreadSample : UObject\n{\n\tUFUNCTION()\n\tint Compute(int A) { return A + 1; }\n}\n"));
		Source.bHasSourceText = true;
		TArray<FAngelscriptSource> SingleSource;
		SingleSource.Add(MoveTemp(Source));
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
		if (!RunSinglePassOffThread(Context, SingleSource, Modules))
		{
			return false;
		}
		if (Modules.Num() != 1 || Modules[0]->Classes.Num() != 1 || !CapturedDiagnostics.IsEmpty())
		{
			return false;
		}

		// Per-call ForceSingleThreaded override runs >= 4 files cleanly off-GameThread without mutating CVars.
		FAngelscriptPreprocessorContext SingleCtx = Context;
		SingleCtx.ThreadingOptions = FAngelscriptThreadingOptions::ForceSingleThreaded();
		TArray<FAngelscriptSource> BatchSources;
		for (int32 i = 0; i < 4; ++i)
		{
			FAngelscriptSource S = FAngelscriptSource::FromMemorySource(
				FString::Printf(TEXT("/Angelscript/Memory/OffThread/OffSingle_%d.as"), i),
				FString::Printf(TEXT("int OffSingleFn_%d() { return %d; }\n"), i, i));
			S.RelativeFilename = FString::Printf(TEXT("OffSingle_%d.as"), i);
			S.AbsoluteFilename = S.VirtualPath.ToString();
			BatchSources.Add(MoveTemp(S));
		}
		TArray<TSharedRef<FAngelscriptModuleDesc>> BatchModules;
		return RunSinglePassOffThread(SingleCtx, BatchSources, BatchModules) && BatchModules.Num() == 4;
	});

	TestTrue(TEXT("Preprocessor succeeded on ThreadPool worker without TLS FAngelscriptEngine::Get()"), Future.Get());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptIsolatedHostSnapshotTest,
	"Angelscript.UnitTest.Threading.IsolatedHostSnapshotMatchesSingleAndMultiWorker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptIsolatedHostSnapshotTest::RunTest(const FString& Parameters)
{
	const int32 ProcessCapturesBefore = FAngelscriptBind::GetProcessHostCaptureCountForTesting();

	FAngelscriptBindWriteWorkers::ResetProbe();
	FAngelscriptHostBindOptions SingleOptions;
	SingleOptions.WriteWorkerCount = 1;
	FString SingleDiag;
	TUniquePtr<FAngelscriptIsolatedHostSnapshot> SingleSnapshot =
		FAngelscriptBind::BuildIsolatedHostSnapshot(SingleOptions, SingleDiag);
	if (!TestNotNull(TEXT("Single-worker isolated host snapshot built"), SingleSnapshot.Get()))
	{
		AddError(SingleDiag);
		return false;
	}

	FAngelscriptBindWriteWorkers::ResetProbe();
	FAngelscriptBindWriteWorkers::SetHoldForOverlap(true);
	FAngelscriptHostBindOptions MultiOptions;
	MultiOptions.WriteWorkerCount = 4;
	FString MultiDiag;
	TUniquePtr<FAngelscriptIsolatedHostSnapshot> MultiSnapshot =
		FAngelscriptBind::BuildIsolatedHostSnapshot(MultiOptions, MultiDiag);
	const int32 GlobalWritesDuringMulti = FAngelscriptBindWriteWorkers::GetGlobalWritesDuringActiveWorkers();
	FAngelscriptBindWriteWorkers::ResetProbe();

	if (!TestNotNull(TEXT("Multi-worker isolated host snapshot built"), MultiSnapshot.Get()))
	{
		AddError(MultiDiag);
		return false;
	}

	const asCDefinitions* SingleDefs = SingleSnapshot->GetSharedDefinitions();
	const asCDefinitions* MultiDefs = MultiSnapshot->GetSharedDefinitions();
	if (!TestNotNull(TEXT("Single definitions present"), SingleDefs)
		|| !TestNotNull(TEXT("Multi definitions present"), MultiDefs))
	{
		return false;
	}

	TestTrue(TEXT("Single definitions frozen"), SingleDefs->GetState() == asEDefinitionState::Frozen);
	TestTrue(TEXT("Multi definitions frozen"), MultiDefs->GetState() == asEDefinitionState::Frozen);
	TestEqual(TEXT("Zero global writes during active multi-worker bind wave"), GlobalWritesDuringMulti, 0);
	TestEqual(TEXT("Type counts match between 1-worker and 4-worker snapshots"),
		MultiDefs->GetTypes().Num(), SingleDefs->GetTypes().Num());
	TestEqual(TEXT("Function counts match between 1-worker and 4-worker snapshots"),
		MultiDefs->GetFunctions().Num(), SingleDefs->GetFunctions().Num());
	TestEqual(TEXT("Global counts match between 1-worker and 4-worker snapshots"),
		MultiDefs->GetGlobals().Num(), SingleDefs->GetGlobals().Num());
	TestEqual(TEXT("Process-wide host capture count unchanged by isolated snapshots"),
		FAngelscriptBind::GetProcessHostCaptureCountForTesting(), ProcessCapturesBefore);

	return !HasAnyErrors();
}
#endif
