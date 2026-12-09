#include "Testing/AngelscriptScriptTestHotReloadRunner.h"

#include "ClassGenerator/ASClass.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Testing/AngelscriptScriptTestAutomation.h"
#include "Testing/AngelscriptScriptTestRunner.h"
#include "Testing/AngelscriptTestSettings.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"

namespace
{
	class FAngelscriptScriptTestDirectResult final
		: public FAutomationTestBase
	{
	public:
		explicit FAngelscriptScriptTestDirectResult(
			const FString& UniqueName)
			: FAutomationTestBase(UniqueName, false)
		{
		}

		EAutomationTestFlags GetTestFlags() const override
		{
			return EAutomationTestFlags::EditorContext
				| EAutomationTestFlags::EngineFilter;
		}

		FString GetBeautifiedTestName() const override
		{
			return TEXT("Angelscript.ScriptTests.Direct");
		}

		void GetTests(
			TArray<FString>& OutBeautifiedNames,
			TArray<FString>& OutTestCommands) const override
		{
			OutBeautifiedNames.Add(GetBeautifiedTestName());
			OutTestCommands.Add(TEXT(""));
		}

		uint32 GetRequiredDeviceNum() const override
		{
			return 1;
		}

		int32 GetErrorCount() const
		{
			FAutomationTestExecutionInfo Info;
			GetExecutionInfo(Info);
			return Info.GetErrorTotal();
		}

	protected:
		bool RunTest(const FString&) override
		{
			return true;
		}
	};

	TUniquePtr<FAutomationTestBase> MakeResult(
		const TCHAR* Purpose,
		uint64 Generation,
		int32 Serial)
	{
		return MakeUnique<FAngelscriptScriptTestDirectResult>(
			FString::Printf(
				TEXT("FAngelscriptScriptTest%s_%llu_%d_%p"),
				Purpose,
				static_cast<unsigned long long>(Generation),
				Serial,
				&FAutomationTestFramework::Get()));
	}

	int32 CountErrors(const FAutomationTestBase* Result)
	{
		const FAngelscriptScriptTestDirectResult* Direct =
			static_cast<const FAngelscriptScriptTestDirectResult*>(
				Result);
		return Direct != nullptr ? Direct->GetErrorCount() : 0;
	}

	TArray<FAutomationExecutionEntry> GetHotReloadExecutionEntries(
		const FAutomationTestBase& Result)
	{
		FAutomationTestExecutionInfo Info;
		Result.GetExecutionInfo(Info);
		return Info.GetEntries();
	}

	int32 AppendHotReloadExecutionEntries(
		const FAutomationTestBase& Source,
		FAutomationTestBase& Destination,
		int32 FirstEntry = 0)
	{
		const TArray<FAutomationExecutionEntry> Entries =
			GetHotReloadExecutionEntries(Source);
		const int32 ClampedFirst =
			FMath::Clamp(FirstEntry, 0, Entries.Num());
		for (int32 EntryIndex = ClampedFirst;
			EntryIndex < Entries.Num();
			++EntryIndex)
		{
			Destination.AddEvent(Entries[EntryIndex].Event);
		}
		return Entries.Num() - ClampedFirst;
	}

	int32 LogHotReloadExecutionEntries(
		const FAutomationTestBase& Source,
		int32 FirstEntry)
	{
		const TArray<FAutomationExecutionEntry> Entries =
			GetHotReloadExecutionEntries(Source);
		const int32 ClampedFirst =
			FMath::Clamp(FirstEntry, 0, Entries.Num());
		for (int32 EntryIndex = ClampedFirst;
			EntryIndex < Entries.Num();
			++EntryIndex)
		{
			const FAutomationEvent& Event =
				Entries[EntryIndex].Event;
			switch (Event.Type)
			{
			case EAutomationEventType::Error:
				UE_LOG(Angelscript, Error, TEXT("%s"), *Event.Message);
				break;
			case EAutomationEventType::Warning:
				UE_LOG(Angelscript, Warning, TEXT("%s"), *Event.Message);
				break;
			default:
				UE_LOG(Angelscript, Display, TEXT("%s"), *Event.Message);
				break;
			}
		}
		return Entries.Num() - ClampedFirst;
	}

	bool IsEligibleForContext(
		EAutomationTestFlags Flags,
		EAutomationTestFlags Context)
	{
		return EnumHasAnyFlags(Flags, Context)
			&& !EnumHasAnyFlags(Flags, EAutomationTestFlags::Disabled);
	}
}

struct FAngelscriptScriptTestHotReloadRunner::FSuiteSession
{
	FAngelscriptScriptTestId Id;
	uint64 Generation = 0;
	TStrongObjectPtr<UAngelscriptTestSuite> Instance;
	TUniquePtr<FAutomationTestBase> LifecycleResult;
	bool bSetupFailed = false;
};

FAngelscriptScriptTestHotReloadRunner::
	FAngelscriptScriptTestHotReloadRunner() = default;

FAngelscriptScriptTestHotReloadRunner::
	~FAngelscriptScriptTestHotReloadRunner()
{
	CancelOlderWork();
}

bool FAngelscriptScriptTestHotReloadRunner::EnsureSuiteSession(
	const FAngelscriptScriptTestId& Id,
	uint64 Generation,
	FAutomationTestBase& Result)
{
	if (SuiteSession.IsValid()
		&& SuiteSession->Generation == Generation
		&& SuiteSession->Id.ModuleName == Id.ModuleName
		&& SuiteSession->Id.SuiteName == Id.SuiteName)
	{
		return !SuiteSession->bSetupFailed;
	}
	CloseSuiteSession();

	FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetCurrentEngine();
	const TSharedPtr<FAngelscriptModuleDesc> Module =
		Engine != nullptr ? Engine->GetModule(Id.ModuleName) : nullptr;
	const TSharedPtr<FAngelscriptClassDesc> ClassDesc =
		Module.IsValid() ? Module->GetClass(Id.SuiteName) : nullptr;
	if (!ClassDesc.IsValid() || ClassDesc->Class == nullptr)
	{
		Result.AddError(FString::Printf(
			TEXT("Cannot open reflected script test suite session '%s::%s'."),
			*Id.ModuleName,
			*Id.SuiteName));
		return false;
	}

	UClass* SuiteClass = ClassDesc->Class;
	if (UASClass* ScriptClass = Cast<UASClass>(SuiteClass))
	{
		SuiteClass = ScriptClass->GetMostUpToDateClass();
	}
	if (SuiteClass == nullptr
		|| !SuiteClass->IsChildOf(UAngelscriptTestSuite::StaticClass())
		|| SuiteClass->HasAnyClassFlags(
			CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
	{
		Result.AddError(FString::Printf(
			TEXT("Reflected script test suite '%s::%s' is not a current concrete class."),
			*Id.ModuleName,
			*Id.SuiteName));
		return false;
	}

	TUniquePtr<FSuiteSession> NewSession = MakeUnique<FSuiteSession>();
	NewSession->Id = Id;
	NewSession->Id.MethodName.Reset();
	NewSession->Generation = Generation;
	NewSession->Instance.Reset(
		NewObject<UAngelscriptTestSuite>(
			GetTransientPackage(),
			SuiteClass,
			NAME_None,
			RF_Transient));
	NewSession->LifecycleResult = MakeResult(
		TEXT("Lifecycle"),
		Generation,
		0);
	if (NewSession->Instance == nullptr)
	{
		Result.AddError(TEXT(
			"Failed to construct the reflected script test suite session."));
		bAllPassed = false;
		return false;
	}

	NewSession->bSetupFailed =
		!FAngelscriptScriptTestRunner::InvokeSuiteLifecycle(
			NewSession->Instance.Get(),
			TEXT("BeforeAll"),
			EAngelscriptScriptTestPhase::BeforeAll,
			*NewSession->LifecycleResult);
	if (NewSession->bSetupFailed)
	{
		const int32 AppendedEntries =
			AppendHotReloadExecutionEntries(
				*NewSession->LifecycleResult,
				Result);
		if (AppendedEntries == 0)
		{
			Result.AddError(FString::Printf(
				TEXT("BeforeAll failed for reflected script test suite "
					"'%s::%s'; the leaf was not executed."),
				*Id.ModuleName,
				*Id.SuiteName));
		}
		bAllPassed = false;
	}
	SuiteSession = MoveTemp(NewSession);
	return !SuiteSession->bSetupFailed;
}

void FAngelscriptScriptTestHotReloadRunner::CloseSuiteSession()
{
	if (!SuiteSession.IsValid())
	{
		return;
	}
	if (SuiteSession->Instance != nullptr)
	{
		const int32 EntriesBefore =
			SuiteSession->LifecycleResult.IsValid()
				? GetHotReloadExecutionEntries(
					*SuiteSession->LifecycleResult).Num()
				: 0;
		const bool bAfterAllPassed =
			SuiteSession->LifecycleResult.IsValid()
			&& FAngelscriptScriptTestRunner::InvokeSuiteLifecycle(
				SuiteSession->Instance.Get(),
				TEXT("AfterAll"),
				EAngelscriptScriptTestPhase::AfterAll,
				*SuiteSession->LifecycleResult);
#if WITH_DEV_AUTOMATION_TESTS
		if (SuiteSessionClosedObserverForTesting)
		{
			SuiteSessionClosedObserverForTesting(bAfterAllPassed);
		}
#endif
		if (!bAfterAllPassed)
		{
			const int32 LoggedEntries =
				SuiteSession->LifecycleResult.IsValid()
					? LogHotReloadExecutionEntries(
						*SuiteSession->LifecycleResult,
						EntriesBefore)
					: 0;
			if (LoggedEntries == 0)
			{
				UE_LOG(
					Angelscript,
					Error,
					TEXT("Reflected script test AfterAll failed for %s::%s."),
					*SuiteSession->Id.ModuleName,
					*SuiteSession->Id.SuiteName);
			}
			bAllPassed = false;
		}
		SuiteSession->Instance.Reset();
	}
	SuiteSession->LifecycleResult.Reset();
	SuiteSession.Reset();
}

void FAngelscriptScriptTestHotReloadRunner::CancelOlderWork()
{
	if (ActiveContext.IsValid() && !ActiveContext->IsComplete())
	{
		ActiveContext->Cancel(TEXT(
			"a newer successful script hot reload replaced automatic test work"));
	}
	ActiveContext.Reset();
	ActiveResult.Reset();
	PendingTests.Reset();
	CloseSuiteSession();
	bRunInProgress = false;
	bAllPassed = true;
}

void FAngelscriptScriptTestHotReloadRunner::
	CancelModulesBeforeReload(
		const TSet<FString>& ModuleNames)
{
	if (ActiveContext.IsValid()
		&& ModuleNames.Contains(
			ActiveContext->GetDescriptor().Id.ModuleName))
	{
		ActiveContext->Cancel(TEXT(
			"the owning AngelScript module is being hot reloaded"));
		ActiveContext.Reset();
		ActiveResult.Reset();
	}
	PendingTests.RemoveAll(
		[&ModuleNames](const FAngelscriptScriptTestId& Id)
		{
			return ModuleNames.Contains(Id.ModuleName);
		});
	if (SuiteSession.IsValid()
		&& ModuleNames.Contains(SuiteSession->Id.ModuleName))
	{
		CloseSuiteSession();
	}
	if (!ActiveContext.IsValid() && PendingTests.IsEmpty())
	{
		bRunInProgress = false;
		bAllPassed = true;
	}
}

void FAngelscriptScriptTestHotReloadRunner::PrepareTests(
	const TArray<TSharedRef<FAngelscriptModuleDesc>>&
		CompiledModules)
{
	CancelOlderWork();
	bAllPassed = true;
	if (!ShouldRunTestsOnHotReload())
	{
		return;
	}

	const TSharedPtr<const FAngelscriptScriptTestRegistrySnapshot> Snapshot =
		FAngelscriptScriptTestRegistry::Get().GetSnapshot();
	if (!Snapshot.IsValid())
	{
		return;
	}
	PreparedGeneration = Snapshot->Generation;

	TSet<FString> AffectedModules;
	for (const TSharedRef<FAngelscriptModuleDesc>& Module :
		CompiledModules)
	{
		AffectedModules.Add(Module->ModuleName);
	}

	const int32 ModuleLimit =
		GetDefault<UAngelscriptTestUserSettings>()
			->LimitNModulesToTestOnHotReload;
	TSet<FString> SelectedModules;
	for (const FAngelscriptScriptTestDescriptor& Descriptor :
		Snapshot->Tests)
	{
		if (!IsEligibleForContext(
			Descriptor.Flags,
			EAutomationTestFlags::EditorContext))
		{
			continue;
		}
		if (!AffectedModules.Contains(Descriptor.Id.ModuleName))
		{
			continue;
		}
		if (!SelectedModules.Contains(Descriptor.Id.ModuleName))
		{
			if (ModuleLimit > 0
				&& SelectedModules.Num() >= ModuleLimit)
			{
				continue;
			}
			SelectedModules.Add(Descriptor.Id.ModuleName);
		}
		PendingTests.Add(Descriptor.Id);
	}
	bRunInProgress = !PendingTests.IsEmpty();
}

void FAngelscriptScriptTestHotReloadRunner::CompleteActive()
{
	if (ActiveResult.IsValid())
	{
		const int32 ErrorCount = CountErrors(ActiveResult.Get());
		bAllPassed &= ErrorCount == 0;
		if (ErrorCount != 0)
		{
			const int32 LoggedEntries =
				LogHotReloadExecutionEntries(
					*ActiveResult,
					0);
			if (LoggedEntries == 0)
			{
				UE_LOG(
					Angelscript,
					Error,
					TEXT("Automatic reflected script test failed: %s"),
					ActiveContext.IsValid()
						? *ActiveContext->GetDescriptor().DisplayName
						: TEXT("<unknown reflected script test>"));
			}
		}
	}
	ActiveContext.Reset();
	ActiveResult.Reset();

	const int32 GarbageCollectionInterval =
		GetDefault<UAngelscriptTestSettings>()
			->GarbageCollectEveryNTests;
	if (GarbageCollectionInterval > 0
		&& ++CompletedSinceGarbageCollection
			>= GarbageCollectionInterval)
	{
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
		CompletedSinceGarbageCollection = 0;
	}
}

bool FAngelscriptScriptTestHotReloadRunner::CompletePreparedRun()
{
	if (!bRunInProgress)
	{
		return true;
	}

	CloseSuiteSession();
	bRunInProgress = false;
	const bool bPassed = bAllPassed;
	// A completed run is a consumable result, not persistent runner state.
	// Future idle ticks remain successful until PrepareTests starts new work.
	bAllPassed = true;
	return bPassed;
}

bool FAngelscriptScriptTestHotReloadRunner::RunTests(
	FAngelscriptEngine* Engine)
{
	if (Engine == nullptr || !ShouldRunTestsOnHotReload())
	{
		return true;
	}

	if (ActiveContext.IsValid())
	{
		if (!ActiveContext->IsComplete())
		{
			ActiveContext->Update();
		}
		if (ActiveContext->IsComplete())
		{
			CompleteActive();
		}
		return !ActiveContext.IsValid() && PendingTests.IsEmpty()
			? CompletePreparedRun()
			: true;
	}

	if (PendingTests.IsEmpty())
	{
		return CompletePreparedRun();
	}

	const FAngelscriptScriptTestId Id = PendingTests[0];
	PendingTests.RemoveAt(0, 1, EAllowShrinking::No);
	ActiveResult = MakeResult(
		TEXT("HotReload"),
		PreparedGeneration,
		PendingTests.Num());
	if (!EnsureSuiteSession(
		Id,
		PreparedGeneration,
		*ActiveResult))
	{
		bAllPassed = false;
		CompleteActive();
		return PendingTests.IsEmpty()
			? CompletePreparedRun()
			: true;
	}
	ActiveContext = FAngelscriptScriptTestRunner::Start(
		Id,
		*ActiveResult,
		false);
	if (!ActiveContext.IsValid() || ActiveContext->IsComplete())
	{
		CompleteActive();
	}
	return !ActiveContext.IsValid() && PendingTests.IsEmpty()
		? CompletePreparedRun()
		: true;
}

bool FAngelscriptScriptTestHotReloadRunner::
	ShouldRunTestsOnHotReload() const
{
	return GetDefault<UAngelscriptTestUserSettings>()
		->bRunUnitTestsOnHotReload;
}

bool FAngelscriptScriptTestHotReloadRunner::
	RunCurrentRegistrySynchronously(
		FAngelscriptEngine& Engine,
		FAngelscriptScriptTestRunSummary* OutSummary)
{
	FAngelscriptScriptTestRunOptions DefaultOptions;
	return RunCurrentRegistrySynchronously(Engine, DefaultOptions, OutSummary);
}

bool FAngelscriptScriptTestHotReloadRunner::
	RunCurrentRegistrySynchronously(
		FAngelscriptEngine& Engine,
		const FAngelscriptScriptTestRunOptions& Options,
		FAngelscriptScriptTestRunSummary* OutSummary)
{
	check(IsInGameThread());
	FAngelscriptEngineScope EngineScope(Engine);
	CancelOlderWork();
	CloseSuiteSession();

	const double RunStartSeconds = FPlatformTime::Seconds();
	FAngelscriptScriptTestRunSummary Summary;
	Summary.bListOnly = Options.bListOnly;

	const TSharedPtr<const FAngelscriptScriptTestRegistrySnapshot> Snapshot =
		FAngelscriptScriptTestRegistry::Get().GetSnapshot();
	if (!Snapshot.IsValid())
	{
		if (OutSummary != nullptr)
		{
			*OutSummary = Summary;
		}
		return Options.bListOnly;
	}

	auto CollectDiagnostics = [](const FAutomationTestBase& Result, FAngelscriptScriptTestCaseResult& OutCase)
	{
		const TArray<FAutomationExecutionEntry> Entries = GetHotReloadExecutionEntries(Result);
		for (const FAutomationExecutionEntry& Entry : Entries)
		{
			if (Entry.Event.Type == EAutomationEventType::Error)
			{
				OutCase.Errors.Add(Entry.Event.Message);
			}
			else if (Entry.Event.Type == EAutomationEventType::Warning)
			{
				OutCase.Warnings.Add(Entry.Event.Message);
			}
		}
	};

	bAllPassed = true;
	bool bRegistryPassed = true;
	int32 Serial = 0;
	for (const FAngelscriptScriptTestDescriptor& Descriptor :
		Snapshot->Tests)
	{
		if (Options.bRequireCommandletContext
			&& !IsEligibleForContext(
				Descriptor.Flags,
				EAutomationTestFlags::CommandletContext))
		{
			continue;
		}
		if (!MatchesScriptTestFilter(Descriptor, Options.Filter))
		{
			continue;
		}

		++Summary.Selected;
		FAngelscriptScriptTestCaseResult CaseResult;
		CaseResult.FullName = FString::Printf(
			TEXT("%s.%s.%s"),
			*Descriptor.Id.ModuleName,
			*Descriptor.Id.SuiteName,
			*Descriptor.Id.MethodName);
		CaseResult.DisplayName = Descriptor.DisplayName;
		CaseResult.ModuleName = Descriptor.Id.ModuleName;
		CaseResult.SuiteName = Descriptor.Id.SuiteName;
		CaseResult.MethodName = Descriptor.Id.MethodName;
		CaseResult.SourceFile = Descriptor.SourceFile;
		CaseResult.SourceLine = Descriptor.SourceLine;

		if (Options.bListOnly)
		{
			CaseResult.bSkipped = true;
			++Summary.Skipped;
			Summary.Cases.Add(MoveTemp(CaseResult));
			continue;
		}

		const double CaseStartSeconds = FPlatformTime::Seconds();
		TUniquePtr<FAutomationTestBase> Result = MakeResult(
			TEXT("Commandlet"),
			Snapshot->Generation,
			Serial++);
		if (!EnsureSuiteSession(
			Descriptor.Id,
			Snapshot->Generation,
			*Result))
		{
			CaseResult.DurationMs = (FPlatformTime::Seconds() - CaseStartSeconds) * 1000.0;
			CollectDiagnostics(*Result, CaseResult);
			if (CaseResult.Errors.IsEmpty())
			{
				CaseResult.Errors.Add(FString::Printf(
					TEXT("Failed to prepare reflected script test: %s"),
					*Descriptor.DisplayName));
			}
			bRegistryPassed = false;
			++Summary.Executed;
			++Summary.Failed;
			if (LogHotReloadExecutionEntries(*Result, 0) == 0)
			{
				UE_LOG(
					Angelscript,
					Error,
					TEXT("Failed to prepare reflected script test: %s"),
					*Descriptor.DisplayName);
			}
			Summary.Cases.Add(MoveTemp(CaseResult));
			if (Options.bStopOnFirstFailure)
			{
				break;
			}
			continue;
		}
		const TSharedPtr<FAngelscriptScriptTestExecutionContext> Context =
			FAngelscriptScriptTestRunner::Start(
				Descriptor.Id,
				*Result,
				false);
		if (!Context.IsValid())
		{
			CaseResult.DurationMs = (FPlatformTime::Seconds() - CaseStartSeconds) * 1000.0;
			CollectDiagnostics(*Result, CaseResult);
			if (CaseResult.Errors.IsEmpty())
			{
				CaseResult.Errors.Add(FString::Printf(
					TEXT("Failed to start reflected script test: %s"),
					*Descriptor.DisplayName));
			}
			bRegistryPassed = false;
			++Summary.Executed;
			++Summary.Failed;
			if (LogHotReloadExecutionEntries(*Result, 0) == 0)
			{
				UE_LOG(
					Angelscript,
					Error,
					TEXT("Failed to start reflected script test: %s"),
					*Descriptor.DisplayName);
			}
			Summary.Cases.Add(MoveTemp(CaseResult));
			if (Options.bStopOnFirstFailure)
			{
				break;
			}
			continue;
		}
		++Summary.Executed;

		while (!Context->IsComplete())
		{
			Context->Update();
			// WaitDelay is monotonic and non-blocking in Automation. A
			// commandlet has no Automation update loop, so yield briefly
			// between direct scheduler updates.
			FPlatformProcess::SleepNoStats(0.001f);
		}
		CaseResult.DurationMs = (FPlatformTime::Seconds() - CaseStartSeconds) * 1000.0;
		CollectDiagnostics(*Result, CaseResult);

		const bool bLeafPassed =
			CountErrors(Result.Get()) == 0
			&& !Context->HasFailed();
		CaseResult.bPassed = bLeafPassed;
		bRegistryPassed &= bLeafPassed;
		if (bLeafPassed)
		{
			++Summary.Passed;
		}
		else
		{
			++Summary.Failed;
			if (CaseResult.Errors.IsEmpty())
			{
				CaseResult.Errors.Add(FString::Printf(
					TEXT("Reflected script test failed without a diagnostic: %s"),
					*Descriptor.DisplayName));
			}
			if (LogHotReloadExecutionEntries(*Result, 0) == 0)
			{
				UE_LOG(
					Angelscript,
					Error,
					TEXT("Reflected script test failed without a diagnostic: %s"),
					*Descriptor.DisplayName);
			}
		}
		Summary.Cases.Add(MoveTemp(CaseResult));
		if (!bLeafPassed && Options.bStopOnFirstFailure)
		{
			break;
		}
	}
	CloseSuiteSession();
	if (!bAllPassed
		&& Summary.Failed == 0
		&& Summary.Passed > 0)
	{
		// A suite-level AfterAll failure is terminal even though it occurs
		// after the final leaf body completed. Keep the four summary counts
		// internally consistent by attributing that session failure to one
		// otherwise-passing executed leaf.
		--Summary.Passed;
		++Summary.Failed;
		if (!Summary.Cases.IsEmpty())
		{
			Summary.Cases.Last().bPassed = false;
			Summary.Cases.Last().Errors.Add(TEXT("Suite AfterAll hook failed."));
		}
	}
	Summary.TotalDurationMs = (FPlatformTime::Seconds() - RunStartSeconds) * 1000.0;
	const bool bPassed =
		Summary.IsSuccessful()
		&& bRegistryPassed
		&& bAllPassed;
	if (OutSummary != nullptr)
	{
		*OutSummary = Summary;
	}
	return bPassed;
}

bool MatchesScriptTestFilter(
	const FAngelscriptScriptTestDescriptor& Descriptor,
	const FString& Filter)
{
	const FString Trimmed = Filter.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return true;
	}

	const FString FullDot = FString::Printf(
		TEXT("%s.%s.%s"),
		*Descriptor.Id.ModuleName,
		*Descriptor.Id.SuiteName,
		*Descriptor.Id.MethodName);
	const FString SuiteDot = FString::Printf(
		TEXT("%s.%s"),
		*Descriptor.Id.SuiteName,
		*Descriptor.Id.MethodName);
	const FString SuiteColon = FString::Printf(
		TEXT("%s::%s"),
		*Descriptor.Id.SuiteName,
		*Descriptor.Id.MethodName);

	const bool bHasWildcard =
		Trimmed.Contains(TEXT("*")) || Trimmed.Contains(TEXT("?"));
	auto MatchesOne = [&](const FString& Candidate) -> bool
	{
		return bHasWildcard
			? Candidate.MatchesWildcard(Trimmed, ESearchCase::IgnoreCase)
			: Candidate.Contains(Trimmed, ESearchCase::IgnoreCase);
	};

	return MatchesOne(Descriptor.DisplayName)
		|| MatchesOne(FullDot)
		|| MatchesOne(SuiteDot)
		|| MatchesOne(SuiteColon)
		|| MatchesOne(Descriptor.Id.ModuleName)
		|| MatchesOne(Descriptor.Id.SuiteName)
		|| MatchesOne(Descriptor.Id.MethodName);
}

namespace
{
	FString EscapeScriptTestJsonString(const FString& Input)
	{
		FString Out;
		Out.Reserve(Input.Len() + 8);
		for (TCHAR Ch : Input)
		{
			switch (Ch)
			{
			case TEXT('"'): Out += TEXT("\\\""); break;
			case TEXT('\\'): Out += TEXT("\\\\"); break;
			case TEXT('\b'): Out += TEXT("\\b"); break;
			case TEXT('\f'): Out += TEXT("\\f"); break;
			case TEXT('\n'): Out += TEXT("\\n"); break;
			case TEXT('\r'): Out += TEXT("\\r"); break;
			case TEXT('\t'): Out += TEXT("\\t"); break;
			default:
				if (Ch < 0x20)
				{
					Out += FString::Printf(TEXT("\\u%04x"), static_cast<uint32>(Ch));
				}
				else
				{
					Out.AppendChar(Ch);
				}
				break;
			}
		}
		return Out;
	}
}

FString FormatScriptTestSummaryJson(
	const FAngelscriptScriptTestRunSummary& Summary)
{
	FString Json;
	Json.Reserve(512 + Summary.Cases.Num() * 256);
	Json += TEXT("{\n");
	Json += TEXT("  \"version\": 1,\n");
	Json += FString::Printf(TEXT("  \"selected\": %d,\n"), Summary.Selected);
	Json += FString::Printf(TEXT("  \"executed\": %d,\n"), Summary.Executed);
	Json += FString::Printf(TEXT("  \"passed\": %d,\n"), Summary.Passed);
	Json += FString::Printf(TEXT("  \"failed\": %d,\n"), Summary.Failed);
	Json += FString::Printf(TEXT("  \"skipped\": %d,\n"), Summary.Skipped);
	Json += FString::Printf(TEXT("  \"listOnly\": %s,\n"), Summary.bListOnly ? TEXT("true") : TEXT("false"));
	Json += FString::Printf(TEXT("  \"totalDurationMs\": %.3f,\n"), Summary.TotalDurationMs);
	Json += TEXT("  \"cases\": [\n");
	for (int32 Index = 0; Index < Summary.Cases.Num(); ++Index)
	{
		const FAngelscriptScriptTestCaseResult& Case = Summary.Cases[Index];
		const TCHAR* StatusStr = Case.bSkipped
			? TEXT("skipped")
			: (Case.bPassed ? TEXT("passed") : TEXT("failed"));
		Json += TEXT("    {\n");
		Json += FString::Printf(TEXT("      \"name\": \"%s\",\n"), *EscapeScriptTestJsonString(Case.FullName));
		Json += FString::Printf(TEXT("      \"displayName\": \"%s\",\n"), *EscapeScriptTestJsonString(Case.DisplayName));
		Json += TEXT("      \"discovered\": true,\n");
		Json += FString::Printf(TEXT("      \"executed\": %s,\n"), Case.bSkipped ? TEXT("false") : TEXT("true"));
		Json += FString::Printf(TEXT("      \"status\": \"%s\",\n"), StatusStr);
		Json += FString::Printf(TEXT("      \"sourceFile\": \"%s\",\n"), *EscapeScriptTestJsonString(Case.SourceFile));
		Json += FString::Printf(TEXT("      \"sourceLine\": %d,\n"), Case.SourceLine);
		Json += FString::Printf(TEXT("      \"durationMs\": %.3f,\n"), Case.DurationMs);
		Json += TEXT("      \"errors\": [");
		for (int32 ErrIdx = 0; ErrIdx < Case.Errors.Num(); ++ErrIdx)
		{
			if (ErrIdx > 0) Json += TEXT(", ");
			Json += FString::Printf(TEXT("\"%s\""), *EscapeScriptTestJsonString(Case.Errors[ErrIdx]));
		}
		Json += TEXT("],\n");
		Json += TEXT("      \"warnings\": [");
		for (int32 WarnIdx = 0; WarnIdx < Case.Warnings.Num(); ++WarnIdx)
		{
			if (WarnIdx > 0) Json += TEXT(", ");
			Json += FString::Printf(TEXT("\"%s\""), *EscapeScriptTestJsonString(Case.Warnings[WarnIdx]));
		}
		Json += TEXT("]\n");
		Json += (Index + 1 < Summary.Cases.Num()) ? TEXT("    },\n") : TEXT("    }\n");
	}
	Json += TEXT("  ]\n");
	Json += TEXT("}\n");
	return Json;
}

bool WriteScriptTestSummaryJson(
	const FAngelscriptScriptTestRunSummary& Summary,
	const FString& ReportPath)
{
	if (ReportPath.IsEmpty())
	{
		return false;
	}
	const FString Dir = FPaths::GetPath(ReportPath);
	if (!Dir.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*Dir, true);
	}
	return FFileHelper::SaveStringToFile(
		FormatScriptTestSummaryJson(Summary),
		*ReportPath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void ParseScriptTestCommandletParams(
	const FString& Params,
	FAngelscriptScriptTestRunOptions& OutOptions,
	FString& OutReportPath)
{
	FParse::Value(*Params, TEXT("-Filter="), OutOptions.Filter);
	if (OutOptions.Filter.IsEmpty())
	{
		FParse::Value(*Params, TEXT("Filter="), OutOptions.Filter);
	}
	OutOptions.bListOnly =
		FParse::Param(*Params, TEXT("List"))
		|| FParse::Param(*Params, TEXT("ListOnly"));
	OutOptions.bStopOnFirstFailure =
		FParse::Param(*Params, TEXT("StopOnFirstFailure"))
		|| FParse::Param(*Params, TEXT("FailFast"));
	FParse::Value(*Params, TEXT("-Report="), OutReportPath);
	if (OutReportPath.IsEmpty())
	{
		FParse::Value(*Params, TEXT("Report="), OutReportPath);
	}
}

FAngelscriptScriptTestRegistryBuildResult DiscoverAngelscriptScriptTests(
	FAngelscriptEngine& Engine)
{
	const UAngelscriptTestSettings* TestSettings = GetDefault<UAngelscriptTestSettings>();
	const bool bDiscoveryEnabled = TestSettings->bEnableTestDiscovery;
	if (bDiscoveryEnabled && TestSettings->bRegisterWithUnrealAutomation)
	{
		FAngelscriptScriptTestAutomation::Get().Startup();
	}
	return FAngelscriptScriptTestRegistry::Get().Rebuild(
		Engine.GetActiveModules(),
		bDiscoveryEnabled);
}

bool RunAngelscriptScriptTests(FAngelscriptEngine& Engine)
{
	FAngelscriptScriptTestRunOptions DefaultOptions;
	return RunAngelscriptScriptTests(Engine, DefaultOptions, nullptr);
}

bool RunAngelscriptScriptTests(
	FAngelscriptEngine& Engine,
	const FAngelscriptScriptTestRunOptions& Options,
	FAngelscriptScriptTestRunSummary* OutSummary)
{
	FAngelscriptScriptTestHotReloadRunner DirectRunner;
	FAngelscriptScriptTestRunSummary Summary;
	const bool bPassed =
		DirectRunner.RunCurrentRegistrySynchronously(
			Engine,
			Options,
			&Summary);
	UE_LOG(
		Angelscript,
		Display,
		TEXT("Reflected script-test summary: "
			"selected=%d executed=%d passed=%d failed=%d skipped=%d durationMs=%.2f."),
		Summary.Selected,
		Summary.Executed,
		Summary.Passed,
		Summary.Failed,
		Summary.Skipped,
		Summary.TotalDurationMs);
	if (!Options.bListOnly && Summary.Selected == 0)
	{
		UE_LOG(
			Angelscript,
			Error,
			TEXT("No eligible reflected AngelScript tests were selected."));
	}
	if (OutSummary != nullptr)
	{
		*OutSummary = MoveTemp(Summary);
	}
	return bPassed;
}
