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
};
#endif
