#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include <memory>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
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

TEST_CLASS_WITH_FLAGS(VMSourceGlobals, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(MutableScalarStartsAtZeroAndPersistsBetweenCalls)
	{
		FScriptGlobalFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Error));
		ASSERT_THAT(IsNull(Fixture.Global->GetAddressOfValue(), TEXT("Immutable declarations do not store runtime cells")));
		ASSERT_THAT(IsNotNull(Fixture.Engine.Ptr->FindBoundGlobalStorage(Fixture.Global->GetStableKey())));
		ASSERT_THAT(AreEqual(1, Fixture.CallNext()));
		ASSERT_THAT(AreEqual(2, Fixture.CallNext()));
	}
	TEST_METHOD(EquivalentPrivateDefinitionsHaveIndependentEngineStorage)
	{
		FScriptGlobalFixture A, B;
		ASSERT_THAT(IsTrue(A.Start(), *A.Error));
		ASSERT_THAT(IsTrue(B.Start(), *B.Error));
		ASSERT_THAT(IsTrue(A.Global->GetStableKey() == B.Global->GetStableKey()));
		ASSERT_THAT(IsTrue(A.Engine.Ptr->FindBoundGlobalStorage(A.Global->GetStableKey())
			!= B.Engine.Ptr->FindBoundGlobalStorage(B.Global->GetStableKey())));
		ASSERT_THAT(AreEqual(1, A.CallNext()));
		ASSERT_THAT(AreEqual(2, A.CallNext()));
		ASSERT_THAT(AreEqual(1, B.CallNext()));
		A.Engine.Ptr->ShutDownAndRelease();
		A.Engine.Ptr = nullptr;
		ASSERT_THAT(AreEqual(2, B.CallNext(), TEXT("Retiring A does not clear B's storage")));
	}
	TEST_METHOD(RetirementRemovesBindingsAndCallableLookup)
	{
		FScriptGlobalFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Error));
		const auto Key = Fixture.Global->GetStableKey();
		ASSERT_THAT(AreEqual(1, Fixture.CallNext()));
		const auto FunctionKey = Fixture.Next->GetStableKey();
		asCDefinitions* Sets[] = {Fixture.Definitions};
		Fixture.Engine.Ptr->RetireDefinitionSets(MakeArrayView(Sets));
		// Retiring an owned definition set invalidates borrowed declaration pointers.
		// New callers must resolve stable keys through the receiving Engine.
		ASSERT_THAT(IsNull(Fixture.Engine.Ptr->FindGlobalProperty(Key)));
		ASSERT_THAT(IsNull(Fixture.Engine.Ptr->FindBoundGlobalStorage(Key)));
		ASSERT_THAT(IsNull(Fixture.Engine.Ptr->FindFunction(FunctionKey)));
		ASSERT_THAT(IsNull(Fixture.Engine.Ptr->FindPublishedExecutable(FunctionKey)));
	}
	TEST_METHOD(SnapshotRetainsGlobalStorageUntilItsLastLease)
	{
		FScriptGlobalFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Error));
		void* Storage = nullptr;
		std::weak_ptr<void> Lifetime = Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Fixture.Global->GetStableKey(), Storage);
		ASSERT_THAT(IsNotNull(Storage));
		ASSERT_THAT(IsFalse(Lifetime.expired()));
		asCDefinitions* Sets[] = {Fixture.Definitions};
		Fixture.Engine.Ptr->RetireDefinitionSets(MakeArrayView(Sets));
		Fixture.Engine.Ptr->ShutDownAndRelease();
		Fixture.Engine.Ptr = nullptr;
		ASSERT_THAT(IsFalse(Lifetime.expired(), TEXT("A caller-held executable owns its captured cell after Engine shutdown")));
		Fixture.Snapshot->Release();
		Fixture.Snapshot = nullptr;
		ASSERT_THAT(IsTrue(Lifetime.expired(), TEXT("Retired storage is released with the final executable lease")));
	}
	TEST_METHOD(WideNarrowAndFloatingGlobalsUseTheirDeclaredStorage)
	{
		FScriptGlobalFixture Fixture(TEXT("int64 Wide; uint8 Byte; double Fraction; int Next() { Wide = 4294967296; Wide += 7; Byte = 250; Byte += 10; Fraction = 9.5; Fraction -= 2.0; return int(Wide - 4294967296) * 10 + int(Byte) + int(Fraction * 2.0); }"));
		ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Error));
		ASSERT_THAT(AreEqual(89, Fixture.CallNext()));
	}

	TEST_METHOD(ExplicitInitializationRunsOnceForTheReceivingEngine)
	{
		FScriptGlobalFixture Fixture(TEXT("int Counter = 23; int Next() { Counter += 1; return Counter; }"));
		ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Error));
		FString Diagnostic;
		ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
		ASSERT_THAT(AreEqual(24, Fixture.CallNext()));
		ASSERT_THAT(AreEqual(asSUCCESS, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
		ASSERT_THAT(AreEqual(25, Fixture.CallNext(), TEXT("A repeated initialization phase preserves live storage")));
	}
	TEST_METHOD(EquivalentInitializerDefinitionsUseIndependentEngineState)
	{
		const FString Source(TEXT("int Counter = 23; int Next() { Counter += 1; return Counter; }"));
		FScriptGlobalFixture A(Source), B(Source);
		ASSERT_THAT(IsTrue(A.Start(), *A.Error));
		ASSERT_THAT(IsTrue(B.Start(), *B.Error));
		ASSERT_THAT(IsTrue(A.Global->GetStableKey() == B.Global->GetStableKey()));
		FString Diagnostic;
		ASSERT_THAT(AreEqual(asSUCCESS, A.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
		ASSERT_THAT(AreEqual(24, A.CallNext()));
		ASSERT_THAT(AreEqual(asSUCCESS, B.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
		ASSERT_THAT(AreEqual(24, B.CallNext()));
		ASSERT_THAT(AreEqual(25, A.CallNext()));
	}
	TEST_METHOD(FailedInitializationRemainsRejectedForTheLiveEngine)
	{
		FScriptGlobalFixture Fixture(TEXT("int Zero; int Counter = 100 / Zero; int Next() { return Counter; }"));
		ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Error));
		FString Diagnostic;
		ASSERT_THAT(AreEqual(asINIT_GLOBAL_VARS_FAILED, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic)));
		ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("Counter")), *Diagnostic));
		ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("Divide by zero")), *Diagnostic));
		ASSERT_THAT(AreEqual(asINIT_GLOBAL_VARS_FAILED, Fixture.Engine.Ptr->InitializeScriptGlobals(Diagnostic)));
		ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("previously failed")), *Diagnostic));
	}

    TEST_METHOD(RetiringOlderDefinitionsPreservesReplacementCellsAndExecutableLookup)
    {
        FScriptGlobalFixture Old(TEXT("int Counter = 1; int Next() { Counter += 1; return Counter; }"));
        ASSERT_THAT(IsTrue(Old.Start(),*Old.Error));
        FString Diagnostic;
        ASSERT_THAT(AreEqual(asSUCCESS,Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic),*Diagnostic));
        ASSERT_THAT(AreEqual(2,Old.CallNext()));
        const auto GlobalKey=Old.Global->GetStableKey();
        const auto FunctionKey=Old.Next->GetStableKey();
        asCDefinitions* OldSets[]={Old.Definitions};
        Old.Engine.Ptr->UnpublishDefinitionSets(MakeArrayView(OldSets));

        FSourceExecutionInput Input{TEXT("int Counter = 10; int Next() { Counter += 10; return Counter; }")};
        asCBuilder Builder{Input.Sources,Input.Options};
        ASSERT_THAT(IsTrue(Builder.RunThrough(),*DescribeBuilderFailure(Builder)));
        asCDefinitions* Definitions=Builder.GetDefinitions();
        asCGlobalProperty* Global=Definitions->GetGlobalProperties()[0];
        asCScriptFunction* Next=FindSourceFunction(Builder,"Next");
        ASSERT_THAT(IsTrue(GlobalKey==Global->GetStableKey()));
        ASSERT_THAT(IsTrue(FunctionKey==Next->GetStableKey()));
        auto Emitted=EmitFromSession(Builder);
        ASSERT_THAT(IsNotNull(Emitted.Image.Get()));
        // This probe exercises SDK definition replacement without another module shell.
        // Registering a second CompileOutput named Main would fail module-name validation.
        (void)Definitions->TakeEmittedByteCode();
        asCEngineCompileRegistration Registration(*Old.Engine.Ptr);
        TArray<TUniquePtr<asCDefinitions>> Units; Units.Add(Builder.TakeDefinitions());
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,Registration.Register(MoveTemp(Units))));
        struct FLocalExecutableLease { asCExecutableSnapshot* Ptr=nullptr; ~FLocalExecutableLease(){if(Ptr)Ptr->Release();} } Snapshot;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded,asLinkByteCodeImage(*Old.Engine.Ptr,*Emitted.Image,Snapshot.Ptr)));
        auto Call=[&]()
        {
            asIScriptContext* Context=Old.Engine.Ptr->CreateContext();
            const bool Prepared=Context->Prepare(Next)==asSUCCESS;
            const bool Finished=Prepared && Context->Execute()==asEXECUTION_FINISHED;
            const int32 Value=Finished?int32(Context->GetReturnDWord()):MIN_int32;
            Context->Release(); return Value;
        };
        ASSERT_THAT(AreEqual(asSUCCESS,Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic),*Diagnostic));
        ASSERT_THAT(AreEqual(20,Call()));
        void* Cell=Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey);
        ASSERT_THAT(IsNotNull(Cell));
        Old.Engine.Ptr->RetireDefinitionSets(MakeArrayView(OldSets));
        ASSERT_THAT(IsTrue(Global==Old.Engine.Ptr->FindGlobalProperty(GlobalKey)));
        ASSERT_THAT(IsTrue(Cell==Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey)));
        ASSERT_THAT(IsTrue(Next==Old.Engine.Ptr->FindFunction(FunctionKey)));
        ASSERT_THAT(IsNotNull(Old.Engine.Ptr->FindPublishedExecutable(FunctionKey)));
        ASSERT_THAT(AreEqual(30,Call()));
        TestRunner->AddInfo(TEXT("Definition retirement identity: oldRetired=1 replacementGlobal=1 sameReplacementCell=1 replacementFunction=1 publishedExecutable=1 currentInitializer=1 newCalls=20,30"));
    }

	TEST_METHOD(ReplacementRollbackRestoresMutableCellCodeAndAllowsCorrectedRetry)
	{
		FScriptGlobalFixture Old(TEXT("int Counter = 1; int Next() { Counter += 1; return Counter; }"));
		ASSERT_THAT(IsTrue(Old.Start(), *Old.Error));
		FString Diagnostic;
		ASSERT_THAT(AreEqual(asSUCCESS, Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
		ASSERT_THAT(AreEqual(2, Old.CallNext()));
		const auto GlobalKey = Old.Global->GetStableKey();
		const auto FunctionKey = Old.Next->GetStableKey();
		void* OriginalCell = Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey);
		auto* OriginalCode = Old.Engine.Ptr->FindPublishedExecutable(FunctionKey);
		asCDefinitions* OldSets[] = {Old.Definitions};
		ASSERT_THAT(IsTrue(Old.Engine.Ptr->BeginDefinitionReplacement(Diagnostic), *Diagnostic));
		ASSERT_THAT(IsFalse(Old.Engine.Ptr->BeginDefinitionReplacement(Diagnostic)));
		ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("busy")), *Diagnostic));
		Old.Engine.Ptr->UnpublishDefinitionSets(MakeArrayView(OldSets));
		FReplacementGlobalCandidate Broken(*Old.Engine.Ptr, TEXT("int Counter = 100; int Zero; int Broken = 1 / Zero; int Next() { Counter += 10; return Counter; }"));
		ASSERT_THAT(IsTrue(Broken.Start(), *Broken.Error));
		ASSERT_THAT(IsTrue(OriginalCell == Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey)));
		ASSERT_THAT(IsNotNull(Broken.Global("Broken")));
		const auto BrokenKey = Broken.Global("Broken")->GetStableKey();
		ASSERT_THAT(AreEqual(asINIT_GLOBAL_VARS_FAILED, Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic)));
		ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("Divide by zero")), *Diagnostic));
		ASSERT_THAT(AreEqual(12, Broken.CallNext(), TEXT("Candidate execution mutates the preserved cell before rejection")));
		Old.Engine.Ptr->RetireDefinitionSets(MakeArrayView(OldSets));
		ASSERT_THAT(IsTrue(Old.Next->engine == Old.Engine.Ptr, TEXT("Previous metadata remains callable until acceptance")));
		ASSERT_THAT(IsTrue(Old.Engine.Ptr->RollbackDefinitionReplacement(&Diagnostic), *Diagnostic));
		ASSERT_THAT(IsTrue(Old.Global == Old.Engine.Ptr->FindGlobalProperty(GlobalKey)));
		ASSERT_THAT(IsTrue(Old.Next == Old.Engine.Ptr->FindFunction(FunctionKey)));
		ASSERT_THAT(IsTrue(OriginalCode == Old.Engine.Ptr->FindPublishedExecutable(FunctionKey)));
		ASSERT_THAT(IsTrue(OriginalCell == Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey)));
		ASSERT_THAT(IsNull(Old.Engine.Ptr->FindGlobalProperty(BrokenKey)));
		ASSERT_THAT(IsNull(Old.Engine.Ptr->FindBoundGlobalStorage(BrokenKey)));
		ASSERT_THAT(AreEqual(3, Old.CallNext(), TEXT("Rollback restores value2 before old code increments it")));
		ASSERT_THAT(IsTrue(Old.Engine.Ptr->BeginDefinitionReplacement(Diagnostic), *Diagnostic));
		Old.Engine.Ptr->UnpublishDefinitionSets(MakeArrayView(OldSets));
		FReplacementGlobalCandidate Repaired(*Old.Engine.Ptr, TEXT("int Counter = 500; int Next() { Counter += 20; return Counter; }"));
		ASSERT_THAT(IsTrue(Repaired.Start(), *Repaired.Error));
		ASSERT_THAT(AreEqual(asSUCCESS, Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
		ASSERT_THAT(AreEqual(23, Repaired.CallNext(), TEXT("An initialized live global is not reset to the new declaration's500")));
		Old.Engine.Ptr->RetireDefinitionSets(MakeArrayView(OldSets));
		Old.Engine.Ptr->CommitDefinitionReplacement();
		ASSERT_THAT(IsTrue(Repaired.Next == Old.Engine.Ptr->FindFunction(FunctionKey)));
		ASSERT_THAT(IsTrue(OriginalCell == Old.Engine.Ptr->FindBoundGlobalStorage(GlobalKey)));
		ASSERT_THAT(AreEqual(43, Repaired.CallNext()));
		TestRunner->AddInfo(TEXT("SDK replacement rollback: oldCell=1 oldValue=1 oldCode=1 failedGlobalsRemoved=1 retiredOldDeferred=1 correctedRetry=1 acceptedLiveValue=1"));
	}
	TEST_METHOD(ReplacementRollbackRestoresOriginalAfterAnIncompatibleGlobalCell)
	{
		FScriptGlobalFixture Old(TEXT("int Counter = 1; int Next() { Counter += 1; return Counter; }"));
		ASSERT_THAT(IsTrue(Old.Start(), *Old.Error));
		FString Diagnostic;
		ASSERT_THAT(AreEqual(asSUCCESS, Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
		ASSERT_THAT(AreEqual(2, Old.CallNext()));
		const auto Key = Old.Global->GetStableKey();
		void* OriginalCell = Old.Engine.Ptr->FindBoundGlobalStorage(Key);
		ASSERT_THAT(IsTrue(Old.Engine.Ptr->BeginDefinitionReplacement(Diagnostic), *Diagnostic));
		asCDefinitions* OldSets[] = {Old.Definitions};
		Old.Engine.Ptr->UnpublishDefinitionSets(MakeArrayView(OldSets));
		FReplacementGlobalCandidate Changed(*Old.Engine.Ptr, TEXT("int64 Counter = 50; int Next() { Counter += 10; return int(Counter); }"));
		ASSERT_THAT(IsTrue(Changed.Start(), *Changed.Error));
		ASSERT_THAT(IsNotNull(Changed.Global("Counter")));
		ASSERT_THAT(IsTrue(Key == Changed.Global("Counter")->GetStableKey()));
		ASSERT_THAT(IsTrue(OriginalCell != Old.Engine.Ptr->FindBoundGlobalStorage(Key)));
		ASSERT_THAT(AreEqual(asSUCCESS, Old.Engine.Ptr->InitializeScriptGlobals(Diagnostic), *Diagnostic));
		ASSERT_THAT(AreEqual(60, Changed.CallNext()));
		ASSERT_THAT(IsTrue(Old.Engine.Ptr->RollbackDefinitionReplacement(&Diagnostic), *Diagnostic));
		ASSERT_THAT(IsTrue(OriginalCell == Old.Engine.Ptr->FindBoundGlobalStorage(Key)));
		ASSERT_THAT(IsTrue(Old.Global == Old.Engine.Ptr->FindGlobalProperty(Key)));
		ASSERT_THAT(AreEqual(3, Old.CallNext()));
		TestRunner->AddInfo(TEXT("SDK replacement incompatible cell: sameIdentity=1 distinctCandidateStorage=1 oldCellRestored=1 oldValueRetained=1"));
	}

};
#endif
