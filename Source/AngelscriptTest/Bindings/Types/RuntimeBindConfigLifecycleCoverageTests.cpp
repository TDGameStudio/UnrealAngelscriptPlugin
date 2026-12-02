#include "CQTest.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "Testing/AngelscriptBindExecutionObservation.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(BindConfigLifecycleCoverage, "Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	using FBindCollection = UE::Angelscript::Private::FAngelscriptBindCollection;

	static bool LoadRuntimeSource(const TCHAR* RelativePath, FString& OutSource)
	{
		return FFileHelper::LoadFileToString(
			OutSource,
			*FPaths::Combine(
				FPaths::ProjectPluginsDir(),
				TEXT("Angelscript/Source/AngelscriptRuntime"),
				RelativePath));
	}

	static void NoOpDirectBind(FAngelscriptBinds& Binds)
	{
		(void)Binds;
	}

	static FAngelscriptBindRecord MakeDirectBindRecord(
		const FName BindName,
		const EAngelscriptBindPhase Phase,
		const ANSICHAR* SourceFile,
		const int32 SourceLine)
	{
		FAngelscriptBindRecord Record;
		Record.OwnerModule = TEXT("AngelscriptTest");
		Record.BindName = BindName;
		Record.Phase = Phase;
		Record.SourceFile = SourceFile;
		Record.SourceLine = SourceLine;
		Record.Callback = &NoOpDirectBind;
		return Record;
	}

public:
	TEST_METHOD(RuntimeConfigurationHasNoBindingFilterSurface)
	{
		FString SettingsHeader;
		FString EngineHeader;
		FString EngineImplementation;
		FString BindsHeader;
		FString BindsImplementation;
		FString ObservationHeader;
		FString ObservationImplementation;
		FString StateDumpImplementation;
		ASSERT_THAT(IsTrue(LoadRuntimeSource(TEXT("Core/AngelscriptSettings.h"), SettingsHeader)));
		ASSERT_THAT(IsTrue(LoadRuntimeSource(TEXT("Core/AngelscriptEngine.h"), EngineHeader)));
		ASSERT_THAT(IsTrue(LoadRuntimeSource(TEXT("Core/AngelscriptEngine.cpp"), EngineImplementation)));
		ASSERT_THAT(IsTrue(LoadRuntimeSource(TEXT("Core/AngelscriptBinds.h"), BindsHeader)));
		ASSERT_THAT(IsTrue(LoadRuntimeSource(TEXT("Core/AngelscriptBinds.cpp"), BindsImplementation)));
		ASSERT_THAT(IsTrue(LoadRuntimeSource(TEXT("Testing/AngelscriptBindExecutionObservation.h"), ObservationHeader)));
		ASSERT_THAT(IsTrue(LoadRuntimeSource(TEXT("Testing/AngelscriptBindExecutionObservation.cpp"), ObservationImplementation)));
		ASSERT_THAT(IsTrue(LoadRuntimeSource(TEXT("Dump/AngelscriptStateDump.cpp"), StateDumpImplementation)));

		const FString RuntimeFilteringSurface = SettingsHeader
			+ EngineHeader
			+ EngineImplementation
			+ BindsHeader
			+ BindsImplementation
			+ ObservationHeader
			+ ObservationImplementation
			+ StateDumpImplementation;
		const TArray<FString> ForbiddenFilteringSymbols = {
			TEXT("DisabledBindNames"),
			TEXT("CollectDisabledBindNames"),
			TEXT("GetBindInfoList"),
			TEXT("GetAllRegisteredBindNames"),
			TEXT("CallBinds("),
			TEXT("struct FBindInfo"),
			TEXT("enum class EOrder"),
			TEXT("BindOrder"),
			TEXT("SkipFingerprint"),
			TEXT("BindAlias"),
			TEXT("ProviderAlias"),
			TEXT("BindDependencies"),
			TEXT("DependentBindNames"),
			TEXT("DependencyCascade"),
		};

		bool bPassed = true;
		bPassed &= TestRunner->TestTrue(
			TEXT("DisabledBindNames should not be exposed as a project setting"),
			FindFProperty<FProperty>(UAngelscriptSettings::StaticClass(), TEXT("DisabledBindNames")) == nullptr);
		for (const FString& ForbiddenSymbol : ForbiddenFilteringSymbols)
		{
			bPassed &= TestRunner->TestFalse(
				*FString::Printf(
					TEXT("Binding runtime sources should not retain filtering symbol '%s'"),
					*ForbiddenSymbol),
				RuntimeFilteringSurface.Contains(ForbiddenSymbol));
		}
		TestRunner->TestTrue(TEXT("Runtime binding configuration should not expose filtering or cascade state"), bPassed);
	}
	TEST_METHOD(BindingSourceChangesRequireRestartAfterCollectionSeal)
	{
		FBindCollection Collection;
		FString Diagnostic;
		Collection.Append(
			MakeDirectBindRecord(
				TEXT("InitialProvider"),
				EAngelscriptBindPhase::ExplicitBindings,
				"InitialProvider.cpp",
				17),
			Diagnostic);
		ASSERT_THAT(IsTrue(Collection.Finalize(Diagnostic), TEXT("The direct callback collection should seal")));
		const void* const SealedBacking = Collection.GetRecords().GetData();

		const bool bAcceptedAfterSeal = Collection.Append(
			MakeDirectBindRecord(
				TEXT("ChangedProvider"),
				EAngelscriptBindPhase::GeneratedBindings,
				"ChangedProvider.cpp",
				29),
			Diagnostic);

		bool bPassed = true;
		bPassed &= TestRunner->TestFalse(TEXT("A source provider cannot join the process after seal"), bAcceptedAfterSeal);
		bPassed &= TestRunner->TestTrue(
			TEXT("A late source provider should require process restart and identify its declaration"),
			Diagnostic.Contains(TEXT("restart"))
				&& Diagnostic.Contains(TEXT("AngelscriptTest"))
				&& Diagnostic.Contains(TEXT("ChangedProvider"))
				&& Diagnostic.Contains(TEXT("GeneratedBindings"))
				&& Diagnostic.Contains(TEXT("ChangedProvider.cpp:29")));
		bPassed &= TestRunner->TestTrue(
			TEXT("A late source provider should not rebuild or mutate the sealed collection"),
			Collection.GetRecords().Num() == 1 && Collection.GetRecords().GetData() == SealedBacking);
		TestRunner->TestTrue(TEXT("Binding source changes should take effect only after rebuild and restart"), bPassed);
	}
	TEST_METHOD(CollectionValidationAndSevenDirectPhasesOwnLifecycle)
	{
		FBindCollection InvalidCollection;
		FString Diagnostic;
		FAngelscriptBindRecord InvalidRecord = MakeDirectBindRecord(
			TEXT("InvalidProvider"),
			EAngelscriptBindPhase::ExplicitBindings,
			"InvalidProvider.cpp",
			11);
		InvalidRecord.Callback = nullptr;
		InvalidCollection.Append(MoveTemp(InvalidRecord), Diagnostic);

		bool bPassed = true;
		bPassed &= TestRunner->TestFalse(
			TEXT("Collection validation should reject incomplete provider metadata"),
			InvalidCollection.Finalize(Diagnostic));
		bPassed &= TestRunner->TestFalse(
			TEXT("A rejected collection should remain unsealed"),
			InvalidCollection.IsSealed());

		FBindCollection ValidCollection;
		static const EAngelscriptBindPhase ReversePhases[] = {
			EAngelscriptBindPhase::Finalization,
			EAngelscriptBindPhase::PostReflectionBindings,
			EAngelscriptBindPhase::ReflectionBindings,
			EAngelscriptBindPhase::GeneratedBindings,
			EAngelscriptBindPhase::ExplicitBindings,
			EAngelscriptBindPhase::TypeInfrastructure,
			EAngelscriptBindPhase::TypeDeclarations,
		};
		for (int32 PhaseIndex = 0; PhaseIndex < UE_ARRAY_COUNT(ReversePhases); ++PhaseIndex)
		{
			ValidCollection.Append(
				MakeDirectBindRecord(
					FName(*FString::Printf(TEXT("Phase%d"), PhaseIndex)),
					ReversePhases[PhaseIndex],
					"PhaseProvider.cpp",
					20 + PhaseIndex),
				Diagnostic);
		}
		bPassed &= TestRunner->TestTrue(
			TEXT("A complete seven-phase collection should finalize"),
			ValidCollection.Finalize(Diagnostic));

		const TConstArrayView<FAngelscriptBindRecord> Records = ValidCollection.GetRecords();
		bPassed &= TestRunner->TestEqual(TEXT("All seven direct phases should remain represented"), Records.Num(), 7);
		if (Records.Num() == 7)
		{
			for (int32 PhaseIndex = 0; PhaseIndex < Records.Num(); ++PhaseIndex)
			{
				bPassed &= TestRunner->TestEqual(
					*FString::Printf(TEXT("Direct phase %d should use fixed enum order"), PhaseIndex),
					static_cast<int32>(Records[PhaseIndex].Phase),
					PhaseIndex);
			}
		}
		TestRunner->TestTrue(TEXT("Collection validation and fixed direct phases should own binding lifecycle"), bPassed);
	}
	TEST_METHOD(ExecutionObservationOnlyRecordsWithinActivePass)
	{
		const FName BeforePassName(TEXT("Automation.BindConfig.Observation.BeforePass"));
		const FName DuringPassName(TEXT("Automation.BindConfig.Observation.DuringPass"));
		const FName AfterPassName(TEXT("Automation.BindConfig.Observation.AfterPass"));

		FAngelscriptBindExecutionObservation::Reset();
		ON_SCOPE_EXIT { FAngelscriptBindExecutionObservation::Reset(); };
		FAngelscriptBindExecutionObservation::RecordExecutedBind(BeforePassName);
		FAngelscriptBindExecutionObservation::BeginObservationPass();
		FAngelscriptBindExecutionObservation::RecordExecutedBind(DuringPassName);
		FAngelscriptBindExecutionObservation::EndObservationPass();
		FAngelscriptBindExecutionObservation::RecordExecutedBind(AfterPassName);

		const FAngelscriptBindExecutionSnapshot Snapshot = FAngelscriptBindExecutionObservation::GetLastSnapshot();
		bool bOk = true;
		bOk &= this->Assert.IsFalse(Snapshot.ExecutedBindNames.Contains(BeforePassName), TEXT("BindConfig.ExecutionObservationOnlyRecordsWithinActivePass should ignore records before BeginObservationPass"));
		bOk &= this->Assert.IsTrue(Snapshot.ExecutedBindNames.Contains(DuringPassName), TEXT("BindConfig.ExecutionObservationOnlyRecordsWithinActivePass should accept records while the pass is active"));
		bOk &= this->Assert.IsFalse(Snapshot.ExecutedBindNames.Contains(AfterPassName), TEXT("BindConfig.ExecutionObservationOnlyRecordsWithinActivePass should ignore records after EndObservationPass"));
		(void)bOk;
	}
};
#endif
