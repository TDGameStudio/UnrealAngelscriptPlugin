#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include "as_bytecode_verifier.h"
#include <memory>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    FString ReferenceGlobalSource(bool Initializer)
    {
        return FString(TEXT("int Destroyed; class Node { int Value = 73; Node@ Child; ~Node() { Destroyed += 1; } } "))
            + (Initializer ? TEXT("Node@ Root = Node(); ") : TEXT("Node@ Root; "))
            + TEXT("void Set() { Root = Node(); } void Clear() { Root = nullptr; } void Self() { Root = Root; } ")
            + TEXT("void Bind(Node@ Value) { Root = Value; } void SetFromLocal() { Node Local; Bind(Local); } void SetFromArgument() { Bind(Node()); } ")
            + TEXT("void SetChild() { Root.Child = Node(); } void ReplaceByChild() { Root = Root.Child; } void MakeCycle() { Root.Child = Root; } ")
            + TEXT("Node@ Get() { Node@ Local = Root; return Local; } int Read() { return Root.Value; } int Count() { return Destroyed; }");
    }
    struct FReferenceGlobalFixture
    {
        FSourceExecutionInput Input;
        asCBuilder Builder;
        FNativeEngineOwner Engine;
        asCDefinitions* Definitions = nullptr;
        asCGlobalProperty* Root = nullptr;
        asCExecutableSnapshot* Snapshot = nullptr;
        std::shared_ptr<void> CountLease;
        int32* CountStorage = nullptr;
        FString Error;
        explicit FReferenceGlobalFixture(bool Initializer = false) : Input(ReferenceGlobalSource(Initializer)), Builder(Input.Sources, Input.Options) {}
        explicit FReferenceGlobalFixture(const FString& Source) : Input(Source), Builder(Input.Sources, Input.Options) {}
        ~FReferenceGlobalFixture() { Shutdown(); if (Snapshot) Snapshot->Release(); }
        void Shutdown() { if (Engine.Ptr) { Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr; } }
        bool Start()
        {
            if (!Builder.RunThrough()) { Error = DescribeBuilderFailure(Builder); return false; }
            Definitions = Builder.GetDefinitions(); FSessionEmission Emitted = EmitFromSession(Builder);
            Error = FString::Printf(TEXT("emission=%d"), int32(Emitted.Status));
            if (!Emitted.Image) return false;
            const auto Registered = RegisterCompiledDefinitions(*Engine.Ptr, Builder);
            if (Registered != asERegistrationResult::Succeeded) { Error = FString::Printf(TEXT("registration=%d"), int32(Registered)); return false; }
            const auto Fault = asCByteCodeVerifier::VerifyWithFault(*Emitted.Image);
            if (Fault.Status != asEByteCodeVerifyStatus::Succeeded)
            {
                FString Name;
                for (auto* Function : Definitions->GetFunctions()) if (Function && Function->GetStableKey() == Fault.FunctionKey) Name = UTF8_TO_TCHAR(Function->name.AddressOf());
                Error = FString::Printf(TEXT("bytecode=%d function=%s instruction=%d operand=%d"), int32(Fault.Status), *Name, Fault.InstructionIndex, Fault.OperandIndex);
                return false;
            }
            const auto Linked = asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot);
            if (Linked != asEByteCodeLinkStatus::Succeeded) { Error = FString::Printf(TEXT("link=%d"), int32(Linked)); return false; }
            Root = Engine.Ptr->FindGlobalProperty("", "Root");
            auto* Count = Engine.Ptr->FindGlobalProperty("", "Destroyed");
            if (!Root || !Count) { Error = TEXT("missing Root or Destroyed global"); return false; }
            void* Storage = nullptr; CountLease = Engine.Ptr->AcquireBoundGlobalStorage(Count->GetStableKey(), Storage);
            CountStorage = static_cast<int32*>(Storage);
            if (!CountStorage) { Error = TEXT("missing owned counter storage"); return false; }
            const int Initialized = Engine.Ptr->InitializeScriptGlobals(Error);
            if (Initialized != asSUCCESS) { Error = FString::Printf(TEXT("initialization=%d: "), Initialized) + Error; return false; }
            return true;
        }
        asCScriptFunction* FindFunction(const char* Name) const
        {
            // Registration transfers the definitions out of Builder to the SDK.
            if (Definitions) for (auto* Function : Definitions->GetFunctions())
                if (Function && Function->name == Name) return Function;
            return nullptr;
        }
        FString Call(const char* Name)
        {
            asIScriptContext* Context = Engine.Ptr->CreateContext();
            auto* Function = FindFunction(Name);
            const int Prepared = Function ? Context->Prepare(Function) : -999;
            const int Executed = Prepared >= 0 ? Context->Execute() : -999;
            if (Executed != asEXECUTION_FINISHED) Error = FString::Printf(TEXT("%s prepare=%d execution=%d: %s"), UTF8_TO_TCHAR(Name), Prepared, Executed,
                Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("no exception text"));
            else Error.Reset();
            Context->Release(); return Error;
        }
        int32 Read()
        {
            asIScriptContext* Context = Engine.Ptr->CreateContext(); auto* Function = FindFunction("Read");
            const int Prepared = Function ? Context->Prepare(Function) : -999;
            const int Executed = Prepared >= 0 ? Context->Execute() : -999;
            if (Executed != asEXECUTION_FINISHED) Error = FString::Printf(TEXT("Read prepare=%d execution=%d: %s"), Prepared, Executed,
                Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("no exception text"));
            else Error.Reset();
            const int32 Result = Executed == asEXECUTION_FINISHED ? int32(Context->GetReturnDWord()) : MIN_int32;
            Context->Release(); return Result;
        }
        void Collect() { Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE); }
    };
}

TEST_CLASS_WITH_FLAGS(VMSourceReferenceGlobals, "Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(GlobalHandleRetainsItsObjectUntilCleared)
    {
        FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set"))); Fixture.Collect();
        { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); } ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(OwnedLocalsAndConstructorArgumentsBindToAnOwningHandle)
    {
        FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("SetFromLocal"))); Fixture.Collect();
        { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); } ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("SetFromArgument"))); Fixture.Collect();
        { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); } ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(2, *Fixture.CountStorage));
    }
    TEST_METHOD(ReferenceInitializerPublishesAConstructedObject)
    {
        FReferenceGlobalFixture Fixture(true); const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        Fixture.Collect(); { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); } ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(SelfAssignmentPreservesTheLastGlobalOwnership)
    {
        FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set"))); ASSERT_THAT(AreEqual(FString(), Fixture.Call("Self"))); Fixture.Collect();
        { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); } ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(ReplacingTheRootWithItsBorrowedChildRetainsTheChildFirst)
    {
        FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set"))); ASSERT_THAT(AreEqual(FString(), Fixture.Call("SetChild"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("ReplaceByChild"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(1, *Fixture.CountStorage)); { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); }
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect(); ASSERT_THAT(AreEqual(2, *Fixture.CountStorage));
    }
    TEST_METHOD(AHeldCycleSurvivesAndAClearedCycleIsCollected)
    {
        FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set"))); ASSERT_THAT(AreEqual(FString(), Fixture.Call("MakeCycle"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage)); { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); }
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(ReturnedHandleRetainsTheObjectAfterItsGlobalAndLocalAreCleared)
    {
        FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set")));
        asIScriptContext* Context = Fixture.Engine.Ptr->CreateContext();
        const bool Finished = Context->Prepare(Fixture.FindFunction("Get")) >= 0 && Context->Execute() == asEXECUTION_FINISHED;
        if (!Finished) { Context->Release(); }
        ASSERT_THAT(IsTrue(Finished)); ASSERT_THAT(IsNotNull(Context->GetReturnObject()));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        Context->Release(); Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(ConditionalReturnedTemporaryRetainsUntilItsSelectedRootIsCleared)
    {
        for (bool NullFirst : {false, true})
        {
            const FString Choice = NullFirst ? TEXT("Take ? nullptr : Make()") : TEXT("Take ? Make() : nullptr");
            const FString Selected = NullFirst ? TEXT("false") : TEXT("true");
            FReferenceGlobalFixture Fixture(
                FString(TEXT("int Destroyed; class Node { int Value = 73; ~Node() { Destroyed += 1; } } Node@ Root; "))
                + TEXT("Node@ Make() { return Node(); } Node@ Select(bool Take) { return ") + Choice
                + TEXT("; } void Set() { Root = Select(") + Selected
                + TEXT("); } void Clear() { Root = nullptr; } int Read() { return Root.Value; }"));
            const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error)); if (!Started) return;
            ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set")));
            Fixture.Collect();
            ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
            const int32 Value = Fixture.Read();
            ASSERT_THAT(AreEqual(73, Value, *Fixture.Error));
            ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear")));
            Fixture.Collect();
            ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
        }
    }
    TEST_METHOD(ByValueHandleParameterKeepsItsArgumentAliveWhileTheGlobalIsCleared)
    {
        FReferenceGlobalFixture Fixture(FString(TEXT(
            "int Destroyed; class Node { int Value = 73; ~Node() { Destroyed += 1; } } Node@ Root; "
            "void Set() { Root = Node(); } int Observe(Node@ Value) { Root = nullptr; return Destroyed; } "
            "int Read() { return Observe(Root); }")));
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set")));
        const int32 ObservedInsideCall = Fixture.Read();
        ASSERT_THAT(IsTrue(Fixture.Error.IsEmpty(), *Fixture.Error));
        ASSERT_THAT(AreEqual(0, ObservedInsideCall));
        ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(LocalHandleReassignmentReleasesItsPreviousOwnership)
    {
        FReferenceGlobalFixture Fixture(FString(TEXT(
            "int Destroyed; class Node { int Value = 73; ~Node() { Destroyed += 1; } } Node@ Root; "
            "void Set() { Root = Node(); } int Read() { Node@ Local = Root; Local = nullptr; Root = nullptr; return Destroyed; }")));
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set")));
        const int32 DestroyedAfterBothReferencesClear = Fixture.Read();
        ASSERT_THAT(IsTrue(Fixture.Error.IsEmpty(), *Fixture.Error));
        ASSERT_THAT(AreEqual(1, DestroyedAfterBothReferencesClear));
        ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(CountedHandleOutputParametersWriteAndRetainThePointerCell)
    {
        FReferenceGlobalFixture Fixture(FString(TEXT(
            "int Destroyed; class Node { int Value = 73; ~Node() { Destroyed += 1; } } Node@ Root; "
            "void Fill(Node@&out Result) { Result = Node(); } void Set() { Node@ Local; Fill(Local); Root = Local; } "
            "void Clear() { Root = nullptr; } int Read() { return Root.Value; }")));
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set"))); Fixture.Collect();
        { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); }
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(OwnedMemberCyclesAreCollectedAfterTheGlobalRootIsCleared)
    {
        FReferenceGlobalFixture Fixture(FString(TEXT(
            "int Destroyed; class Inner { Outer@ Back; ~Inner() { Destroyed += 1; } } "
            "class Outer { Inner Owned; int Value = 73; ~Outer() { Destroyed += 1; } } Outer@ Root; "
            "void Set() { Root = Outer(); Root.Owned.Back = Root; } void Clear() { Root = nullptr; } int Read() { return Root.Value; }")));
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); }
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(2, *Fixture.CountStorage));
    }
    TEST_METHOD(HandlesInsideAnInlineStructParticipateInCycleCollection)
    {
        FReferenceGlobalFixture Fixture(FString(TEXT(
            "int Destroyed; struct Links { Node@ Back; ~Links() { Destroyed += 10; } } class Node { Links State; int Value = 73; ~Node() { Destroyed += 1; } } "
            "Node@ Root; void Set() { Root = Node(); Root.State.Back = Root; } void Clear() { Root = nullptr; } int Read() { return Root.Value; }")));
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        { const int32 Value = Fixture.Read(); ASSERT_THAT(AreEqual(73, Value, *Fixture.Error)); }
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear"))); Fixture.Collect();
        ASSERT_THAT(AreEqual(11, *Fixture.CountStorage));
    }
    TEST_METHOD(FailedGcTrackedConstructorSkipsDestructionAndReleasesGcStorage)
    {
        FReferenceGlobalFixture Fixture(FString(TEXT(
            "int Destroyed; int Zero; class Node { Node@ Child; Node() { int Broken = 100 / Zero; } ~Node() { Destroyed += 1; } } "
            "Node@ Root; void Set() { Root = Node(); }")));
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        asUINT BaselineGcObjects = 0; Fixture.Engine.Ptr->GetGCStatistics(&BaselineGcObjects, nullptr, nullptr, nullptr, nullptr);
        const FString Failure = Fixture.Call("Set");
        ASSERT_THAT(IsFalse(Failure.IsEmpty()));
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        void* RootStorage = Fixture.Engine.Ptr->FindBoundGlobalStorage(Fixture.Root->GetStableKey());
        ASSERT_THAT(IsNotNull(RootStorage)); ASSERT_THAT(IsNull(*static_cast<void**>(RootStorage)));
        Fixture.Collect();
        asUINT RemainingGcObjects = 0; Fixture.Engine.Ptr->GetGCStatistics(&RemainingGcObjects, nullptr, nullptr, nullptr, nullptr);
        ASSERT_THAT(AreEqual(BaselineGcObjects, RemainingGcObjects));
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0, *Fixture.CountStorage));
    }
    TEST_METHOD(FailedGcTrackedConstructorReleasesCompletedHandleMembers)
    {
        FReferenceGlobalFixture Fixture(FString(TEXT(
            "int Destroyed; int Zero; class Child { ~Child() { Destroyed += 1; } } "
            "class Node { Child@ Held; Node() { Held = Child(); int Broken = 100 / Zero; } ~Node() { Destroyed += 100; } } "
            "Node@ Root; void Set() { Root = Node(); }")));
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const FString Failure = Fixture.Call("Set"); ASSERT_THAT(IsFalse(Failure.IsEmpty()));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
        asUINT RemainingGcObjects = MAX_uint32; Fixture.Engine.Ptr->GetGCStatistics(&RemainingGcObjects, nullptr, nullptr, nullptr, nullptr);
        ASSERT_THAT(AreEqual(asUINT(0), RemainingGcObjects));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(FailedGcTrackedDerivedConstructorDestroysOnlyItsCompletedBase)
    {
        FReferenceGlobalFixture Fixture(FString(TEXT(
            "int Destroyed; int Zero; class Base { ~Base() { Destroyed += 1; } } "
            "class Node : Base { Node@ Child; Node() { int Broken = 100 / Zero; } ~Node() { Destroyed += 100; } } "
            "Node@ Root; void Set() { Root = Node(); }")));
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const FString Failure = Fixture.Call("Set"); ASSERT_THAT(IsFalse(Failure.IsEmpty()));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
        asUINT RemainingGcObjects = MAX_uint32; Fixture.Engine.Ptr->GetGCStatistics(&RemainingGcObjects, nullptr, nullptr, nullptr, nullptr);
        ASSERT_THAT(AreEqual(asUINT(0), RemainingGcObjects));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
    }
    TEST_METHOD(ShutdownBreaksTheGlobalObjectSdkCycleAndSnapshotsRetainOnlyStorage)
    {
        FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set"))); ASSERT_THAT(AreEqual(FString(), Fixture.Call("MakeCycle")));
        void* Storage = nullptr; std::weak_ptr<void> Lifetime = Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Fixture.Root->GetStableKey(), Storage);
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
        ASSERT_THAT(IsFalse(Lifetime.expired()));
        Fixture.Snapshot->Release(); Fixture.Snapshot = nullptr; ASSERT_THAT(IsTrue(Lifetime.expired()));
    }

    TEST_METHOD(ReplacementRollbackRestoresReferenceAndPrimitiveStateAfterCandidateDestruction)
    {
        FReferenceGlobalFixture Fixture;
        const bool Started = Fixture.Start(); ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set")));
        const auto Key = Fixture.Root->GetStableKey();
        void* Cell = Fixture.Engine.Ptr->FindBoundGlobalStorage(Key);
        void* Original = *static_cast<void**>(Cell);
        ASSERT_THAT(IsNotNull(Original));
        FString Diagnostic;
        ASSERT_THAT(IsTrue(Fixture.Engine.Ptr->BeginDefinitionReplacement(Diagnostic), *Diagnostic));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear")));
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage, TEXT("The saved handle retains the previous object")));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Set")));
        ASSERT_THAT(IsTrue(Original != *static_cast<void**>(Cell)));
        ASSERT_THAT(IsTrue(Fixture.Engine.Ptr->RollbackDefinitionReplacement(&Diagnostic), *Diagnostic));
        ASSERT_THAT(IsTrue(Cell == Fixture.Engine.Ptr->FindBoundGlobalStorage(Key)));
        ASSERT_THAT(IsTrue(Original == *static_cast<void**>(Cell)));
        ASSERT_THAT(AreEqual(73, Fixture.Read()));
        ASSERT_THAT(AreEqual(0, *Fixture.CountStorage, TEXT("Candidate destructors run before primitive state is restored")));
        ASSERT_THAT(AreEqual(FString(), Fixture.Call("Clear")));
        Fixture.Collect();
        ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
        asUINT Remaining = MAX_uint32;
        Fixture.Engine.Ptr->GetGCStatistics(&Remaining, nullptr, nullptr, nullptr, nullptr);
        ASSERT_THAT(AreEqual(asUINT(0), Remaining));
        Fixture.Shutdown();
        ASSERT_THAT(AreEqual(1, *Fixture.CountStorage));
        TestRunner->AddInfo(TEXT("SDK replacement reference backup: originalObject=1 candidateReleased=1 primitiveStateRestoredAfterCleanup=1 gcRemaining=0"));
    }

};
#endif
