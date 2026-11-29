#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Testing/AngelscriptBindExecutionObservation.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if WITH_ANGELSCRIPT_TESTS
namespace DirectBindCollectionExecutionCoveragePrivate
{
	using UE::Angelscript::Private::FAngelscriptBindCollection;
	using ::FAngelscriptBindRecord;

	static int32 CallbackInvocationCount = 0;
	static int32 LaterProviderInvocationCount = 0;
	static TArray<FName> CallbackSequence;

	static int32 CDECL ReturnFailureFixtureValue()
	{
		return 7;
	}

	static int32 CDECL ReturnPostFailureFixtureValue()
	{
		return 11;
	}

	static void RegisterDuplicateGlobalFunction(FAngelscriptBinds& Binds)
	{
		Binds.BindGlobalFunctionForTarget("int DirectBindFailureFixture()", &ReturnFailureFixtureValue);
		Binds.BindGlobalFunctionForTarget("int DirectBindFailureFixture()", &ReturnFailureFixtureValue);
		Binds.BindGlobalFunctionForTarget("int DirectBindPostFailureFixture()", &ReturnPostFailureFixtureValue);
	}

	static void RecordLaterProvider(FAngelscriptBinds& Binds)
	{
		(void)Binds;
		++LaterProviderInvocationCount;
	}

	static void RecordInvocation(FAngelscriptBinds& Binds)
	{
		(void)Binds;
		++CallbackInvocationCount;
	}

	static void RecordAlpha(FAngelscriptBinds& Binds)
	{
		(void)Binds;
		CallbackSequence.Add(TEXT("Alpha"));
	}

	static void RecordBeta(FAngelscriptBinds& Binds)
	{
		(void)Binds;
		CallbackSequence.Add(TEXT("Beta"));
	}

	static void RecordGamma(FAngelscriptBinds& Binds)
	{
		(void)Binds;
		CallbackSequence.Add(TEXT("Gamma"));
	}

	static FAngelscriptBindRecord MakeRecord(
		const TCHAR* OwnerModule,
		const TCHAR* BindName,
		const EAngelscriptBindPhase Phase,
		FAngelscriptBindCallback Callback,
		const ANSICHAR* SourceFile,
		const int32 SourceLine)
	{
		FAngelscriptBindRecord Record;
		Record.OwnerModule = FName(OwnerModule);
		Record.BindName = FName(BindName);
		Record.Phase = Phase;
		Record.SourceFile = SourceFile;
		Record.SourceLine = SourceLine;
		Record.Callback = Callback;
		return Record;
	}

	static bool LoadRuntimeSource(const TCHAR* RelativePath, FString& OutSource)
	{
		return FFileHelper::LoadFileToString(
			OutSource,
			*FPaths::Combine(
				FPaths::ProjectPluginsDir(),
				TEXT("Angelscript/Source/AngelscriptRuntime"),
				RelativePath));
	}
    struct FCurrentCollectionRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentCollectionRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int CallbackHostSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };

    static asIScriptFunction* FindCurrentGlobal(asIScriptEngine& Engine,const ANSICHAR* Name)
    {
        for(asUINT Index=0;Index<Engine.GetGlobalFunctionCount();++Index)
        {
            auto* Function=Engine.GetGlobalFunctionByIndex(Index);
            if(Function && !Function->GetObjectType() && !*Function->GetNamespace() && FCStringAnsi::Strcmp(Function->GetName(),Name)==0)return Function;
        }
        return nullptr;
    }
    static bool VerifyActualDuplicateFailure(FAutomationTestBase& Test,FAngelscriptEngine& Engine,const FAngelscriptBinds& Binds)
    {
        const FString Fragment=TEXT("Failed in call to function 'RegisterGlobalFunction' with 'int DirectBindFailureFixture()'");
        int32 Matches=0;
        for(const auto& Bucket:Engine.Diagnostics)for(const auto& Diagnostic:Bucket.Value.Diagnostics)
            if(Diagnostic.bIsError && Diagnostic.Message.Contains(Fragment)){++Matches;Test.AddInfo(TEXT("ActualDuplicateRegistrationMessage: ")+Diagnostic.Message);}
        bool Passed=Test.TestEqual(TEXT("Original SDK registration error is captured exactly once"),Matches,1);
        Passed&=Test.TestTrue(TEXT("The actual failure is duplicate registration,not unsupported authoring"),Binds.GetRegistrationFailureDiagnostic().Contains(FString::Printf(TEXT("result %d "),int32(asALREADY_REGISTERED))));
        Passed&=Test.TestNotNull(TEXT("First registration actually exists before its duplicate fails"),FindCurrentGlobal(*Engine.GetScriptEngine(),"DirectBindFailureFixture"));
        Passed&=Test.TestNull(TEXT("No post-failure registration is published"),FindCurrentGlobal(*Engine.GetScriptEngine(),"DirectBindPostFailureFixture"));
        return Passed;
    }
struct FBindFixture_RuntimeDirectBindCollectionExecutionCoverageTests_DirectBindCollectionExecutionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using DirectBindCollectionExecutionCoverage = FBindFixture_RuntimeDirectBindCollectionExecutionCoverageTests_DirectBindCollectionExecutionCoverage_0;

public:
	void RepeatedExecutionReusesTheSealedBackingCollection()
	{
		FAngelscriptBindCollection Collection;
		FString Diagnostic;
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Gamma"), EAngelscriptBindPhase::Finalization, &RecordGamma, "C.cpp", 30), Diagnostic);
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Beta"), EAngelscriptBindPhase::ExplicitBindings, &RecordBeta, "B.cpp", 20), Diagnostic);
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Alpha"), EAngelscriptBindPhase::TypeDeclarations, &RecordAlpha, "A.cpp", 10), Diagnostic);
		if (!TestRunner->TestTrue(TEXT("The execution fixture should finalize"), Collection.Finalize(Diagnostic)))
		{
			return;
		}

		const void* const BackingData = Collection.GetRecords().GetData();
		FCurrentCollectionRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Owner=Runtime.Start(TEXT("ASCollectionExecution"));
		if(!TestRunner->TestNotNull(TEXT("Actual new Runtime collection callback owner"),Owner))return;
		FAngelscriptBinds Binds(*Owner);
		CallbackSequence.Reset();
		bool bPassed = true;
		bPassed &= TestRunner->TestTrue(TEXT("The first engine pass should execute"), Collection.Execute(Binds, Diagnostic));
		bPassed &= TestRunner->TestTrue(TEXT("The first engine pass should use phase order"), CallbackSequence == TArray<FName>({TEXT("Alpha"), TEXT("Beta"), TEXT("Gamma")}));
		CallbackSequence.Reset();
		bPassed &= TestRunner->TestTrue(TEXT("The second engine pass should execute"), Collection.Execute(Binds, Diagnostic));
		bPassed &= TestRunner->TestTrue(TEXT("The second engine pass should use the identical order"), CallbackSequence == TArray<FName>({TEXT("Alpha"), TEXT("Beta"), TEXT("Gamma")}));
		bPassed &= TestRunner->TestTrue(TEXT("Repeated execution should retain the same backing collection"), Collection.GetRecords().GetData() == BackingData);
		TestRunner->TestTrue(TEXT("Direct bind replay should reuse immutable metadata"), bPassed);
	}
	void LateRegistrationFailureRemainsStickyAndBlocksFutureEnginePreparation()
	{
		FAngelscriptBindCollection Collection;
		FString Diagnostic;
		Collection.Append(
			MakeRecord(
				TEXT("Owner"),
				TEXT("Initial"),
				EAngelscriptBindPhase::ExplicitBindings,
				&RecordInvocation,
				"Initial.cpp",
				30),
			Diagnostic);
		if (!TestRunner->TestTrue(TEXT("The late-registration fixture should seal"), Collection.Finalize(Diagnostic)))
		{
			return;
		}

		const void* const BackingData = Collection.GetRecords().GetData();
		const bool bLateAppendAccepted = Collection.Append(
			MakeRecord(
				TEXT("LateOwner"),
				TEXT("LateBind"),
				EAngelscriptBindPhase::GeneratedBindings,
				&RecordInvocation,
				"Late.cpp",
				40),
			Diagnostic);
		const FString FirstLateDiagnostic = Diagnostic;

		int32 ModuleLoadCount = 0;
		const TArray<FString> ModuleNames = {TEXT("MustNotLoad")};
		const bool bPrepared = Collection.PrepareForEngineInitialization(
			ModuleNames,
			[&ModuleLoadCount](const FName, FString&)
			{
				++ModuleLoadCount;
				return true;
			},
			Diagnostic);

		FCurrentCollectionRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Owner=Runtime.Start(TEXT("ASCollectionExecution"));
		if(!TestRunner->TestNotNull(TEXT("Actual new Runtime collection callback owner"),Owner))return;
		FAngelscriptBinds Binds(*Owner);
		CallbackInvocationCount = 0;
		FString ReplayDiagnostic;
		const bool bReplayed = Collection.Execute(Binds, ReplayDiagnostic);

		bool bPassed = true;
		bPassed &= TestRunner->TestFalse(TEXT("A bind declared after sealing must be rejected"), bLateAppendAccepted);
		bPassed &= TestRunner->TestFalse(TEXT("A remembered late bind must block future engine preparation"), bPrepared);
		bPassed &= TestRunner->TestEqual(TEXT("Sticky late failure must stop generated-module loading"), ModuleLoadCount, 0);
		bPassed &= TestRunner->TestFalse(TEXT("A remembered late bind must block future callback replay"), bReplayed);
		bPassed &= TestRunner->TestEqual(TEXT("Blocked replay must not invoke an existing callback"), CallbackInvocationCount, 0);
		bPassed &= TestRunner->TestTrue(
			TEXT("Preparation should preserve the first restart-required late-bind diagnostic"),
			Diagnostic == FirstLateDiagnostic
				&& Diagnostic.Contains(TEXT("restart"))
				&& Diagnostic.Contains(TEXT("LateOwner"))
				&& Diagnostic.Contains(TEXT("LateBind"))
				&& Diagnostic.Contains(TEXT("Late.cpp:40")));
		bPassed &= TestRunner->TestEqual(
			TEXT("Replay should report the same first late-bind failure"),
			ReplayDiagnostic,
			FirstLateDiagnostic);
		bPassed &= TestRunner->TestTrue(
			TEXT("Sticky failure must not mutate or replace the sealed callback backing"),
			Collection.GetRecords().Num() == 1 && Collection.GetRecords().GetData() == BackingData);
		TestRunner->TestTrue(TEXT("Late direct-bind registration should remain fail-closed until restart"), bPassed);
	}
	void PhaseWindowsExecuteEachCallbackExactlyOnceAcrossMixedMigration()
	{
		FAngelscriptBindCollection Collection;
		FString Diagnostic;
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Gamma"), EAngelscriptBindPhase::Finalization, &RecordGamma, "C.cpp", 30), Diagnostic);
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Beta"), EAngelscriptBindPhase::ExplicitBindings, &RecordBeta, "B.cpp", 20), Diagnostic);
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Alpha"), EAngelscriptBindPhase::TypeDeclarations, &RecordAlpha, "A.cpp", 10), Diagnostic);
		if (!TestRunner->TestTrue(TEXT("The phase-window fixture should finalize"), Collection.Finalize(Diagnostic)))
		{
			return;
		}

		FCurrentCollectionRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Owner=Runtime.Start(TEXT("ASCollectionExecution"));
		if(!TestRunner->TestNotNull(TEXT("Actual new Runtime collection callback owner"),Owner))return;
		FAngelscriptBinds Binds(*Owner);
		CallbackSequence.Reset();
		bool bPassed = true;
		bPassed &= TestRunner->TestTrue(
			TEXT("The early phase window should execute"),
			Collection.Execute(Binds, EAngelscriptBindPhase::TypeDeclarations, EAngelscriptBindPhase::TypeInfrastructure, Diagnostic));
		bPassed &= TestRunner->TestTrue(
			TEXT("Only type-declaration callbacks should run before legacy compatibility callbacks"),
			CallbackSequence == TArray<FName>({TEXT("Alpha")}));
		bPassed &= TestRunner->TestTrue(
			TEXT("The late phase window should execute"),
			Collection.Execute(Binds, EAngelscriptBindPhase::ExplicitBindings, EAngelscriptBindPhase::Finalization, Diagnostic));
		bPassed &= TestRunner->TestTrue(
			TEXT("The two non-overlapping windows should execute every callback exactly once and in phase order"),
			CallbackSequence == TArray<FName>({TEXT("Alpha"), TEXT("Beta"), TEXT("Gamma")}));
		bPassed &= TestRunner->TestFalse(
			TEXT("An inverted phase window must fail closed"),
			Collection.Execute(Binds, EAngelscriptBindPhase::Finalization, EAngelscriptBindPhase::ExplicitBindings, Diagnostic));
		bPassed &= TestRunner->TestTrue(TEXT("The inverted-window diagnostic should identify the invalid range"), Diagnostic.Contains(TEXT("inverted")));
		TestRunner->TestTrue(TEXT("Direct bind phase-window replay should support mixed migration"), bPassed);
	}
	void PerEngineExecutionRecordsProvidersPhaseTotalsEpochAndTopNLines()
	{
		FCurrentCollectionRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);
		FAngelscriptEngine* EngineA=RuntimeA.Start(TEXT("ASCollectionExecutionA"));
		FAngelscriptEngine* EngineB=RuntimeB.Start(TEXT("ASCollectionExecutionB"));
		ASSERT_THAT(IsTrue(EngineA!=nullptr && EngineB!=nullptr, TEXT("The per-engine observation test should create two engines")));

		FAngelscriptBindExecutionObservation::Reset();
		FAngelscriptBindCollection Collection;
		FString Diagnostic;
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Type"), EAngelscriptBindPhase::TypeDeclarations, &RecordAlpha, "A.cpp", 10), Diagnostic);
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Manual"), EAngelscriptBindPhase::ExplicitBindings, &RecordBeta, "B.cpp", 20), Diagnostic);
		Collection.Append(MakeRecord(TEXT("Owner"), TEXT("Final"), EAngelscriptBindPhase::Finalization, &RecordGamma, "C.cpp", 30), Diagnostic);
		ASSERT_THAT(IsTrue(Collection.Finalize(Diagnostic), TEXT("The per-engine observation fixture should finalize")));

		FAngelscriptBinds BindsA(*EngineA);
		ASSERT_THAT(IsTrue(Collection.Execute(BindsA, Diagnostic), TEXT("Engine A should execute the observed callbacks")));
		const FAngelscriptBindExecutionSnapshot SnapshotA =
			FAngelscriptBindExecutionObservation::GetLastSnapshot();
		FAngelscriptBinds BindsB(*EngineB);
		ASSERT_THAT(IsTrue(Collection.Execute(BindsB, Diagnostic), TEXT("Engine B should execute the observed callbacks")));
		const FAngelscriptBindExecutionSnapshot SnapshotB =
			FAngelscriptBindExecutionObservation::GetLastSnapshot();
		const TArray<FString> TopLines =
			FAngelscriptBindExecutionObservation::BuildTopCallbackLogLines(SnapshotB, 2);

		bool bPassed = true;
		bPassed &= TestRunner->TestEqual(TEXT("Each engine pass should record all providers"), SnapshotB.ProviderRecords.Num(), 3);
		bPassed &= TestRunner->TestTrue(
			TEXT("Two engines should receive distinct observation identities and epochs"),
			SnapshotA.EngineIdentity != SnapshotB.EngineIdentity
				&& SnapshotA.ExecutionEpoch != SnapshotB.ExecutionEpoch);
		bPassed &= TestRunner->TestEqual(TEXT("Execution observation should expose seven phase totals"), SnapshotB.PhaseTotals.Num(), 7);
		bPassed &= TestRunner->TestTrue(
			TEXT("Selected phase totals should exactly match attempted and successful providers"),
			SnapshotB.PhaseTotals[static_cast<int32>(EAngelscriptBindPhase::TypeDeclarations)].AttemptedCount == 1
				&& SnapshotB.PhaseTotals[static_cast<int32>(EAngelscriptBindPhase::ExplicitBindings)].SucceededCount == 1
				&& SnapshotB.PhaseTotals[static_cast<int32>(EAngelscriptBindPhase::Finalization)].SucceededCount == 1);
		bPassed &= TestRunner->TestTrue(
			TEXT("A successful callback pass should be publication-eligible but not claim actual publication"),
			SnapshotB.PublicationEligibility == EAngelscriptBindPublicationEligibility::Eligible
				&& !SnapshotB.bPublicationResultRecorded);
		bPassed &= TestRunner->TestEqual(TEXT("Top-N formatting should honor the requested limit"), TopLines.Num(), 2);
		for (const FString& Line : TopLines)
		{
			bPassed &= TestRunner->TestTrue(
				TEXT("Top-N lines should expose stable engine/epoch/owner/bind/phase/status/duration columns"),
				Line.Contains(TEXT("engine="))
					&& Line.Contains(TEXT("epoch="))
					&& Line.Contains(TEXT("owner="))
					&& Line.Contains(TEXT("bind="))
					&& Line.Contains(TEXT("phase="))
					&& Line.Contains(TEXT("status="))
					&& Line.Contains(TEXT("duration_ms=")));
		}
		TestRunner->TestTrue(TEXT("Per-engine direct callback observation should be exact and queryable"), bPassed);
	}
	void RegistrationFailureStopsLaterProvidersAndRetainsContext()
	{
		FAngelscriptBindCollection Collection;
		FString Diagnostic;
		Collection.Append(MakeRecord(TEXT("FailureOwner"), TEXT("FailureProvider"), EAngelscriptBindPhase::ExplicitBindings, &RegisterDuplicateGlobalFunction, "FailureProvider.cpp", 73), Diagnostic);
		Collection.Append(MakeRecord(TEXT("LaterOwner"), TEXT("LaterProvider"), EAngelscriptBindPhase::Finalization, &RecordLaterProvider, "LaterProvider.cpp", 91), Diagnostic);
		if (!TestRunner->TestTrue(TEXT("The failure fixture should finalize"), Collection.Finalize(Diagnostic)))
		{
			return;
		}

		FCurrentCollectionRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASCollectionFailure"));
		if (!TestRunner->TestTrue(TEXT("The failure fixture should create an explicit engine"), Engine!=nullptr))
		{
			return;
		}

		FAngelscriptBinds Binds(*Engine);
		LaterProviderInvocationCount = 0;

		bool bPassed = true;
		bPassed &= TestRunner->TestFalse(TEXT("A rejected direct registration should fail collection execution"), Collection.Execute(Binds, Diagnostic));
		TestRunner->TestTrue(TEXT("Actual current duplicate-registration diagnostic contract"),VerifyActualDuplicateFailure(*TestRunner,*Engine,Binds));
		bPassed &= TestRunner->TestEqual(TEXT("Providers after the first failure must not execute"), LaterProviderInvocationCount, 0);
		bPassed &= TestRunner->TestTrue(
			TEXT("Registrations later in the failing provider must not mutate the engine"),
			FindCurrentGlobal(*Engine->GetScriptEngine(),"DirectBindPostFailureFixture") == nullptr);
		bPassed &= TestRunner->TestTrue(TEXT("The first failure should identify the provider"), Diagnostic.Contains(TEXT("FailureOwner")) && Diagnostic.Contains(TEXT("FailureProvider")));
		bPassed &= TestRunner->TestTrue(TEXT("The first failure should identify phase and source"), Diagnostic.Contains(TEXT("ExplicitBindings")) && Diagnostic.Contains(TEXT("FailureProvider.cpp:73")));
		bPassed &= TestRunner->TestTrue(TEXT("The first failure should retain the rejected declaration"), Diagnostic.Contains(TEXT("DirectBindFailureFixture")));
		TestRunner->TestTrue(TEXT("Direct bind registration failures should stop execution with actionable context"), bPassed);
	}
	void AbortedExecutionRecordsFirstFailureAndBlocksPublication()
	{
		FCurrentCollectionRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASCollectionFailure"));
		ASSERT_THAT(IsTrue(Engine!=nullptr, TEXT("The aborted observation test should create an explicit engine")));

		FAngelscriptBindExecutionObservation::Reset();
		FAngelscriptBindCollection Collection;
		FString Diagnostic;
		Collection.Append(MakeRecord(TEXT("FailureOwner"), TEXT("FailureProvider"), EAngelscriptBindPhase::ExplicitBindings, &RegisterDuplicateGlobalFunction, "FailureProvider.cpp", 73), Diagnostic);
		Collection.Append(MakeRecord(TEXT("LaterOwner"), TEXT("LaterProvider"), EAngelscriptBindPhase::Finalization, &RecordLaterProvider, "LaterProvider.cpp", 91), Diagnostic);
		ASSERT_THAT(IsTrue(Collection.Finalize(Diagnostic), TEXT("The aborted observation fixture should finalize")));

		FAngelscriptBinds Binds(*Engine);
		LaterProviderInvocationCount = 0;

		ASSERT_THAT(IsFalse(Collection.Execute(Binds, Diagnostic), TEXT("The duplicate registration should abort execution")));
		TestRunner->TestTrue(TEXT("Actual current duplicate-registration diagnostic contract"),VerifyActualDuplicateFailure(*TestRunner,*Engine,Binds));
		FAngelscriptBindExecutionObservation::RecordPublicationResult(Engine, false);
		const FAngelscriptBindExecutionSnapshot Snapshot =
			FAngelscriptBindExecutionObservation::GetLastSnapshot();

		bool bPassed = true;
		bPassed &= TestRunner->TestTrue(
			TEXT("The failed callback should be the only reported provider"),
			Snapshot.ProviderRecords.Num() == 1
				&& Snapshot.ProviderRecords[0].Status == EAngelscriptBindProviderStatus::Failed);
		bPassed &= TestRunner->TestTrue(
			TEXT("Aborted execution should retain the first actionable failure"),
			Snapshot.bExecutionAborted
				&& Snapshot.FirstFailureDiagnostic.Contains(TEXT("DirectBindFailureFixture")));
		bPassed &= TestRunner->TestTrue(
			TEXT("The failure phase should report one attempt, zero successes, and one failure"),
			Snapshot.PhaseTotals[static_cast<int32>(EAngelscriptBindPhase::ExplicitBindings)].AttemptedCount == 1
				&& Snapshot.PhaseTotals[static_cast<int32>(EAngelscriptBindPhase::ExplicitBindings)].SucceededCount == 0
				&& Snapshot.PhaseTotals[static_cast<int32>(EAngelscriptBindPhase::ExplicitBindings)].FailedCount == 1);
		bPassed &= TestRunner->TestTrue(
			TEXT("A failed pass should be publication-blocked and record the actual not-published decision"),
			Snapshot.PublicationEligibility == EAngelscriptBindPublicationEligibility::Blocked
				&& Snapshot.bPublicationResultRecorded
				&& !Snapshot.bPublished
				&& LaterProviderInvocationCount == 0);
		TestRunner->TestTrue(TEXT("Aborted direct callback observation should fail closed"), bPassed);
	}
};

TEST_CASE("AngelscriptBind.Bindings.DirectBindCollectionExecutionCoverage.RepeatedExecutionReusesTheSealedBackingCollection", "[Bindings][DirectBindCollectionExecutionCoverage]")
{
	FBindFixture_RuntimeDirectBindCollectionExecutionCoverageTests_DirectBindCollectionExecutionCoverage_0 FixtureInstance;
	FixtureInstance.RepeatedExecutionReusesTheSealedBackingCollection();
}
TEST_CASE("AngelscriptBind.Bindings.DirectBindCollectionExecutionCoverage.LateRegistrationFailureRemainsStickyAndBlocksFutureEnginePreparation", "[Bindings][DirectBindCollectionExecutionCoverage]")
{
	FBindFixture_RuntimeDirectBindCollectionExecutionCoverageTests_DirectBindCollectionExecutionCoverage_0 FixtureInstance;
	FixtureInstance.LateRegistrationFailureRemainsStickyAndBlocksFutureEnginePreparation();
}
TEST_CASE("AngelscriptBind.Bindings.DirectBindCollectionExecutionCoverage.PhaseWindowsExecuteEachCallbackExactlyOnceAcrossMixedMigration", "[Bindings][DirectBindCollectionExecutionCoverage]")
{
	FBindFixture_RuntimeDirectBindCollectionExecutionCoverageTests_DirectBindCollectionExecutionCoverage_0 FixtureInstance;
	FixtureInstance.PhaseWindowsExecuteEachCallbackExactlyOnceAcrossMixedMigration();
}
TEST_CASE("AngelscriptBind.Bindings.DirectBindCollectionExecutionCoverage.PerEngineExecutionRecordsProvidersPhaseTotalsEpochAndTopNLines", "[Bindings][DirectBindCollectionExecutionCoverage]")
{
	FBindFixture_RuntimeDirectBindCollectionExecutionCoverageTests_DirectBindCollectionExecutionCoverage_0 FixtureInstance;
	FixtureInstance.PerEngineExecutionRecordsProvidersPhaseTotalsEpochAndTopNLines();
}
TEST_CASE("AngelscriptBind.Bindings.DirectBindCollectionExecutionCoverage.RegistrationFailureStopsLaterProvidersAndRetainsContext", "[Bindings][DirectBindCollectionExecutionCoverage]")
{
	FBindFixture_RuntimeDirectBindCollectionExecutionCoverageTests_DirectBindCollectionExecutionCoverage_0 FixtureInstance;
	FixtureInstance.RegistrationFailureStopsLaterProvidersAndRetainsContext();
}
TEST_CASE("AngelscriptBind.Bindings.DirectBindCollectionExecutionCoverage.AbortedExecutionRecordsFirstFailureAndBlocksPublication", "[Bindings][DirectBindCollectionExecutionCoverage]")
{
	FBindFixture_RuntimeDirectBindCollectionExecutionCoverageTests_DirectBindCollectionExecutionCoverage_0 FixtureInstance;
	FixtureInstance.AbortedExecutionRecordsFirstFailureAndBlocksPublication();
}

}
#endif
