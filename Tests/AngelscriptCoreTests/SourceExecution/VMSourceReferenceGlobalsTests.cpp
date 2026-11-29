#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include "as_bytecode_verifier.h"
#include <memory>


namespace VMSourceReferenceGlobalsFileHelpers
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

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.GlobalHandleRetainsItsObjectUntilCleared", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString()); Fixture.Collect();
    { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } } CHECK(*Fixture.CountStorage == 0);
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 1);
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.OwnedLocalsAndConstructorArgumentsBindToAnOwningHandle", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("SetFromLocal") == FString()); Fixture.Collect();
    { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } } CHECK(*Fixture.CountStorage == 0);
    CHECK(Fixture.Call("SetFromArgument") == FString()); Fixture.Collect();
    { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } } CHECK(*Fixture.CountStorage == 1);
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 2);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.ReferenceInitializerPublishesAConstructedObject", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(true); const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    Fixture.Collect(); { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } } CHECK(*Fixture.CountStorage == 0);
    Fixture.Shutdown(); CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.SelfAssignmentPreservesTheLastGlobalOwnership", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString()); CHECK(Fixture.Call("Self") == FString()); Fixture.Collect();
    { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } } CHECK(*Fixture.CountStorage == 0);
    Fixture.Shutdown(); CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.ReplacingTheRootWithItsBorrowedChildRetainsTheChildFirst", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString()); CHECK(Fixture.Call("SetChild") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 0);
    CHECK(Fixture.Call("ReplaceByChild") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 1); { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } }
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect(); CHECK(*Fixture.CountStorage == 2);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.AHeldCycleSurvivesAndAClearedCycleIsCollected", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString()); CHECK(Fixture.Call("MakeCycle") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 0); { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } }
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect(); CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.ReturnedHandleRetainsTheObjectAfterItsGlobalAndLocalAreCleared", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString());
    asIScriptContext* Context = Fixture.Engine.Ptr->CreateContext();
    const bool Finished = Context->Prepare(Fixture.FindFunction("Get")) >= 0 && Context->Execute() == asEXECUTION_FINISHED;
    if (!Finished) { Context->Release(); }
    CHECK(Finished); REQUIRE(Context->GetReturnObject() != nullptr);
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect(); CHECK(*Fixture.CountStorage == 0);
    Context->Release(); Fixture.Collect(); CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.ConditionalReturnedTemporaryRetainsUntilItsSelectedRootIsCleared", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    for (bool NullFirst : {false, true})
    {
        const FString Choice = NullFirst ? TEXT("Take ? nullptr : Make()") : TEXT("Take ? Make() : nullptr");
        const FString Selected = NullFirst ? TEXT("false") : TEXT("true");
        FReferenceGlobalFixture Fixture(
            FString(TEXT("int Destroyed; class Node { int Value = 73; ~Node() { Destroyed += 1; } } Node@ Root; "))
            + TEXT("Node@ Make() { return Node(); } Node@ Select(bool Take) { return ") + Choice
            + TEXT("; } void Set() { Root = Select(") + Selected
            + TEXT("); } void Clear() { Root = nullptr; } int Read() { return Root.Value; }"));
        const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); } if (!Started) return;
        CHECK(Fixture.Call("Set") == FString());
        Fixture.Collect();
        CHECK(*Fixture.CountStorage == 0);
        const int32 Value = Fixture.Read();
        { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); }
        CHECK(Fixture.Call("Clear") == FString());
        Fixture.Collect();
        CHECK(*Fixture.CountStorage == 1);
    }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.ByValueHandleParameterKeepsItsArgumentAliveWhileTheGlobalIsCleared", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(FString(TEXT(
        "int Destroyed; class Node { int Value = 73; ~Node() { Destroyed += 1; } } Node@ Root; "
        "void Set() { Root = Node(); } int Observe(Node@ Value) { Root = nullptr; return Destroyed; } "
        "int Read() { return Observe(Root); }")));
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString());
    const int32 ObservedInsideCall = Fixture.Read();
    { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Fixture.Error.IsEmpty()); }
    CHECK(ObservedInsideCall == 0);
    CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.LocalHandleReassignmentReleasesItsPreviousOwnership", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(FString(TEXT(
        "int Destroyed; class Node { int Value = 73; ~Node() { Destroyed += 1; } } Node@ Root; "
        "void Set() { Root = Node(); } int Read() { Node@ Local = Root; Local = nullptr; Root = nullptr; return Destroyed; }")));
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString());
    const int32 DestroyedAfterBothReferencesClear = Fixture.Read();
    { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Fixture.Error.IsEmpty()); }
    CHECK(DestroyedAfterBothReferencesClear == 1);
    CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.CountedHandleOutputParametersWriteAndRetainThePointerCell", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(FString(TEXT(
        "int Destroyed; class Node { int Value = 73; ~Node() { Destroyed += 1; } } Node@ Root; "
        "void Fill(Node@&out Result) { Result = Node(); } void Set() { Node@ Local; Fill(Local); Root = Local; } "
        "void Clear() { Root = nullptr; } int Read() { return Root.Value; }")));
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString()); Fixture.Collect();
    { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } }
    CHECK(*Fixture.CountStorage == 0);
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.OwnedMemberCyclesAreCollectedAfterTheGlobalRootIsCleared", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(FString(TEXT(
        "int Destroyed; class Inner { Outer@ Back; ~Inner() { Destroyed += 1; } } "
        "class Outer { Inner Owned; int Value = 73; ~Outer() { Destroyed += 1; } } Outer@ Root; "
        "void Set() { Root = Outer(); Root.Owned.Back = Root; } void Clear() { Root = nullptr; } int Read() { return Root.Value; }")));
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 0);
    { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } }
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 2);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.HandlesInsideAnInlineStructParticipateInCycleCollection", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(FString(TEXT(
        "int Destroyed; struct Links { Node@ Back; ~Links() { Destroyed += 10; } } class Node { Links State; int Value = 73; ~Node() { Destroyed += 1; } } "
        "Node@ Root; void Set() { Root = Node(); Root.State.Back = Root; } void Clear() { Root = nullptr; } int Read() { return Root.Value; }")));
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 0);
    { const int32 Value = Fixture.Read(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Value == 73); } }
    CHECK(Fixture.Call("Clear") == FString()); Fixture.Collect();
    CHECK(*Fixture.CountStorage == 11);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.FailedGcTrackedConstructorSkipsDestructionAndReleasesGcStorage", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(FString(TEXT(
        "int Destroyed; int Zero; class Node { Node@ Child; Node() { int Broken = 100 / Zero; } ~Node() { Destroyed += 1; } } "
        "Node@ Root; void Set() { Root = Node(); }")));
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    asUINT BaselineGcObjects = 0; Fixture.Engine.Ptr->GetGCStatistics(&BaselineGcObjects, nullptr, nullptr, nullptr, nullptr);
    const FString Failure = Fixture.Call("Set");
    CHECK_FALSE(Failure.IsEmpty());
    CHECK(*Fixture.CountStorage == 0);
    void* RootStorage = Fixture.Engine.Ptr->FindBoundGlobalStorage(Fixture.Root->GetStableKey());
    REQUIRE(RootStorage != nullptr); CHECK(*static_cast<void**>(RootStorage) == nullptr);
    Fixture.Collect();
    asUINT RemainingGcObjects = 0; Fixture.Engine.Ptr->GetGCStatistics(&RemainingGcObjects, nullptr, nullptr, nullptr, nullptr);
    CHECK(RemainingGcObjects == BaselineGcObjects);
    CHECK(*Fixture.CountStorage == 0);
    Fixture.Shutdown(); CHECK(*Fixture.CountStorage == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.FailedGcTrackedConstructorReleasesCompletedHandleMembers", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(FString(TEXT(
        "int Destroyed; int Zero; class Child { ~Child() { Destroyed += 1; } } "
        "class Node { Child@ Held; Node() { Held = Child(); int Broken = 100 / Zero; } ~Node() { Destroyed += 100; } } "
        "Node@ Root; void Set() { Root = Node(); }")));
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    const FString Failure = Fixture.Call("Set"); CHECK_FALSE(Failure.IsEmpty());
    Fixture.Collect(); CHECK(*Fixture.CountStorage == 1);
    asUINT RemainingGcObjects = MAX_uint32; Fixture.Engine.Ptr->GetGCStatistics(&RemainingGcObjects, nullptr, nullptr, nullptr, nullptr);
    CHECK(RemainingGcObjects == asUINT(0));
    Fixture.Shutdown(); CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.FailedGcTrackedDerivedConstructorDestroysOnlyItsCompletedBase", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture(FString(TEXT(
        "int Destroyed; int Zero; class Base { ~Base() { Destroyed += 1; } } "
        "class Node : Base { Node@ Child; Node() { int Broken = 100 / Zero; } ~Node() { Destroyed += 100; } } "
        "Node@ Root; void Set() { Root = Node(); }")));
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    const FString Failure = Fixture.Call("Set"); CHECK_FALSE(Failure.IsEmpty());
    Fixture.Collect(); CHECK(*Fixture.CountStorage == 1);
    asUINT RemainingGcObjects = MAX_uint32; Fixture.Engine.Ptr->GetGCStatistics(&RemainingGcObjects, nullptr, nullptr, nullptr, nullptr);
    CHECK(RemainingGcObjects == asUINT(0));
    Fixture.Shutdown(); CHECK(*Fixture.CountStorage == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.ShutdownBreaksTheGlobalObjectSdkCycleAndSnapshotsRetainOnlyStorage", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture; const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString()); CHECK(Fixture.Call("MakeCycle") == FString());
    void* Storage = nullptr; std::weak_ptr<void> Lifetime = Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Fixture.Root->GetStableKey(), Storage);
    Fixture.Shutdown(); CHECK(*Fixture.CountStorage == 1);
    CHECK_FALSE(Lifetime.expired());
    Fixture.Snapshot->Release(); Fixture.Snapshot = nullptr; CHECK(Lifetime.expired());
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceReferenceGlobals.ReplacementRollbackRestoresReferenceAndPrimitiveStateAfterCandidateDestruction", "[SourceExecution][VMSourceReferenceGlobals]")
{
	using namespace VMSourceReferenceGlobalsFileHelpers;

    FReferenceGlobalFixture Fixture;
    const bool Started = Fixture.Start(); { INFO(TCHAR_TO_UTF8(*Fixture.Error)); CHECK(Started); }
    CHECK(Fixture.Call("Set") == FString());
    const auto Key = Fixture.Root->GetStableKey();
    void* Cell = Fixture.Engine.Ptr->FindBoundGlobalStorage(Key);
    void* Original = *static_cast<void**>(Cell);
    REQUIRE(Original != nullptr);
    FString Diagnostic;
    { INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Fixture.Engine.Ptr->BeginDefinitionReplacement(Diagnostic)); }
    CHECK(Fixture.Call("Clear") == FString());
    { INFO(TCHAR_TO_UTF8(TEXT("The saved handle retains the previous object"))); CHECK(*Fixture.CountStorage == 0); }
    CHECK(Fixture.Call("Set") == FString());
    CHECK(Original != *static_cast<void**>(Cell));
    { INFO(TCHAR_TO_UTF8(*Diagnostic)); CHECK(Fixture.Engine.Ptr->RollbackDefinitionReplacement(&Diagnostic)); }
    CHECK(Cell == Fixture.Engine.Ptr->FindBoundGlobalStorage(Key));
    CHECK(Original == *static_cast<void**>(Cell));
    CHECK(Fixture.Read() == 73);
    { INFO(TCHAR_TO_UTF8(TEXT("Candidate destructors run before primitive state is restored"))); CHECK(*Fixture.CountStorage == 0); }
    CHECK(Fixture.Call("Clear") == FString());
    Fixture.Collect();
    CHECK(*Fixture.CountStorage == 1);
    asUINT Remaining = MAX_uint32;
    Fixture.Engine.Ptr->GetGCStatistics(&Remaining, nullptr, nullptr, nullptr, nullptr);
    CHECK(Remaining == asUINT(0));
    Fixture.Shutdown();
    CHECK(*Fixture.CountStorage == 1);
    INFO("SDK replacement reference backup: originalObject=1 candidateReleased=1 primitiveStateRestoredAfterCleanup=1 gcRemaining=0");
}

