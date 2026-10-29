#include "CQTest.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include "Containers/ScriptArray.h"
#include "as_vm_object.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    struct FSourceArrayReferenceFixture
    {
        UE::Angelscript::Private::FAngelscriptBindCollection Collection;
        asCDefinitionGraphLease Host;
        TUniquePtr<FSourceExecutionInput> Input;
        TUniquePtr<asCBuilder> Builder;
        FNativeEngineOwner Engine;
        asCDefinitions* Definitions = nullptr;
        asCExecutableSnapshot* Snapshot = nullptr;
        std::shared_ptr<void> CountLease;
        int32* Count = nullptr;
        FString Error;
        ~FSourceArrayReferenceFixture() { Shutdown(); if (Snapshot) Snapshot->Release(); }
        void Shutdown() { if (Engine.Ptr) { Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr; } }
        bool Start(const FString& Source)
        {
            for (const FName Name : {FName(TEXT("TArray.Declaration")), FName(TEXT("TArray.MethodSurface"))})
            {
                bool Found = false;
                for (const FAngelscriptBindRecord& Record : FAngelscriptBind::GetRegisteredCollection().GetRecords())
                    if (Record.BindName == Name) { if (!Collection.Append(Record, Error)) return false; Found = true; break; }
                if (!Found) { Error = TEXT("Missing production array binding"); return false; }
            }
            if (!Collection.Finalize(Error) || !Collection.ExecuteToHost(Error)) return false;
            Host = Collection.RetainHostGraph();
            auto Types = ConstCastSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext>(Host->GetIdentityContext());
            Input = MakeUnique<FSourceExecutionInput>(Source, Types, Host.Get());
            Builder = MakeUnique<asCBuilder>(Input->Sources, Input->Options);
            if (!Builder->RunThrough()) { Error = DescribeBuilderFailure(*Builder); return false; }
            Definitions = Builder->GetDefinitions(); auto Emitted = EmitFromSession(*Builder);
            if (!Emitted.Image) { Error = TEXT("No emitted image"); return false; }
            if (Engine.Ptr->InjectDefinitions(*Host) != asERegistrationResult::Succeeded
                || RegisterCompiledDefinitions(*Engine.Ptr, *Builder) != asERegistrationResult::Succeeded)
            { Error = TEXT("Could not register source array definitions"); return false; }
            if (asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
            { Error = TEXT("Could not link source array image"); return false; }
            auto* Global = Engine.Ptr->FindGlobalProperty("", "Destroyed");
            if (!Global) { Error = TEXT("Missing destructor counter"); return false; }
            void* Storage = nullptr; CountLease = Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(), Storage);
            Count = static_cast<int32*>(Storage);
            return Count && Engine.Ptr->InitializeScriptGlobals(Error) == asSUCCESS;
        }
        FString Call(const char* Name, int32* ReturnValue = nullptr)
        {
            asCScriptFunction* Function = nullptr;
            for (auto* Candidate : Definitions->GetFunctions()) if (Candidate && !Candidate->objectType && Candidate->name == Name) Function = Candidate;
            asIScriptContext* Context = Engine.Ptr->CreateContext();
            const int Prepared = Function ? Context->Prepare(Function) : -999;
            const int Executed = Prepared >= 0 ? Context->Execute() : -999;
            Error = Executed == asEXECUTION_FINISHED ? FString() : FString::Printf(TEXT("%s prepare=%d execution=%d: %s"), UTF8_TO_TCHAR(Name), Prepared, Executed,
                Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("no exception"));
            if (Executed == asEXECUTION_FINISHED && ReturnValue) *ReturnValue = static_cast<int32>(Context->GetReturnDWord());
            Context->Release(); return Error;
        }
        void* PinRoot()
        {
            const auto* Global = Engine.Ptr->FindGlobalProperty("", "Root");
            if (!Global) return nullptr;
            void* Storage = nullptr;
            const auto Lease = Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(), Storage);
            void* Payload = Lease && Storage ? *static_cast<void**>(Storage) : nullptr;
            if (Payload) asVmAddRef(Payload);
            return Payload;
        }
        void Collect() { Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE); }
    };
    FString OwnerSource(bool Nested = false)
    {
        FString Source = TEXT(
            "int Destroyed; class Node { TArray<Node@> Children; ~Node() { Destroyed += 1; } } Node@ Root;\n"
            "void BuildTree() { Root = Node(); Root.Children.Add(Node()); }\n"
            "void BuildCycle() { Root = Node(); Root.Children.Add(Root); }\n"
            "void Clear() { Root = nullptr; }\n");
        if (Nested)
        {
            Source.ReplaceInline(TEXT("TArray<Node@> Children;"), TEXT("TArray<TArray<Node@>> Children;"));
            Source.ReplaceInline(TEXT("Root.Children.Add(Node());"), TEXT("TArray<Node@> Row; Row.Add(Node()); Root.Children.Add(Row);"));
            Source.ReplaceInline(TEXT("Root.Children.Add(Root);"), TEXT("TArray<Node@> Row; Row.Add(Root); Root.Children.Add(Row);"));
        }
        return Source;
    }
}
TEST_CLASS_WITH_FLAGS(SourceArrayReferences, "Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(GlobalArrayRetainsAndClearsCountedElements)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT("int Destroyed; class Node { ~Node() { Destroyed += 1; } } TArray<Node@> Values; void Build() { Values.Add(Node()); } void Clear() { Values.Empty(); }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(OwnerDestructionReleasesItsArrayElements)
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource());
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildTree").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
    }
    TEST_METHOD(SelfCycleThroughAnArrayIsCollected)
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource());
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildCycle").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(SelfCycleThroughNestedArraysIsCollected)
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource(true));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildCycle").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(FailedOwnerConstructorReleasesCompletedArrayMembers)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(
            "int Destroyed; int Zero() { return 0; } class Leaf { ~Leaf() { Destroyed += 1; } } "
            "class Owner { TArray<Leaf@> Children; Owner() { Children.Add(Leaf()); int Fail = 1 / Zero(); } ~Owner() { Destroyed += 100; } } "
            "void Build() { Owner(); }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsFalse(Fixture.Call("Build").IsEmpty()));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(ShutdownCollectsAnArrayCycleWithoutExplicitCollection)
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource());
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildCycle").IsEmpty(), *Fixture.Error));
        ASSERT_THAT(AreEqual(0, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(ExternalReferenceKeepsAnArrayCycleAliveUntilReleased)
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource());
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildCycle").IsEmpty(), *Fixture.Error));
        void* Pinned = Fixture.PinRoot();
        ON_SCOPE_EXIT { if (Pinned) asVmRelease(Pinned); };
        ASSERT_THAT(IsTrue(Pinned != nullptr));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        asVmRelease(Pinned); Pinned = nullptr;
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(ExternalReferenceCanReleaseAnArrayCycleAfterShutdown)
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource());
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildCycle").IsEmpty(), *Fixture.Error));
        void* Pinned = Fixture.PinRoot();
        ON_SCOPE_EXIT { if (Pinned) asVmRelease(Pinned); };
        ASSERT_THAT(IsTrue(Pinned != nullptr));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        asVmRelease(Pinned); Pinned = nullptr;
        ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(MutualCycleThroughArraysIsCollectedAfterItsRootIsCleared)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(OwnerSource() + TEXT(
            "void BuildPair() { Root = Node(); Node@ Other = Node(); Root.Children.Add(Other); Other.Children.Add(Root); }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildPair").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
    }
    TEST_METHOD(InlineStructArrayCycleIsCollectedAndDestructedOnce)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(
            "int Destroyed; struct Links { TArray<Node@> Children; ~Links() { Destroyed += 10; } } "
            "class Node { Links Store; ~Node() { Destroyed += 1; } } Node@ Root; "
            "void Build() { Root = Node(); Root.Store.Children.Add(Root); } void Clear() { Root = nullptr; }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(11, *Fixture.Count));
        Fixture.Collect(); ASSERT_THAT(AreEqual(11, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(11, *Fixture.Count));
    }
    TEST_METHOD(InsertionAndRemovalRetainOnlyTheRemainingCountedElements)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; } }
TArray<Node@> Values;
void Build()
{
    Values.Add(Node(2)); Values.Add(Node(4));
    Values.Insert(Node(3), 1); Values.Insert(Node(1)); Values.Insert(Node(5), Values.Num());
}
int Read() { int Result = 0; for (int Index = 0; Index < Values.Num(); ++Index) Result = Result * 10 + Values[Index].Id; return Result; }
void RemoveMiddle() { Values.RemoveAt(2); }
void RemoveFirst() { Values.RemoveAt(0); }
void RemoveLast() { Values.RemoveAt(Values.Num() - 1); }
void Clear() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const auto Call = [&](const char* Name)
        { const FString Error = Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.IsEmpty(), *Error)); };
        const auto State = [&](int32 Expected)
        {
            int32 Value = -1; const FString Error = Fixture.Call("Read", &Value);
            ASSERT_THAT(IsTrue(Error.IsEmpty(), *Error)); ASSERT_THAT(AreEqual(Expected, Value));
        };
        Call("Build"); State(12345); Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        Call("RemoveMiddle"); State(1245); Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Call("RemoveFirst"); State(245); Fixture.Collect(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
        Call("RemoveLast"); State(24); Fixture.Collect(); ASSERT_THAT(AreEqual(3, *Fixture.Count));
        Call("Clear"); Fixture.Collect(); ASSERT_THAT(AreEqual(5, *Fixture.Count));
        Fixture.Collect(); Fixture.Shutdown(); ASSERT_THAT(AreEqual(5, *Fixture.Count));
    }

    TEST_METHOD(InvalidInsertionAndRemovalDoNotChangeStoredElements)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; } }
TArray<Node@> Values;
void Build() { Values.Add(Node(2)); Values.Add(Node(4)); }
int Read() { return Values[0].Id * 10 + Values[1].Id; }
void InsertNegative() { Values.Insert(Node(8), -1); }
void InsertPastEnd() { Values.Insert(Node(8), Values.Num() + 1); }
void RemoveNegative() { Values.RemoveAt(-1); }
void RemovePastEnd() { Values.RemoveAt(Values.Num()); }
void Recover() { Values.Insert(Node(3), 1); }
void Clear() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const FString Built = Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(), *Built));
        for (const char* Name : {"InsertNegative", "InsertPastEnd", "RemoveNegative", "RemovePastEnd"})
        {
            const FString Error = Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.Contains(TEXT("out of bounds")), *Error));
            int32 Value = -1; const FString Read = Fixture.Call("Read", &Value);
            ASSERT_THAT(IsTrue(Read.IsEmpty(), *Read)); ASSERT_THAT(AreEqual(24, Value));
        }
        Fixture.Collect(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
        const FString Recovered = Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(), *Recovered));
        Fixture.Collect(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
        const FString Cleared = Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(), *Cleared));
        Fixture.Collect(); ASSERT_THAT(AreEqual(5, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(5, *Fixture.Count));
    }

    TEST_METHOD(DirectElementInsertionAliasIsRejectedBeforeStorageMoves)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(
            "int Destroyed; TArray<int> Values; void Build() { Values.Add(1); Values.Add(2); } "
            "void Alias() { Values.Insert(Values[1], 0); } int Read() { return Values.Num() * 100 + Values[0] * 10 + Values[1]; }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const FString Built = Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(), *Built));
        const FString Error = Fixture.Call("Alias"); ASSERT_THAT(IsTrue(Error.Contains(TEXT("same array")), *Error));
        int32 Value = -1; const FString Read = Fixture.Call("Read", &Value);
        ASSERT_THAT(IsTrue(Read.IsEmpty(), *Read)); ASSERT_THAT(AreEqual(212, Value));
    }

    TEST_METHOD(CountedReferenceSortPreservesNullsAliasesAndOwnership)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node
{
    int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; }
    int opCmp(const Node@ Other) const { if (Id < Other.Id) return -1; if (Id > Other.Id) return 1; return 0; }
}
TArray<Node@> Values;
void Build() { Node@ Shared = Node(2); Values.Add(Node(3)); Values.Add(nullptr); Values.Add(Node(1)); Values.Add(Shared); Values.Add(Shared); Values.Add(nullptr); }
void Ascending() { Values.Sort(); }
void Descending() { Values.Sort(true); }
int Read() { int Result = Values.Num(); for (int Index = 0; Index < Values.Num(); ++Index) { Result *= 10; if (Values[Index] != nullptr) Result += Values[Index].Id; } return Result; }
int AscendingAlias() { if (Values[3] == Values[4]) return 1; return 0; }
int DescendingAlias() { if (Values[1] == Values[2]) return 1; return 0; }
void Clear() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const auto Call = [&](const char* Name) { const FString Error = Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.IsEmpty(), *Error)); };
        const auto State = [&](const char* Name, int32 Expected)
        { int32 Value = -1; const FString Error = Fixture.Call(Name, &Value); ASSERT_THAT(IsTrue(Error.IsEmpty(), *Error)); ASSERT_THAT(AreEqual(Expected, Value)); };
        Call("Build"); State("Read", 6301220); Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        Call("Ascending"); State("Read", 6001223); State("AscendingAlias", 1);
        Call("Descending"); State("Read", 6322100); State("DescendingAlias", 1);
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        Call("Clear"); Fixture.Collect(); ASSERT_THAT(AreEqual(3, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(3, *Fixture.Count));
    }

    TEST_METHOD(FailedComparisonPreservesOriginalOrderAndReferences)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed; int Attempts; bool Reject = true; int Zero() { return 0; }
class Node
{
    int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; }
    int opCmp(const Node@ Other) const { Attempts += 1; if (Reject && Attempts == 2) return 1 / Zero(); return Id - Other.Id; }
}
TArray<Node@> Values;
void Build() { Values.Add(Node(3)); Values.Add(Node(1)); Values.Add(Node(2)); }
void Sort() { Values.Sort(); }
int Read() { return Values[0].Id * 100 + Values[1].Id * 10 + Values[2].Id; }
void Recover() { Reject = false; Values.Sort(); }
void Clear() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const FString Built = Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(), *Built));
        const FString Failure = Fixture.Call("Sort"); ASSERT_THAT(IsTrue(Failure.Contains(TEXT("divide")), *Failure));
        int32 Before = -1; const FString ReadBefore = Fixture.Call("Read", &Before);
        ASSERT_THAT(IsTrue(ReadBefore.IsEmpty(), *ReadBefore)); ASSERT_THAT(AreEqual(312, Before));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        const FString Recovered = Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(), *Recovered));
        int32 After = -1; const FString ReadAfter = Fixture.Call("Read", &After);
        ASSERT_THAT(IsTrue(ReadAfter.IsEmpty(), *ReadAfter)); ASSERT_THAT(AreEqual(123, After));
        const FString Cleared = Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(), *Cleared));
        Fixture.Collect(); ASSERT_THAT(AreEqual(3, *Fixture.Count)); Fixture.Shutdown(); ASSERT_THAT(AreEqual(3, *Fixture.Count));
    }

    TEST_METHOD(ComparisonCannotMutateItsArrayBeforePermutationCompletes)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed; bool Mutate = true;
class Node
{
    int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; }
    int opCmp(const Node@ Other) const { if (Mutate) Values.RemoveAt(0); return Id - Other.Id; }
}
TArray<Node@> Values;
void Build() { Values.Add(Node(3)); Values.Add(Node(1)); Values.Add(Node(2)); }
void Sort() { Values.Sort(); }
int Read() { return Values.Num() * 1000 + Values[0].Id * 100 + Values[1].Id * 10 + Values[2].Id; }
void Recover() { Mutate = false; Values.Sort(); }
void Clear() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const FString Built = Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(), *Built));
        const FString Failure = Fixture.Call("Sort"); ASSERT_THAT(IsTrue(Failure.Contains(TEXT("while sorting")), *Failure));
        int32 Before = -1; const FString ReadBefore = Fixture.Call("Read", &Before);
        ASSERT_THAT(IsTrue(ReadBefore.IsEmpty(), *ReadBefore)); ASSERT_THAT(AreEqual(3312, Before));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        const FString Recovered = Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(), *Recovered));
        int32 After = -1; const FString ReadAfter = Fixture.Call("Read", &After);
        ASSERT_THAT(IsTrue(ReadAfter.IsEmpty(), *ReadAfter)); ASSERT_THAT(AreEqual(3123, After));
        const FString Cleared = Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(), *Cleared));
        Fixture.Collect(); ASSERT_THAT(AreEqual(3, *Fixture.Count)); Fixture.Shutdown(); ASSERT_THAT(AreEqual(3, *Fixture.Count));
    }

    TEST_METHOD(UnorderedElementsRejectSortWithoutLosingTheirReferences)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; } }
TArray<Node@> Values;
void Build() { Values.Add(Node(3)); Values.Add(Node(1)); }
void Sort() { Values.Sort(); }
int Read() { return Values.Num() * 100 + Values[0].Id * 10 + Values[1].Id; }
void Clear() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const FString Built = Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(), *Built));
        const FString Failure = Fixture.Call("Sort"); ASSERT_THAT(IsTrue(Failure.Contains(TEXT("not sortable")), *Failure));
        int32 Before = -1; const FString Read = Fixture.Call("Read", &Before);
        ASSERT_THAT(IsTrue(Read.IsEmpty(), *Read)); ASSERT_THAT(AreEqual(231, Before));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        const FString Cleared = Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(), *Cleared));
        Fixture.Collect(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
        const FString EmptyFailure = Fixture.Call("Sort"); ASSERT_THAT(IsTrue(EmptyFailure.Contains(TEXT("not sortable")), *EmptyFailure));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
    }

    TEST_METHOD(ReserveRetainsCountedElementsNullsAndDuplicateAliases)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed; int Capacity;
class Node { int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; } }
TArray<Node@> Values;
void Defaults() { Values.Reserve(); }
void Build() { Node@ Shared = Node(2); Values.Add(Node(3)); Values.Add(nullptr); Values.Add(Node(1)); Values.Add(Shared); Values.Add(Shared); }
void Reserve() { Values.Reserve(Capacity); }
void Smaller() { Values.Reserve(0); Values.Reserve(1); Values.Reserve(-1); Values.Reserve(); }
int Read() { int Result = Values.Num(); for (int Index = 0; Index < Values.Num(); ++Index) { Result *= 10; if (Values[Index] != nullptr) Result += Values[Index].Id; } return Result; }
void Clear() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const auto Call = [&](const char* Name) { const FString Error = Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.IsEmpty(), *Error)); };
        const auto* Global = Fixture.Engine.Ptr->FindGlobalProperty("", "Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage = nullptr; const auto Lease = Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(), Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage));
        auto& Native = *static_cast<FScriptArray*>(Storage);
        Call("Defaults"); ASSERT_THAT(AreEqual(0, Native.Num())); ASSERT_THAT(AreEqual(0, Native.Max()));
        Call("Build"); ASSERT_THAT(AreEqual(5, Native.Num()));
        TArray<void*> Before; for (int32 Index = 0; Index < Native.Num(); ++Index) Before.Add(static_cast<void**>(Native.GetData())[Index]);
        ASSERT_THAT(IsTrue(Before[1] == nullptr)); ASSERT_THAT(IsTrue(Before[3] == Before[4]));
        const auto* CapacityGlobal = Fixture.Engine.Ptr->FindGlobalProperty("", "Capacity"); ASSERT_THAT(IsNotNull(CapacityGlobal));
        void* CapacityStorage = nullptr; const auto CapacityLease = Fixture.Engine.Ptr->AcquireBoundGlobalStorage(CapacityGlobal->GetStableKey(), CapacityStorage);
        ASSERT_THAT(IsTrue(bool(CapacityLease))); ASSERT_THAT(IsNotNull(CapacityStorage));
        const int32 Requested = Native.Max() + 128; *static_cast<int32*>(CapacityStorage) = Requested;
        Call("Reserve"); ASSERT_THAT(IsTrue(Native.Max() >= Requested));
        const void* Data = Native.GetData(); const int32 Capacity = Native.Max(); Call("Smaller");
        ASSERT_THAT(IsTrue(Data == Native.GetData())); ASSERT_THAT(AreEqual(Capacity, Native.Max())); ASSERT_THAT(AreEqual(5, Native.Num()));
        for (int32 Index = 0; Index < Native.Num(); ++Index) ASSERT_THAT(IsTrue(Before[Index] == static_cast<void**>(Native.GetData())[Index]));
        int32 Value = -1; const FString Read = Fixture.Call("Read", &Value);
        ASSERT_THAT(IsTrue(Read.IsEmpty(), *Read)); ASSERT_THAT(AreEqual(530122, Value));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        Call("Clear"); Fixture.Collect(); ASSERT_THAT(AreEqual(3, *Fixture.Count)); Fixture.Shutdown(); ASSERT_THAT(AreEqual(3, *Fixture.Count));
    }

    TEST_METHOD(ReserveDuringComparisonIsRejectedBeforeStorageRelocates)
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed; bool Grow = true;
class Node
{
    int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; }
    int opCmp(const Node@ Other) const { if (Grow) Values.Reserve(256); return Id - Other.Id; }
}
TArray<Node@> Values;
void Build() { Values.Add(Node(3)); Values.Add(Node(1)); Values.Add(Node(2)); }
void Sort() { Values.Sort(); }
int Read() { return Values.Num() * 1000 + Values[0].Id * 100 + Values[1].Id * 10 + Values[2].Id; }
void Recover() { Grow = false; Values.Sort(); }
void Clear() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const FString Built = Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(), *Built));
        const auto* Global = Fixture.Engine.Ptr->FindGlobalProperty("", "Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage = nullptr; const auto Lease = Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(), Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage));
        auto& Native = *static_cast<FScriptArray*>(Storage); const void* Data = Native.GetData(); const int32 Capacity = Native.Max();
        const FString Failure = Fixture.Call("Sort"); ASSERT_THAT(IsTrue(Failure.Contains(TEXT("while sorting")), *Failure));
        ASSERT_THAT(IsTrue(Data == Native.GetData())); ASSERT_THAT(AreEqual(Capacity, Native.Max()));
        int32 Before = -1; const FString ReadBefore = Fixture.Call("Read", &Before);
        ASSERT_THAT(IsTrue(ReadBefore.IsEmpty(), *ReadBefore)); ASSERT_THAT(AreEqual(3312, Before));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        const FString Recovered = Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(), *Recovered));
        int32 After = -1; const FString ReadAfter = Fixture.Call("Read", &After);
        ASSERT_THAT(IsTrue(ReadAfter.IsEmpty(), *ReadAfter)); ASSERT_THAT(AreEqual(3123, After));
        const FString Cleared = Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(), *Cleared));
        Fixture.Collect(); ASSERT_THAT(AreEqual(3, *Fixture.Count)); Fixture.Shutdown(); ASSERT_THAT(AreEqual(3, *Fixture.Count));
    }

};
#endif
