#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include <memory>


namespace VMSourceGlobalsFileHelpers
{
	struct FScriptGlobalFixture
	{
		FSourceExecutionInput Input{TEXT("int Counter; int Next() { Counter = Counter + 1; return Counter; }")};
		asCBuilder Builder{Input.Sources, Input.Options};
		FNativeEngineOwner Engine;
		asCDefinitions* Definitions = nullptr;
		asCGlobalProperty* Global = nullptr;
		asCScriptFunction* Next = nullptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		FString Error;
		FScriptGlobalFixture() = default;
		explicit FScriptGlobalFixture(const FString& Source) : Input(Source), Builder(Input.Sources, Input.Options) {}
		~FScriptGlobalFixture() { if (Snapshot) Snapshot->Release(); }
		bool Start()
		{
			if (!Builder.RunThrough()) { Error = DescribeBuilderFailure(Builder); return false; }
			Definitions = Builder.GetDefinitions();
			if (!Definitions || Definitions->GetGlobalProperties().Num() == 0) return false;
			Global = Definitions->GetGlobalProperties()[0];
			Next = FindSourceFunction(Builder, "Next");
			FSessionEmission Emitted = EmitFromSession(Builder);
			return Next && Emitted.Image
				&& RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded
				&& asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded;
		}
		int32 CallNext()
		{
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			const bool bPrepared = Context->Prepare(Next) == 0;
			const bool bFinished = bPrepared && Context->Execute() == asEXECUTION_FINISHED;
			const int32 Result = bFinished ? static_cast<int32>(Context->GetReturnDWord()) : MIN_int32;
			Context->Release();
			return Result;
		}
	};

	struct FReplacementGlobalCandidate
	{
		asCScriptEngine& Engine;
		FSourceExecutionInput Input;
		asCBuilder Builder;
		asCDefinitions* Definitions = nullptr;
		asCScriptFunction* Next = nullptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		FString Error;
		FReplacementGlobalCandidate(asCScriptEngine& InEngine, const FString& Source)
			: Engine(InEngine), Input(Source), Builder(Input.Sources, Input.Options) {}
		~FReplacementGlobalCandidate() { if (Snapshot) Snapshot->Release(); }
		bool Start()
		{
			if (!Builder.RunThrough()) { Error = DescribeBuilderFailure(Builder); return false; }
			Definitions = Builder.GetDefinitions();
			Next = FindSourceFunction(Builder, "Next");
			auto Emitted = EmitFromSession(Builder);
			if (!Definitions || !Next || !Emitted.Image) return false;
			(void)Definitions->TakeEmittedByteCode();
			asCEngineCompileRegistration Registration(Engine);
			TArray<TUniquePtr<asCDefinitions>> Units;
			Units.Add(Builder.TakeDefinitions());
			return Registration.Register(MoveTemp(Units)) == asERegistrationResult::Succeeded
				&& asLinkByteCodeImage(Engine, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded;
		}
		asCGlobalProperty* Global(const char* Name) const
		{
			if (Definitions)
				for (auto* Property : Definitions->GetGlobalProperties()) if (Property->name == Name) return Property;
			return nullptr;
		}
		int32 CallNext()
		{
			asIScriptContext* Context = Engine.CreateContext();
			const bool Prepared = Context && Context->Prepare(Next) == asSUCCESS;
			const bool Finished = Prepared && Context->Execute() == asEXECUTION_FINISHED;
			const int32 Result = Finished ? int32(Context->GetReturnDWord()) : MIN_int32;
			if (Context) Context->Release();
			return Result;
		}
	};

}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.MutableScalarStartsAtZeroAndPersistsBetweenCalls", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture Fixture;
	{ INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Fixture.Start()); }
	{ INFO(TCHAR_TO_UTF8(TEXT("Immutable declarations do not store runtime cells"))); CHECK(Fixture.Global->GetAddressOfValue() == nullptr); }
	REQUIRE(Fixture.Engine.Ptr->FindBoundGlobalStorage(Fixture.Global->GetStableKey()) != nullptr);
	CHECK(Fixture.CallNext() == 1);
	CHECK(Fixture.CallNext() == 2);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.EquivalentPrivateDefinitionsHaveIndependentEngineStorage", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture A, B;
	{ INFO(TCHAR_TO_UTF8(*A.Error)); CHECK(A.Start()); }
	{ INFO(TCHAR_TO_UTF8(*B.Error)); CHECK(B.Start()); }
	CHECK(A.Global->GetStableKey() == B.Global->GetStableKey());
	CHECK(A.Engine.Ptr->FindBoundGlobalStorage(A.Global->GetStableKey())
		!= B.Engine.Ptr->FindBoundGlobalStorage(B.Global->GetStableKey()));
	CHECK(A.CallNext() == 1);
	CHECK(A.CallNext() == 2);
	CHECK(B.CallNext() == 1);
	A.Engine.Ptr->ShutDownAndRelease();
	A.Engine.Ptr = nullptr;
	{ INFO(TCHAR_TO_UTF8(TEXT("Retiring A does not clear B's storage"))); CHECK(B.CallNext() == 2); }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.RetirementRemovesBindingsAndCallableLookup", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture Fixture;
	{ INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Fixture.Start()); }
	const auto Key = Fixture.Global->GetStableKey();
	CHECK(Fixture.CallNext() == 1);
	const auto FunctionKey = Fixture.Next->GetStableKey();
	asCDefinitions* Sets[] = {Fixture.Definitions};
	Fixture.Engine.Ptr->RetireDefinitionSets(MakeArrayView(Sets));
	// Retiring an owned definition set invalidates borrowed declaration pointers.
	// New callers must resolve stable keys through the receiving Engine.
	CHECK(Fixture.Engine.Ptr->FindGlobalProperty(Key) == nullptr);
	CHECK(Fixture.Engine.Ptr->FindBoundGlobalStorage(Key) == nullptr);
	CHECK(Fixture.Engine.Ptr->FindFunction(FunctionKey) == nullptr);
	CHECK(Fixture.Engine.Ptr->FindPublishedExecutable(FunctionKey) == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.SnapshotRetainsGlobalStorageUntilItsLastLease", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture Fixture;
	{ INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Fixture.Start()); }
	void* Storage = nullptr;
	std::weak_ptr<void> Lifetime = Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Fixture.Global->GetStableKey(), Storage);
	REQUIRE(Storage != nullptr);
	CHECK_FALSE(Lifetime.expired());
	asCDefinitions* Sets[] = {Fixture.Definitions};
	Fixture.Engine.Ptr->RetireDefinitionSets(MakeArrayView(Sets));
	Fixture.Engine.Ptr->ShutDownAndRelease();
	Fixture.Engine.Ptr = nullptr;
	{ INFO(TCHAR_TO_UTF8(TEXT("A caller-held executable owns its captured cell after Engine shutdown"))); CHECK_FALSE(Lifetime.expired()); }
	Fixture.Snapshot->Release();
	Fixture.Snapshot = nullptr;
	{ INFO(TCHAR_TO_UTF8(TEXT("Retired storage is released with the final executable lease"))); CHECK(Lifetime.expired()); }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.WideNarrowAndFloatingGlobalsUseTheirDeclaredStorage", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture Fixture(TEXT("int64 Wide; uint8 Byte; double Fraction; int Next() { Wide = 4294967296; Wide += 7; Byte = 250; Byte += 10; Fraction = 9.5; Fraction -= 2.0; return int(Wide - 4294967296) * 10 + int(Byte) + int(Fraction * 2.0); }"));
	{ INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Fixture.Start()); }
	CHECK(Fixture.CallNext() == 89);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.ExplicitInitializationRunsOnceForTheReceivingEngine", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture Fixture(TEXT("int Counter = 23; int Next() { Counter += 1; return Counter; }"));
	{ INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Fixture.Start()); }
	FString Diagnostic;
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
	CHECK(Fixture.CallNext() == 24);
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
	{ INFO(TCHAR_TO_UTF8(TEXT("A repeated initialization phase preserves live storage"))); CHECK(Fixture.CallNext() == 25); }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.EquivalentInitializerDefinitionsUseIndependentEngineState", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	const FString Source(TEXT("int Counter = 23; int Next() { Counter += 1; return Counter; }"));
	FScriptGlobalFixture A(Source), B(Source);
	{ INFO(TCHAR_TO_UTF8(*A.Error)); CHECK(A.Start()); }
	{ INFO(TCHAR_TO_UTF8(*B.Error)); CHECK(B.Start()); }
	CHECK(A.Global->GetStableKey() == B.Global->GetStableKey());
	FString Diagnostic;
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(A.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
	CHECK(A.CallNext() == 24);
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(B.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
	CHECK(B.CallNext() == 24);
	CHECK(A.CallNext() == 25);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.FailedInitializationRemainsRejectedForTheLiveEngine", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture Fixture(TEXT("int Zero; int Counter = 100 / Zero; int Next() { return Counter; }"));
	{ INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Fixture.Start()); }
	FString Diagnostic;
	CHECK(Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asINIT_GLOBAL_VARS_FAILED);
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Diagnostic.Contains(TEXT("Counter"))); }
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Diagnostic.Contains(TEXT("Divide by zero"))); }
	CHECK(Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asINIT_GLOBAL_VARS_FAILED);
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Diagnostic.Contains(TEXT("previously failed"))); }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.RetiringOlderDefinitionsPreservesReplacementCellsAndExecutableLookup", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

    FScriptGlobalFixture Old(TEXT("int Counter = 1; int Next() { Counter += 1; return Counter; }"));
    { INFO(TCHAR_TO_UTF8(*Old.Error)); CHECK(Old.Start()); }
    FString Diagnostic;
    { INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
    CHECK(Old.CallNext() == 2);
    const auto GlobalKey=Old.Global->GetStableKey();
    const auto FunctionKey=Old.Next->GetStableKey();
    asCDefinitions* OldSets[]={Old.Definitions};
    Old.Engine.Ptr->UnpublishDefinitionSets(MakeArrayView(OldSets));

    FSourceExecutionInput Input{TEXT("int Counter = 10; int Next() { Counter += 10; return Counter; }")};
    asCBuilder Builder{Input.Sources,Input.Options};
    { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(Builder.RunThrough()); }
    asCDefinitions* Definitions=Builder.GetDefinitions();
    asCGlobalProperty* Global=Definitions->GetGlobalProperties()[0];
    asCScriptFunction* Next=FindSourceFunction(Builder,"Next");
    CHECK(GlobalKey==Global->GetStableKey());
    CHECK(FunctionKey==Next->GetStableKey());
    auto Emitted=EmitFromSession(Builder);
    REQUIRE(Emitted.Image.Get() != nullptr);
    // This probe exercises SDK definition replacement without another module shell.
    // Registering a second CompileOutput named Main would fail module-name validation.
    (void)Definitions->TakeEmittedByteCode();
    asCEngineCompileRegistration Registration(*Old.Engine.Ptr);
    TArray<TUniquePtr<asCDefinitions>> Units; Units.Add(Builder.TakeDefinitions());
    CHECK(Registration.Register(MoveTemp(Units)) == asERegistrationResult::Succeeded);
    struct FLocalExecutableLease { asCExecutableSnapshot* Ptr=nullptr; ~FLocalExecutableLease(){if(Ptr)Ptr->Release();} } Snapshot;
    CHECK(asLinkByteCodeImage(*Old.Engine.Ptr,*Emitted.Image,Snapshot.Ptr) == asEByteCodeLinkStatus::Succeeded);
    auto Call=[&]()
    {
        asIScriptContext* Context=Old.Engine.Ptr->CreateContext();
        const bool Prepared=Context->Prepare(Next)==asSUCCESS;
        const bool Finished=Prepared && Context->Execute()==asEXECUTION_FINISHED;
        const int32 Value=Finished?int32(Context->GetReturnDWord()):MIN_int32;
        Context->Release(); return Value;
    };
    { INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
    CHECK(Call() == 20);
    void* Cell=Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey);
    REQUIRE(Cell != nullptr);
    Old.Engine.Ptr->RetireDefinitionSets(MakeArrayView(OldSets));
    CHECK(Global==Old.Engine.Ptr->FindGlobalProperty(GlobalKey));
    CHECK(Cell==Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey));
    CHECK(Next==Old.Engine.Ptr->FindFunction(FunctionKey));
    REQUIRE(Old.Engine.Ptr->FindPublishedExecutable(FunctionKey) != nullptr);
    CHECK(Call() == 30);
    INFO("Definition retirement identity: oldRetired=1 replacementGlobal=1 sameReplacementCell=1 replacementFunction=1 publishedExecutable=1 currentInitializer=1 newCalls=20,30");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.ReplacementRollbackRestoresMutableCellCodeAndAllowsCorrectedRetry", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture Old(TEXT("int Counter = 1; int Next() { Counter += 1; return Counter; }"));
	{ INFO(TCHAR_TO_UTF8(*Old.Error)); CHECK(Old.Start()); }
	FString Diagnostic;
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
	CHECK(Old.CallNext() == 2);
	const auto GlobalKey = Old.Global->GetStableKey();
	const auto FunctionKey = Old.Next->GetStableKey();
	void* OriginalCell = Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey);
	auto* OriginalCode = Old.Engine.Ptr->FindPublishedExecutable(FunctionKey);
	asCDefinitions* OldSets[] = {Old.Definitions};
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->BeginDefinitionReplacement(Diagnostic)); }
	CHECK_FALSE(Old.Engine.Ptr->BeginDefinitionReplacement(Diagnostic));
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Diagnostic.Contains(TEXT("busy"))); }
	Old.Engine.Ptr->UnpublishDefinitionSets(MakeArrayView(OldSets));
	FReplacementGlobalCandidate Broken(*Old.Engine.Ptr, TEXT("int Counter = 100; int Zero; int Broken = 1 / Zero; int Next() { Counter += 10; return Counter; }"));
	{ INFO(TCHAR_TO_UTF8(*Broken.Error)); CHECK(Broken.Start()); }
	CHECK(OriginalCell == Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey));
	REQUIRE(Broken.Global("Broken") != nullptr);
	const auto BrokenKey = Broken.Global("Broken")->GetStableKey();
	CHECK(Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asINIT_GLOBAL_VARS_FAILED);
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Diagnostic.Contains(TEXT("Divide by zero"))); }
	{ INFO(TCHAR_TO_UTF8(TEXT("Candidate execution mutates the preserved cell before rejection"))); CHECK(Broken.CallNext() == 12); }
	Old.Engine.Ptr->RetireDefinitionSets(MakeArrayView(OldSets));
	{ INFO(TCHAR_TO_UTF8(TEXT("Previous metadata remains callable until acceptance"))); CHECK(Old.Next->engine == Old.Engine.Ptr); }
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->RollbackDefinitionReplacement(&Diagnostic)); }
	CHECK(Old.Global == Old.Engine.Ptr->FindGlobalProperty(GlobalKey));
	CHECK(Old.Next == Old.Engine.Ptr->FindFunction(FunctionKey));
	CHECK(OriginalCode == Old.Engine.Ptr->FindPublishedExecutable(FunctionKey));
	CHECK(OriginalCell == Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey));
	CHECK(Old.Engine.Ptr->FindGlobalProperty(BrokenKey) == nullptr);
	CHECK(Old.Engine.Ptr->FindBoundGlobalStorage(BrokenKey) == nullptr);
	{ INFO(TCHAR_TO_UTF8(TEXT("Rollback restores value2 before old code increments it"))); CHECK(Old.CallNext() == 3); }
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->BeginDefinitionReplacement(Diagnostic)); }
	Old.Engine.Ptr->UnpublishDefinitionSets(MakeArrayView(OldSets));
	FReplacementGlobalCandidate Repaired(*Old.Engine.Ptr, TEXT("int Counter = 500; int Next() { Counter += 20; return Counter; }"));
	{ INFO(TCHAR_TO_UTF8(*Repaired.Error)); CHECK(Repaired.Start()); }
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
	{ INFO(TCHAR_TO_UTF8(TEXT("An initialized live global is not reset to the new declaration's500"))); CHECK(Repaired.CallNext() == 23); }
	Old.Engine.Ptr->RetireDefinitionSets(MakeArrayView(OldSets));
	Old.Engine.Ptr->CommitDefinitionReplacement();
	CHECK(Repaired.Next == Old.Engine.Ptr->FindFunction(FunctionKey));
	CHECK(OriginalCell == Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey));
	CHECK(Repaired.CallNext() == 43);
	INFO("SDK replacement rollback: oldCell=1 oldValue=1 oldCode=1 failedGlobalsRemoved=1 retiredOldDeferred=1 correctedRetry=1 acceptedLiveValue=1");
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceGlobals.ReplacementRollbackRestoresOriginalAfterAnIncompatibleGlobalCell", "[SourceExecution][VMSourceGlobals]")
{
	using namespace VMSourceGlobalsFileHelpers;

	FScriptGlobalFixture Old(TEXT("int Counter = 1; int Next() { Counter += 1; return Counter; }"));
	{ INFO(TCHAR_TO_UTF8(*Old.Error)); CHECK(Old.Start()); }
	FString Diagnostic;
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
	CHECK(Old.CallNext() == 2);
	const auto Key = Old.Global->GetStableKey();
	void* OriginalCell = Old.Engine.Ptr->FindBoundGlobalStorage(Key);
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->BeginDefinitionReplacement(Diagnostic)); }
	asCDefinitions* OldSets[] = {Old.Definitions};
	Old.Engine.Ptr->UnpublishDefinitionSets(MakeArrayView(OldSets));
	FReplacementGlobalCandidate Changed(*Old.Engine.Ptr, TEXT("int64 Counter = 50; int Next() { Counter += 10; return int(Counter); }"));
	{ INFO(TCHAR_TO_UTF8(*Changed.Error)); CHECK(Changed.Start()); }
	REQUIRE(Changed.Global("Counter") != nullptr);
	CHECK(Key == Changed.Global("Counter")->GetStableKey());
	CHECK(OriginalCell != Old.Engine.Ptr->FindBoundGlobalStorage(Key));
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic) == asSUCCESS); }
	CHECK(Changed.CallNext() == 60);
	{ INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Old.Engine.Ptr->RollbackDefinitionReplacement(&Diagnostic)); }
	CHECK(OriginalCell == Old.Engine.Ptr->FindBoundGlobalStorage(Key));
	CHECK(Old.Global == Old.Engine.Ptr->FindGlobalProperty(Key));
	CHECK(Old.CallNext() == 3);
	INFO("SDK replacement incompatible cell: sameIdentity=1 distinctCandidateStorage=1 oldCellRestored=1 oldValueRetained=1");
}

