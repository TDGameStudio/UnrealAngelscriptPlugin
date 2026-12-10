#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include "Containers/ScriptArray.h"
#include "as_vm_object.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FArrayElementState
    {
        int32 Defaults=0, Copies=0, CopyAttempts=0, Destroyed=0, Live=0, FailAt=0, FailCopyAt=0, EqualityAttempts=0, FailEqualityAt=0;
        TFunction<FString()> BeforeDefault;
        TFunction<FString()> BeforeCopy;
        TFunction<FString()> BeforeEquals;
    };
    struct FArrayTrackedValue { int32 Value=0; FArrayElementState* State=nullptr; ~FArrayTrackedValue() {} bool Equals(const FArrayTrackedValue& Other) const; };
    thread_local FArrayElementState* ActiveArrayElementState=nullptr;
    void ConstructArrayTracked(FArrayTrackedValue* Address)
    {
        auto* State=ActiveArrayElementState; check(State); ++State->Defaults;
        if(State->BeforeDefault)
        {
            const FString Error=State->BeforeDefault();
            if(!Error.IsEmpty()) { asGetActiveContext()->SetException(TCHAR_TO_UTF8(*Error)); return; }
        }
        if(State->FailAt==State->Defaults) { asGetActiveContext()->SetException("injected array element constructor failure"); return; }
        new(Address) FArrayTrackedValue{0,State}; ++State->Live;
    }
    void CopyArrayTracked(FArrayTrackedValue* Address,const FArrayTrackedValue& Other)
    {
        auto* State=Other.State; ++State->CopyAttempts;
        if(State->BeforeCopy) { const FString Error=State->BeforeCopy(); if(!Error.IsEmpty()) { asGetActiveContext()->SetException(TCHAR_TO_UTF8(*Error)); return; } }
        if(State->FailCopyAt==State->CopyAttempts) { asGetActiveContext()->SetException("injected array copy failure"); return; }
        new(Address) FArrayTrackedValue{Other.Value,State}; ++State->Copies; ++State->Live;
    }
    void DestroyArrayTracked(FArrayTrackedValue& Value)
    { ++Value.State->Destroyed; --Value.State->Live; Value.~FArrayTrackedValue(); }
    bool FArrayTrackedValue::Equals(const FArrayTrackedValue& Other) const
    {
        check(State); ++State->EqualityAttempts;
        if(State->BeforeEquals)
        {
            const FString Error=State->BeforeEquals();
            if(!Error.IsEmpty()) { asGetActiveContext()->SetException(TCHAR_TO_UTF8(*Error)); return false; }
        }
        if(State->FailEqualityAt==State->EqualityAttempts) { asGetActiveContext()->SetException("injected array equality failure"); return false; }
        return Value==Other.Value;
    }
    void BindArrayTrackedType(FAngelscriptBinds& Binds)
    { Binds.ValueClassForTarget<FArrayTrackedValue>("FArrayTrackedValue",FBindFlags()); }
    void BindArrayTrackedMethods(FAngelscriptBinds& Binds)
    {
        auto Type=Binds.ExistingClassForTarget("FArrayTrackedValue");
        Type.Constructor("void f()",&ConstructArrayTracked);
        Type.Constructor("void f(const FArrayTrackedValue& Other)",&CopyArrayTracked);
        Type.Destructor("void f()",&DestroyArrayTracked);
        Type.Property("int Value",&FArrayTrackedValue::Value);
    }
    TArray<FAngelscriptBindRecord> ArrayTrackedRecords()
    {
        TArray<FAngelscriptBindRecord> Records;
        for(const bool Methods : {false,true})
        {
            FAngelscriptBindRecord Record; Record.OwnerModule=TEXT("AngelscriptTest");
            Record.BindName=Methods ? FName(TEXT("ArrayTracked.Methods")) : FName(TEXT("ArrayTracked.Type"));
            Record.Phase=Methods ? EAngelscriptBindPhase::ExplicitBindings : EAngelscriptBindPhase::TypeDeclarations;
            Record.Callback=Methods ? &BindArrayTrackedMethods : &BindArrayTrackedType;
            Record.SourceFile="SourceArrayReferenceTests.cpp"; Record.SourceLine=__LINE__; Records.Add(Record);
        }
        return Records;
    }
    void BindComparableArrayTrackedMethods(FAngelscriptBinds& Binds)
    {
        auto Type=Binds.ExistingClassForTarget("FArrayTrackedValue");
        Type.Method("bool opEquals(const FArrayTrackedValue& Other) const",&FArrayTrackedValue::Equals);
    }
    TArray<FAngelscriptBindRecord> ComparableArrayTrackedRecords()
    {
        auto Records=ArrayTrackedRecords(); FAngelscriptBindRecord Record;
        Record.OwnerModule=TEXT("AngelscriptTest"); Record.BindName=FName(TEXT("ArrayTracked.Equals"));
        Record.Phase=EAngelscriptBindPhase::ExplicitBindings; Record.Callback=&BindComparableArrayTrackedMethods;
        Record.SourceFile="SourceArrayReferenceTests.cpp"; Record.SourceLine=__LINE__; Records.Add(Record); return Records;
    }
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
        bool Start(const FString& Source,TConstArrayView<FAngelscriptBindRecord> AdditionalRecords={})
        {
            for (const FName Name : {FName(TEXT("TArray.Declaration")), FName(TEXT("TArray.MethodSurface"))})
            {
                bool Found = false;
                for (const FAngelscriptBindRecord& Record : FAngelscriptBind::GetRegisteredCollection().GetRecords())
                    if (Record.BindName == Name) { if (!Collection.Append(Record, Error)) return false; Found = true; break; }
                if (!Found) { Error = TEXT("Missing production array binding"); return false; }
            }
            for(const auto& Record : AdditionalRecords) if(!Collection.Append(Record,Error)) return false;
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
struct FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void GlobalArrayRetainsAndClearsCountedElements()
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
    void OwnerDestructionReleasesItsArrayElements()
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource());
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildTree").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2, *Fixture.Count));
    }
    void SelfCycleThroughAnArrayIsCollected()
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
    void SelfCycleThroughNestedArraysIsCollected()
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource(true));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildCycle").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void FailedOwnerConstructorReleasesCompletedArrayMembers()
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
    void ShutdownCollectsAnArrayCycleWithoutExplicitCollection()
    {
        FSourceArrayReferenceFixture Fixture; const bool Started = Fixture.Start(OwnerSource());
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("BuildCycle").IsEmpty(), *Fixture.Error));
        ASSERT_THAT(AreEqual(0, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void ExternalReferenceKeepsAnArrayCycleAliveUntilReleased()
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
    void ExternalReferenceCanReleaseAnArrayCycleAfterShutdown()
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
    void MutualCycleThroughArraysIsCollectedAfterItsRootIsCleared()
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
    void InlineStructArrayCycleIsCollectedAndDestructedOnce()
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
    void InsertionAndRemovalRetainOnlyTheRemainingCountedElements()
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

    void InvalidInsertionAndRemovalDoNotChangeStoredElements()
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

    void DirectElementInsertionAliasIsRejectedBeforeStorageMoves()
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

    void CountedReferenceSortPreservesNullsAliasesAndOwnership()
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

    void FailedComparisonPreservesOriginalOrderAndReferences()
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

    void ComparisonCannotMutateItsArrayBeforePermutationCompletes()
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

    void UnorderedElementsRejectSortWithoutLosingTheirReferences()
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

    void ReserveRetainsCountedElementsNullsAndDuplicateAliases()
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

    void ReserveDuringComparisonIsRejectedBeforeStorageRelocates()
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

    void ResizeAndResetReleaseOnlyRemovedCountedReferences()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { int Id; Node(int Value) { Id = Value; } ~Node() { Destroyed += 1; } }
TArray<Node@> Values;
void Build() { Node@ Shared = Node(2); Values.Add(Node(1)); Values.Add(Shared); Values.Add(Shared); Values.Add(Node(3)); }
void Grow() { Values.SetNum(7); }
int CheckGrowth() { if (Values[4] != nullptr || Values[5] != nullptr || Values[6] != nullptr) return -1; if (Values[1] != Values[2]) return -2; return Values[0].Id * 100 + Values[1].Id * 10 + Values[3].Id; }
void ShrinkDuplicate() { Values.SetNum(2); }
int Read() { return Values.Num() * 100 + Values[0].Id * 10 + Values[1].Id; }
void Invalid() { Values.SetNum(-1); }
void Reset() { Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        const auto Call = [&](const char* Name) { const FString Error = Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.IsEmpty(), *Error)); };
        const auto Read = [&](const char* Name, int32 Expected) { int32 Value=-1; const FString Error=Fixture.Call(Name,&Value); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(Expected,Value)); };
        Call("Build"); Call("Grow"); Read("CheckGrowth",123); Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        Call("ShrinkDuplicate"); Read("Read",212); Fixture.Collect(); ASSERT_THAT(AreEqual(1,*Fixture.Count));
        const FString Invalid=Fixture.Call("Invalid"); ASSERT_THAT(IsTrue(Invalid.Contains(TEXT("negative")),*Invalid)); Read("Read",212);
        Call("Reset"); Fixture.Collect(); ASSERT_THAT(AreEqual(3,*Fixture.Count)); Fixture.Shutdown(); ASSERT_THAT(AreEqual(3,*Fixture.Count));
    }

    void ResizeAndResetDuringComparisonPreserveTheOriginalArray()
    {
        for (const TCHAR* Operation : {TEXT("Values.SetNum(20)"), TEXT("Values.Reset()")})
        {
            FSourceArrayReferenceFixture Fixture;
            const FString Source=FString::Printf(TEXT(R"AS(
int Destroyed; bool Mutate=true;
class Node { int Id; Node(int Value) { Id=Value; } ~Node() { Destroyed+=1; } int opCmp(const Node@ Other) const { if (Mutate) { %s; } return Id-Other.Id; } }
TArray<Node@> Values;
void Build() { Values.Add(Node(3)); Values.Add(Node(1)); Values.Add(Node(2)); }
void Sort() { Values.Sort(); }
int Read() { return Values.Num()*1000+Values[0].Id*100+Values[1].Id*10+Values[2].Id; }
void Recover() { Mutate=false; Values.Sort(); }
void Clear() { Values.Empty(); }
)AS"),Operation);
            const bool Started=Fixture.Start(Source); ASSERT_THAT(IsTrue(Started,*Fixture.Error));
            const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
            const FString Error=Fixture.Call("Sort"); ASSERT_THAT(IsTrue(Error.Contains(TEXT("while sorting")),*Error));
            int32 Before=-1; const FString ReadBefore=Fixture.Call("Read",&Before); ASSERT_THAT(IsTrue(ReadBefore.IsEmpty(),*ReadBefore)); ASSERT_THAT(AreEqual(3312,Before));
            Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
            const FString Recovered=Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered));
            int32 After=-1; const FString ReadAfter=Fixture.Call("Read",&After); ASSERT_THAT(IsTrue(ReadAfter.IsEmpty(),*ReadAfter)); ASSERT_THAT(AreEqual(3123,After));
            const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); Fixture.Collect(); ASSERT_THAT(AreEqual(3,*Fixture.Count));
        }
    }

    void ResizeConstructsNativeValuesTransactionallyAndRejectsConstructorReentry()
    {
        FArrayElementState State; TGuardValue<FArrayElementState*> Active(ActiveArrayElementState,&State);
        FSourceArrayReferenceFixture Fixture; const auto Records=ArrayTrackedRecords();
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TArray<FArrayTrackedValue> Values;
void Build() { FArrayTrackedValue First; First.Value=7; Values.Add(First); FArrayTrackedValue Second; Second.Value=9; Values.Add(Second); }
void Grow() { Values.SetNum(5); }
int Read() { return Values.Num()*100+Values[0].Value*10+Values[1].Value; }
int CheckDefaults() { return Values[2].Value+Values[3].Value+Values[4].Value; }
void Reenter() { Values.Reset(); }
void Shrink() { Values.SetNum(1); }
void Clear() { Values.Reset(); }
)AS"),Records);
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built)); ASSERT_THAT(AreEqual(2,State.Live));
        const auto* Global=Fixture.Engine.Ptr->FindGlobalProperty("","Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage=nullptr; const auto Lease=Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(),Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage)); auto& Values=*static_cast<FScriptArray*>(Storage);
        const void* Data=Values.GetData(); const int32 Capacity=Values.Max(), Copies=State.Copies, Destroyed=State.Destroyed;
        State.FailAt=State.Defaults+2; const FString Failed=Fixture.Call("Grow");
        ASSERT_THAT(IsTrue(Failed.Contains(TEXT("injected array element")),*Failed));
        ASSERT_THAT(AreEqual(2,State.Live)); ASSERT_THAT(AreEqual(Destroyed+1,State.Destroyed)); ASSERT_THAT(AreEqual(Copies,State.Copies));
        ASSERT_THAT(IsTrue(Data==Values.GetData())); ASSERT_THAT(AreEqual(Capacity,Values.Max()));
        int32 Before=-1; const FString ReadBefore=Fixture.Call("Read",&Before); ASSERT_THAT(IsTrue(ReadBefore.IsEmpty(),*ReadBefore)); ASSERT_THAT(AreEqual(279,Before));
        State.FailAt=0; State.BeforeDefault=[&Fixture] { return Fixture.Call("Reenter"); };
        const FString Reentered=Fixture.Call("Grow"); ASSERT_THAT(IsTrue(Reentered.Contains(TEXT("lifetime")),*Reentered));
        ASSERT_THAT(AreEqual(2,State.Live)); ASSERT_THAT(IsTrue(Data==Values.GetData())); ASSERT_THAT(AreEqual(Copies,State.Copies));
        State.BeforeDefault=nullptr; const FString Grown=Fixture.Call("Grow"); ASSERT_THAT(IsTrue(Grown.IsEmpty(),*Grown));
        ASSERT_THAT(AreEqual(5,State.Live)); ASSERT_THAT(AreEqual(Copies,State.Copies));
        int32 After=-1; const FString ReadAfter=Fixture.Call("Read",&After); ASSERT_THAT(IsTrue(ReadAfter.IsEmpty(),*ReadAfter)); ASSERT_THAT(AreEqual(579,After));
        int32 Defaults=-1; const FString ReadDefaults=Fixture.Call("CheckDefaults",&Defaults); ASSERT_THAT(IsTrue(ReadDefaults.IsEmpty(),*ReadDefaults)); ASSERT_THAT(AreEqual(0,Defaults));
        const FString Shrunk=Fixture.Call("Shrink"); ASSERT_THAT(IsTrue(Shrunk.IsEmpty(),*Shrunk)); ASSERT_THAT(AreEqual(1,State.Live));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); ASSERT_THAT(AreEqual(0,State.Live));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0,State.Live));
    }

    void SwapPreservesCountedAliasesNullsAndBounds()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { int Id; Node(int Value) { Id=Value; } ~Node() { Destroyed+=1; } }
TArray<Node@> Values;
void Build() { Node@ Shared=Node(2); Values.Add(Node(1)); Values.Add(Shared); Values.Add(Shared); Values.Add(nullptr); Values.Add(Node(3)); }
void Exchange() { Values.Swap(0,4); Values.Swap(1,2); Values.Swap(2,2); }
int Read() { if(Values[3]!=nullptr || Values[1]!=Values[2]) return -1; return Values.Num()*1000+Values[0].Id*100+Values[1].Id*10+Values[4].Id; }
void MoveNull() { Values.Swap(0,3); }
int ReadNull() { if(Values[0]!=nullptr || Values[1]!=Values[2]) return -1; return Values.Num()*1000+Values[3].Id*100+Values[1].Id*10+Values[4].Id; }
void Negative() { Values.Swap(-1,0); }
void PastEnd() { Values.Swap(0,Values.Num()); }
void InvalidSelf() { Values.Swap(-1,-1); }
void Clear() { Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const auto Call=[&](const char* Name){const FString Error=Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error));};
        const auto Read=[&](const char* Name,int32 Expected){int32 Result=-1; const FString Error=Fixture.Call(Name,&Result); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(Expected,Result));};
        Call("Build"); const auto* Global=Fixture.Engine.Ptr->FindGlobalProperty("","Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage=nullptr; const auto Lease=Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(),Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage)); const auto& Native=*static_cast<FScriptArray*>(Storage);
        const void* Data=Native.GetData(); const int32 Capacity=Native.Max();
        Call("Exchange"); Read("Read",5321); Call("MoveNull"); Read("ReadNull",5321);
        for(const char* Name : {"Negative","PastEnd","InvalidSelf"})
        {
            const FString Error=Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.Contains(TEXT("bounds")),*Error)); Read("ReadNull",5321);
        }
        ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max()));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count)); Call("Clear"); Fixture.Collect(); ASSERT_THAT(AreEqual(3,*Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(3,*Fixture.Count));
    }

    void SwapDuringComparisonPreservesOriginalOrderAndRecovers()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; bool Mutate=true;
class Node { int Id; Node(int Value) { Id=Value; } ~Node() { Destroyed+=1; } int opCmp(const Node@ Other) const { if(Mutate) Values.Swap(0,1); return Id-Other.Id; } }
TArray<Node@> Values;
void Build() { Values.Add(Node(3)); Values.Add(Node(1)); Values.Add(Node(2)); }
void Sort() { Values.Sort(); }
int Read() { return Values.Num()*1000+Values[0].Id*100+Values[1].Id*10+Values[2].Id; }
void Recover() { Mutate=false; Values.Sort(); }
void Clear() { Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        const FString Failed=Fixture.Call("Sort"); ASSERT_THAT(IsTrue(Failed.Contains(TEXT("while sorting")),*Failed));
        int32 Before=-1; const FString ReadBefore=Fixture.Call("Read",&Before); ASSERT_THAT(IsTrue(ReadBefore.IsEmpty(),*ReadBefore)); ASSERT_THAT(AreEqual(3312,Before));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        const FString Recovered=Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered));
        int32 After=-1; const FString ReadAfter=Fixture.Call("Read",&After); ASSERT_THAT(IsTrue(ReadAfter.IsEmpty(),*ReadAfter)); ASSERT_THAT(AreEqual(3123,After));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); Fixture.Collect(); ASSERT_THAT(AreEqual(3,*Fixture.Count));
    }

    void SwapDuringElementConstructionPreservesNativeValuesAndRecovers()
    {
        FArrayElementState State; TGuardValue<FArrayElementState*> Active(ActiveArrayElementState,&State);
        FSourceArrayReferenceFixture Fixture; const auto Records=ArrayTrackedRecords();
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TArray<FArrayTrackedValue> Values;
void Build() { FArrayTrackedValue First; First.Value=7; Values.Add(First); FArrayTrackedValue Second; Second.Value=9; Values.Add(Second); }
void Grow() { Values.SetNum(5); }
void Exchange() { Values.Swap(0,1); }
int Read() { return Values.Num()*100+Values[0].Value*10+Values[1].Value; }
void Clear() { Values.Reset(); }
)AS"),Records);
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built)); ASSERT_THAT(AreEqual(2,State.Live));
        const auto* Global=Fixture.Engine.Ptr->FindGlobalProperty("","Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage=nullptr; const auto Lease=Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(),Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage)); const auto& Values=*static_cast<FScriptArray*>(Storage);
        const void* Data=Values.GetData(); const int32 Capacity=Values.Max(),Copies=State.Copies,Destroyed=State.Destroyed;
        State.BeforeDefault=[&Fixture]{return Fixture.Call("Exchange");};
        const FString Failed=Fixture.Call("Grow"); ASSERT_THAT(IsTrue(Failed.Contains(TEXT("lifetime")),*Failed));
        ASSERT_THAT(AreEqual(2,State.Live)); ASSERT_THAT(AreEqual(Copies,State.Copies)); ASSERT_THAT(AreEqual(Destroyed,State.Destroyed));
        ASSERT_THAT(IsTrue(Data==Values.GetData())); ASSERT_THAT(AreEqual(Capacity,Values.Max()));
        int32 Before=-1; const FString ReadBefore=Fixture.Call("Read",&Before); ASSERT_THAT(IsTrue(ReadBefore.IsEmpty(),*ReadBefore)); ASSERT_THAT(AreEqual(279,Before));
        State.BeforeDefault=nullptr; const FString Exchanged=Fixture.Call("Exchange"); ASSERT_THAT(IsTrue(Exchanged.IsEmpty(),*Exchanged));
        int32 After=-1; const FString ReadAfter=Fixture.Call("Read",&After); ASSERT_THAT(IsTrue(ReadAfter.IsEmpty(),*ReadAfter)); ASSERT_THAT(AreEqual(297,After));
        ASSERT_THAT(AreEqual(2,State.Live)); ASSERT_THAT(AreEqual(Copies,State.Copies)); ASSERT_THAT(AreEqual(Destroyed,State.Destroyed));
        ASSERT_THAT(IsTrue(Data==Values.GetData())); ASSERT_THAT(AreEqual(Capacity,Values.Max()));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); ASSERT_THAT(AreEqual(0,State.Live));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0,State.Live));
    }

    void IteratorBoundsFailuresReleaseTheirIterationScopes()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TArray<int> Values;
int EmptyState() { auto It=Values.Iterator(); return It.CanProceed ? 1 : 0; }
void EmptyProceed() { auto It=Values.Iterator(); It.Proceed(); }
void Build() { Values.Add(7); }
void Overrun() { auto It=Values.Iterator(); It.Proceed(); It.Proceed(); }
int Read() { return Values.Num()*100+Values[0]; }
void Recover() { Values.Add(9); }
void Clear() { Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        int32 Empty=-1; const FString EmptyRead=Fixture.Call("EmptyState",&Empty); ASSERT_THAT(IsTrue(EmptyRead.IsEmpty(),*EmptyRead)); ASSERT_THAT(AreEqual(0,Empty));
        const FString EmptyError=Fixture.Call("EmptyProceed"); ASSERT_THAT(IsTrue(EmptyError.Contains(TEXT("bounds")),*EmptyError));
        const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        const FString PastEnd=Fixture.Call("Overrun"); ASSERT_THAT(IsTrue(PastEnd.Contains(TEXT("bounds")),*PastEnd));
        int32 Before=-1; const FString Read=Fixture.Call("Read",&Before); ASSERT_THAT(IsTrue(Read.IsEmpty(),*Read)); ASSERT_THAT(AreEqual(107,Before));
        const FString Recovered=Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered));
        int32 After=-1; const FString ReadAfter=Fixture.Call("Read",&After); ASSERT_THAT(IsTrue(ReadAfter.IsEmpty(),*ReadAfter)); ASSERT_THAT(AreEqual(207,After));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared));
    }

    void IteratorCopiesAssignmentsAndSelfAssignmentKeepIndependentPositions()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TArray<int> Values;
void Build() { Values.Add(10); Values.Add(20); Values.Add(30); }
int ReadCopies()
{
    auto It=Values.Iterator(); int First=It.Proceed(); int CopyNext; int OriginalNext;
    { TArrayIterator<int> Copy=It; CopyNext=Copy.Proceed(); OriginalNext=It.Proceed(); It=Copy; It=It; }
    int Last=It.Proceed(); if(It.CanProceed) return -1;
    return First+CopyNext*10+OriginalNext*100+Last*1000;
}
void Clear() { Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        int32 Result=-1; const FString Read=Fixture.Call("ReadCopies",&Result); ASSERT_THAT(IsTrue(Read.IsEmpty(),*Read)); ASSERT_THAT(AreEqual(32210,Result));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared));
        const FString Rebuilt=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Rebuilt.IsEmpty(),*Rebuilt));
        Result=-1; const FString Again=Fixture.Call("ReadCopies",&Result); ASSERT_THAT(IsTrue(Again.IsEmpty(),*Again)); ASSERT_THAT(AreEqual(32210,Result));
    }

    void IterationRejectsStructuralMutationsAndUnwindsEveryFailedCall()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TArray<int> Values;
void Build() { Values.Add(3); Values.Add(1); Values.Add(2); }
int Read() { return Values.Num()*1000+Values[0]*100+Values[1]*10+Values[2]; }
void AddDuring() { auto It=Values.Iterator(); Values.Add(9); }
void InsertDuring() { auto It=Values.Iterator(); Values.Insert(9); }
void RemoveDuring() { auto It=Values.Iterator(); Values.RemoveAt(0); }
void SwapDuring() { auto It=Values.Iterator(); Values.Swap(0,1); }
void SortDuring() { auto It=Values.Iterator(); Values.Sort(); }
void ReserveDuring() { auto It=Values.Iterator(); Values.Reserve(1024); }
void ResizeDuring() { auto It=Values.Iterator(); Values.SetNum(5); }
void ResetDuring() { auto It=Values.Iterator(); Values.Reset(); }
void EmptyDuring() { auto It=Values.Iterator(); Values.Empty(); }
void AssignDuring() { auto It=Values.Iterator(); TArray<int> Other; Other.Add(9); Values=Other; }
void Touch() { Values.Swap(0,0); }
void Clear() { Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        const auto* Global=Fixture.Engine.Ptr->FindGlobalProperty("","Values"); ASSERT_THAT(IsNotNull(Global)); void* Storage=nullptr;
        const auto Lease=Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(),Storage); ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage));
        const auto& Values=*static_cast<FScriptArray*>(Storage); const void* Data=Values.GetData(); const int32 Capacity=Values.Max();
        for(const char* Name : {"AddDuring","InsertDuring","RemoveDuring","SwapDuring","SortDuring","ReserveDuring","ResizeDuring","ResetDuring","EmptyDuring","AssignDuring"})
        {
            const FString Error=Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.Contains(TEXT("iteration")),*Error));
            int32 Result=-1; const FString Read=Fixture.Call("Read",&Result); ASSERT_THAT(IsTrue(Read.IsEmpty(),*Read)); ASSERT_THAT(AreEqual(3312,Result));
            ASSERT_THAT(IsTrue(Data==Values.GetData())); ASSERT_THAT(AreEqual(Capacity,Values.Max()));
            const FString Recovered=Fixture.Call("Touch"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered));
        }
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared));
    }

    void IteratorHandleReferencesPreserveAliasesNullsAndExactReleaseCounts()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; class Node { int Id=7; ~Node() { Destroyed+=1; } } TArray<Node@> Values;
void Build() { Node@ Shared=Node(); Values.Add(Shared); Values.Add(Shared); Values.Add(nullptr); }
int Read() { auto It=Values.Iterator(); Node@ First=It.Proceed(); Node@ Second=It.Proceed(); Node@ Empty=It.Proceed();
    if(First!=Second || Empty!=nullptr || It.CanProceed) return -1; return First.Id*100+Second.Id; }
void Clear() { Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        int32 Result=-1; const FString Read=Fixture.Call("Read",&Result); ASSERT_THAT(IsTrue(Read.IsEmpty(),*Read)); ASSERT_THAT(AreEqual(707,Result));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); Fixture.Collect(); ASSERT_THAT(AreEqual(1,*Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1,*Fixture.Count));
    }

    void AppendPreservesCountedAliasesNullsAndSelfAppend()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { int Id; Node(int Value) { Id=Value; } ~Node() { Destroyed+=1; } }
TArray<Node@> Source; TArray<Node@> Values;
void Build() { Node@ Shared=Node(7); Source.Add(Shared); Source.Add(Shared); Source.Add(nullptr); Values.Add(nullptr); Values.Append(Source); }
int Read() { if(Values[0]!=nullptr || Values[3]!=nullptr || Values[1]!=Values[2]) return -1; return Values.Num()*100+Values[1].Id; }
void ClearSource() { Source.Reset(); }
int SelfAppend() { Values.Append(Values); if(Values[4]!=nullptr || Values[7]!=nullptr || Values[1]!=Values[5] || Values[2]!=Values[6]) return -1; return Values.Num(); }
void Clear() { Source.Reset(); Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        int32 Value=-1; const FString Read=Fixture.Call("Read",&Value); ASSERT_THAT(IsTrue(Read.IsEmpty(),*Read)); ASSERT_THAT(AreEqual(407,Value));
        const FString SourceCleared=Fixture.Call("ClearSource"); ASSERT_THAT(IsTrue(SourceCleared.IsEmpty(),*SourceCleared));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        int32 Self=-1; const FString Appended=Fixture.Call("SelfAppend",&Self); ASSERT_THAT(IsTrue(Appended.IsEmpty(),*Appended)); ASSERT_THAT(AreEqual(8,Self));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1,*Fixture.Count)); Fixture.Shutdown(); ASSERT_THAT(AreEqual(1,*Fixture.Count));
    }

    void AppendCopyFailuresPreserveBothArraysAndReleaseOnlyConstructedCandidates()
    {
        FArrayElementState State; TGuardValue<FArrayElementState*> Guard(ActiveArrayElementState,&State);
        FSourceArrayReferenceFixture Fixture; const auto Records=ArrayTrackedRecords();
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TArray<FArrayTrackedValue> Source; TArray<FArrayTrackedValue> Values;
void Build() { Source.SetNum(2); Source[0].Value=1; Source[1].Value=2; Values.SetNum(1); Values[0].Value=9; }
void AppendSource() { Values.Append(Source); }
int ReadSource() { return Source.Num()*100+Source[0].Value*10+Source[1].Value; }
int Read() { return Values.Num()*100+Values[0].Value; }
void ReenterSource() { Source.Reset(); }
void ReenterDestination() { Values.Reset(); }
void Clear() { Source.Reset(); Values.Reset(); }
)AS"),Records);
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built)); ASSERT_THAT(AreEqual(3,State.Live));
        const auto* Global=Fixture.Engine.Ptr->FindGlobalProperty("","Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage=nullptr; const auto Lease=Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(),Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage)); const auto& Native=*static_cast<FScriptArray*>(Storage);
        const void* Data=Native.GetData(); const int32 Capacity=Native.Max();
        const auto Read=[&](const char* Name,int32 Expected) { int32 Value=-1; const FString Error=Fixture.Call(Name,&Value); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(Expected,Value)); };
        State.FailCopyAt=2; const FString Failed=Fixture.Call("AppendSource"); ASSERT_THAT(IsTrue(Failed.Contains(TEXT("injected array copy")),*Failed));
        ASSERT_THAT(AreEqual(2,State.CopyAttempts)); ASSERT_THAT(AreEqual(1,State.Copies)); ASSERT_THAT(AreEqual(1,State.Destroyed)); ASSERT_THAT(AreEqual(3,State.Live));
        ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max())); Read("Read",109); Read("ReadSource",212);
        State.FailCopyAt=0;
        for(const char* Target : {"ReenterSource","ReenterDestination"})
        {
            State.BeforeCopy=[&Fixture,Target] { return Fixture.Call(Target); };
            const FString Reentered=Fixture.Call("AppendSource"); ASSERT_THAT(IsTrue(Reentered.Contains(TEXT("lifetime")),*Reentered));
            ASSERT_THAT(AreEqual(3,State.Live)); ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max()));
            Read("Read",109); Read("ReadSource",212);
        }
        State.BeforeCopy=nullptr; const FString Recovered=Fixture.Call("AppendSource"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered));
        Read("Read",309); Read("ReadSource",212); ASSERT_THAT(AreEqual(5,State.Live)); ASSERT_THAT(AreEqual(3,State.Copies));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared));
        ASSERT_THAT(AreEqual(0,State.Live)); ASSERT_THAT(AreEqual(3,State.Defaults)); ASSERT_THAT(AreEqual(6,State.Destroyed));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0,State.Live));
    }

    void AppendRejectsSortingAndIterationMutationsAndRecovers()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; bool Mutate=true;
class Node { int Id; Node(int Value) { Id=Value; } ~Node() { Destroyed+=1; } int opCmp(const Node@ Other) const { if(Mutate) Values.Append(Extra); return Id-Other.Id; } }
TArray<Node@> Values; TArray<Node@> Extra; TArray<int> Numbers; TArray<int> Empty;
void Build() { Values.Add(Node(3)); Values.Add(Node(1)); Values.Add(Node(2)); Extra.Add(Node(9)); Numbers.Add(1); }
void SortWithMutation() { Values.Sort(); }
void SortNormally() { Mutate=false; Values.Sort(); }
int Read() { return Values.Num()*1000+Values[0].Id*100+Values[1].Id*10+Values[2].Id; }
void AppendDuringIteration() { auto It=Numbers.Iterator(); Numbers.Append(Empty); }
int ReadNumbers() { return Numbers.Num()*100+Numbers[0]; }
void Recover() { Numbers.Add(2); }
void Clear() { Values.Reset(); Extra.Reset(); Numbers.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        const auto Read=[&](const char* Name,int32 Expected) { int32 Value=-1; const FString Error=Fixture.Call(Name,&Value); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(Expected,Value)); };
        const FString SortError=Fixture.Call("SortWithMutation"); ASSERT_THAT(IsTrue(SortError.Contains(TEXT("sorting")),*SortError)); Read("Read",3312);
        const FString IterationError=Fixture.Call("AppendDuringIteration"); ASSERT_THAT(IsTrue(IterationError.Contains(TEXT("iteration")),*IterationError)); Read("ReadNumbers",101);
        const FString Recovered=Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered)); Read("ReadNumbers",201);
        const FString Sorted=Fixture.Call("SortNormally"); ASSERT_THAT(IsTrue(Sorted.IsEmpty(),*Sorted)); Read("Read",3123);
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); Fixture.Collect(); ASSERT_THAT(AreEqual(4,*Fixture.Count));
    }

    void UniqueAndRemoveUseHandleIdentityAndReleaseOnlyRemovedReferences()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { int Id; Node(int Value) { Id=Value; } ~Node() { Destroyed+=1; } }
Node@ Root; TArray<Node@> Values;
int BuildUniqueReferences()
{
    Root=Node(7); Node@ Other=Node(7); int Flags=0;
    if(Values.AddUnique(Root)) Flags+=1;
    if(Values.AddUnique(Root)) Flags+=10;
    if(Values.AddUnique(Other)) Flags+=2;
    if(Values.AddUnique(nullptr)) Flags+=4;
    if(Values.AddUnique(nullptr)) Flags+=100;
    Values.Add(Root); Values.Add(Root); return Flags;
}
int Erase() { return Values.Remove(Values[3]); }
int Read() { if(Values[1]!=nullptr || Values[0]==Root) return -1; return Values.Num()*100+Values[0].Id; }
void ClearRoot() { Root=nullptr; }
void Clear() { Values.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const auto Read=[&](const char* Name,int32 Expected) { int32 Result=-1; const FString Error=Fixture.Call(Name,&Result); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(Expected,Result)); };
        Read("BuildUniqueReferences",7); Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        Read("Erase",3); Read("Read",207); Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        const FString RootCleared=Fixture.Call("ClearRoot"); ASSERT_THAT(IsTrue(RootCleared.IsEmpty(),*RootCleared)); Fixture.Collect(); ASSERT_THAT(AreEqual(1,*Fixture.Count));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); Fixture.Collect(); ASSERT_THAT(AreEqual(2,*Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2,*Fixture.Count));
    }

    void UniqueAndRemoveRejectNonComparableValuesEvenWhenEmpty()
    {
        FArrayElementState State; TGuardValue<FArrayElementState*> Guard(ActiveArrayElementState,&State);
        FSourceArrayReferenceFixture Fixture; const auto Records=ArrayTrackedRecords();
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; FArrayTrackedValue Needle; TArray<FArrayTrackedValue> Values;
void Build() { Needle.Value=2; Values.SetNum(2); Values[0].Value=1; Values[1].Value=2; }
bool Unique() { return Values.AddUnique(Needle); }
int Remove() { return Values.Remove(Needle); }
int Read() { return Values.Num()*100+Values[0].Value*10+Values[1].Value; }
void Clear() { Values.Reset(); }
)AS"),Records);
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        const auto* Global=Fixture.Engine.Ptr->FindGlobalProperty("","Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage=nullptr; const auto Lease=Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(),Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage)); const auto& Native=*static_cast<FScriptArray*>(Storage);
        const void* Data=Native.GetData(); const int32 Capacity=Native.Max();
        for(const char* Name : {"Unique","Remove"})
        {
            const FString Failed=Fixture.Call(Name); ASSERT_THAT(IsTrue(Failed.Contains(TEXT("cannot be compared")),*Failed));
            ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max()));
            int32 Read=-1; const FString Error=Fixture.Call("Read",&Read); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(212,Read));
            ASSERT_THAT(AreEqual(3,State.Live)); ASSERT_THAT(AreEqual(0,State.Copies)); ASSERT_THAT(AreEqual(0,State.Destroyed));
        }
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); ASSERT_THAT(AreEqual(0,Native.Num()));
        const void* EmptyData=Native.GetData(); const int32 EmptyCapacity=Native.Max();
        for(const char* Name : {"Unique","Remove"})
        {
            const FString Failed=Fixture.Call(Name); ASSERT_THAT(IsTrue(Failed.Contains(TEXT("cannot be compared")),*Failed));
            ASSERT_THAT(AreEqual(0,Native.Num())); ASSERT_THAT(IsTrue(EmptyData==Native.GetData())); ASSERT_THAT(AreEqual(EmptyCapacity,Native.Max()));
        }
        ASSERT_THAT(AreEqual(1,State.Live)); Fixture.Shutdown(); ASSERT_THAT(AreEqual(0,State.Live));
        ASSERT_THAT(AreEqual(3,State.Defaults)); ASSERT_THAT(AreEqual(0,State.Copies)); ASSERT_THAT(AreEqual(3,State.Destroyed));
    }

    void UniqueAndRemoveFailuresPreserveNativeValuesAndRejectComparisonReentry()
    {
        FArrayElementState State; TGuardValue<FArrayElementState*> Guard(ActiveArrayElementState,&State);
        FSourceArrayReferenceFixture Fixture; const auto Records=ComparableArrayTrackedRecords();
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; FArrayTrackedValue Needle; TArray<FArrayTrackedValue> Values;
void Build() { Values.SetNum(3); Values[0].Value=2; Values[1].Value=1; Values[2].Value=2; }
bool AddMissing() { Needle.Value=3; return Values.AddUnique(Needle); }
int RemovePresent() { Needle.Value=2; return Values.Remove(Needle); }
int Read() { int Result=Values.Num(); for(int Index=0;Index<Values.Num();++Index) Result=Result*10+Values[Index].Value; return Result; }
void Reenter() { Values.Reset(); }
void Clear() { Values.Reset(); }
)AS"),Records);
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        const auto* Global=Fixture.Engine.Ptr->FindGlobalProperty("","Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage=nullptr; const auto Lease=Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(),Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage)); const auto& Native=*static_cast<FScriptArray*>(Storage);
        const void* Data=Native.GetData(); const int32 Capacity=Native.Max();
        const auto Read=[&](int32 Expected) { int32 Value=-1; const FString Error=Fixture.Call("Read",&Value); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(Expected,Value)); };
        for(const char* Name : {"AddMissing","RemovePresent"})
        {
            State.EqualityAttempts=0; State.FailEqualityAt=2;
            const FString Failed=Fixture.Call(Name); ASSERT_THAT(IsTrue(Failed.Contains(TEXT("injected array equality")),*Failed));
            ASSERT_THAT(AreEqual(2,State.EqualityAttempts)); Read(3212);
            ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max())); ASSERT_THAT(AreEqual(4,State.Live));
            ASSERT_THAT(AreEqual(0,State.Copies)); ASSERT_THAT(AreEqual(0,State.Destroyed)); State.FailEqualityAt=0;
            State.BeforeEquals=[&Fixture] { return Fixture.Call("Reenter"); };
            const FString Reentered=Fixture.Call(Name); ASSERT_THAT(IsTrue(Reentered.Contains(TEXT("modify")),*Reentered));
            State.BeforeEquals=nullptr; Read(3212); ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max()));
            ASSERT_THAT(AreEqual(4,State.Live)); ASSERT_THAT(AreEqual(0,State.Destroyed));
        }
        State.CopyAttempts=0; State.FailCopyAt=1;
        const FString CopyFailed=Fixture.Call("AddMissing"); ASSERT_THAT(IsTrue(CopyFailed.Contains(TEXT("injected array copy")),*CopyFailed));
        State.FailCopyAt=0; Read(3212); ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max()));
        ASSERT_THAT(AreEqual(4,State.Live)); ASSERT_THAT(AreEqual(0,State.Copies)); ASSERT_THAT(AreEqual(0,State.Destroyed));
        State.BeforeCopy=[&Fixture] { return Fixture.Call("Reenter"); };
        const FString CopyReentry=Fixture.Call("AddMissing"); ASSERT_THAT(IsTrue(CopyReentry.Contains(TEXT("lifetime")),*CopyReentry));
        State.BeforeCopy=nullptr; Read(3212); ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max()));
        int32 Added=-1; const FString AddedError=Fixture.Call("AddMissing",&Added); ASSERT_THAT(IsTrue(AddedError.IsEmpty(),*AddedError)); ASSERT_THAT(AreEqual(1,Added));
        Read(42123); ASSERT_THAT(AreEqual(5,State.Live)); ASSERT_THAT(AreEqual(1,State.Copies));
        int32 Removed=-1; const FString RemovedError=Fixture.Call("RemovePresent",&Removed); ASSERT_THAT(IsTrue(RemovedError.IsEmpty(),*RemovedError)); ASSERT_THAT(AreEqual(2,Removed));
        Read(213); ASSERT_THAT(AreEqual(3,State.Live)); ASSERT_THAT(AreEqual(2,State.Destroyed));
        const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); ASSERT_THAT(AreEqual(1,State.Live));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0,State.Live)); ASSERT_THAT(AreEqual(4,State.Defaults)); ASSERT_THAT(AreEqual(1,State.Copies)); ASSERT_THAT(AreEqual(5,State.Destroyed));
    }

    void UniqueAndRemoveRejectSortingAndIterationBeforeNoOpReturns()
    {
        for(const TCHAR* Operation : {TEXT("Values.AddUnique(Values[0])"),TEXT("Values.Remove(Missing)")})
        {
            FSourceArrayReferenceFixture Fixture;
            const bool Started=Fixture.Start(FString::Printf(TEXT(R"AS(
int Destroyed; bool Mutate=true;
class Node { int Id; Node(int Value) { Id=Value; } ~Node() { Destroyed+=1; } int opCmp(const Node@ Other) const { if(Mutate) { %s; } return Id-Other.Id; } }
TArray<Node@> Values; Node@ Missing; TArray<int> Numbers;
void Build() { Values.Add(Node(3)); Values.Add(Node(1)); Values.Add(Node(2)); Missing=Node(9); Numbers.Add(1); }
void SortWithMutation() { Values.Sort(); }
void SortNormally() { Mutate=false; Values.Sort(); }
int Read() { return Values.Num()*1000+Values[0].Id*100+Values[1].Id*10+Values[2].Id; }
void UniqueDuringIteration() { auto It=Numbers.Iterator(); Numbers.AddUnique(1); }
void RemoveDuringIteration() { auto It=Numbers.Iterator(); Numbers.Remove(99); }
int ReadNumbers() { return Numbers.Num()*100+Numbers[0]; }
void Recover() { Numbers.Add(2); }
void Clear() { Values.Reset(); Missing=nullptr; Numbers.Reset(); }
)AS"),Operation));
            ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
            const auto Read=[&](const char* Name,int32 Expected) { int32 Value=-1; const FString Error=Fixture.Call(Name,&Value); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(Expected,Value)); };
            const FString SortError=Fixture.Call("SortWithMutation"); ASSERT_THAT(IsTrue(SortError.Contains(TEXT("sorting")),*SortError)); Read("Read",3312);
            for(const char* Name : {"UniqueDuringIteration","RemoveDuringIteration"})
            { const FString Failed=Fixture.Call(Name); ASSERT_THAT(IsTrue(Failed.Contains(TEXT("iteration")),*Failed)); Read("ReadNumbers",101); }
            const FString Recovered=Fixture.Call("Recover"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered)); Read("ReadNumbers",201);
            const FString Sorted=Fixture.Call("SortNormally"); ASSERT_THAT(IsTrue(Sorted.IsEmpty(),*Sorted)); Read("Read",3123);
            const FString Cleared=Fixture.Call("Clear"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared)); Fixture.Collect(); ASSERT_THAT(AreEqual(4,*Fixture.Count));
            Fixture.Shutdown(); ASSERT_THAT(AreEqual(4,*Fixture.Count));
        }
    }

    void ValidIndexQueriesPreserveSignedBoundsConstArraysAndIteratorLifetimes()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TArray<int> Values;
void BuildIndexProbe() { Values.Add(11); Values.Add(22); }
int EmptyIndexProbe() { TArray<int> Empty; if(Empty.IsValidIndex(-1)||Empty.IsValidIndex(0)) return -1; return 0; }
int ConstIndexProbe()
{
    const TArray<int>& Input=Values;
    int8 Negative=-1; uint8 Small=1; uint16 End=2; int64 Wide=1; uint64 WideZero=0; uint64 Wrapped=4294967296;
    if(Input.IsValidIndex(Negative)||!Input.IsValidIndex(Small)||Input.IsValidIndex(End)
        ||!Input.IsValidIndex(Wide)||!Input.IsValidIndex(WideZero)||!Input.IsValidIndex(Wrapped)) return -5;
    if(!Input.IsValidIndex(0)||!Input.IsValidIndex(1)||Input.IsValidIndex(2)||Input.IsValidIndex(-1)
        ||Input.IsValidIndex(-2147483647-1)||Input.IsValidIndex(2147483647)) return -1;
    auto It=Input.Iterator();
    if(!Input.IsValidIndex(0)||!It.CanProceed) return -2;
    int First=It.Proceed();
    if(!Input.IsValidIndex(1)||!It.CanProceed) return -3;
    int Second=It.Proceed(); if(It.CanProceed) return -4;
    return First*100+Second;
}
int ReadIndexProbe() { return Values.Num()*10000+Values[0]*100+Values[1]; }
int AppendAfterIndexProbe() { Values.Add(33); return Values.Num(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("BuildIndexProbe"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        const auto* Global=Fixture.Engine.Ptr->FindGlobalProperty("","Values"); ASSERT_THAT(IsNotNull(Global));
        void* Storage=nullptr; const auto Lease=Fixture.Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(),Storage);
        ASSERT_THAT(IsTrue(bool(Lease))); ASSERT_THAT(IsNotNull(Storage)); const auto& Native=*static_cast<FScriptArray*>(Storage);
        const void* Data=Native.GetData(); const int32 Capacity=Native.Max();
        const auto Read=[&](const char* Name,int32 Expected) { int32 Value=-9; const FString Error=Fixture.Call(Name,&Value); ASSERT_THAT(IsTrue(Error.IsEmpty(),*Error)); ASSERT_THAT(AreEqual(Expected,Value)); };
        Read("EmptyIndexProbe",0); Read("ConstIndexProbe",1122); Read("ReadIndexProbe",21122);
        ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max()));
        Read("AppendAfterIndexProbe",3); Fixture.Shutdown(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
    }


    void ConstObjectIndexCopyKeepsManagedElementAliveAfterArrayClear()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { int Id; Node(int Value) { Id=Value; } ~Node() { Destroyed+=1; } }
TArray<Node@> Values; Node@ Saved;
Node@ ReadConst(const TArray<Node@>& Input) { return Input[0]; }
void BuildConstCopy() { Values.Add(Node(17)); Saved=ReadConst(Values); Saved.Id=29; }
int ReadConstCopy() { return Saved.Id; }
void ClearConstArray() { Values.Empty(); }
void ClearConstSaved() { Saved=nullptr; }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));if(!Started)return;
        const FString Built=Fixture.Call("BuildConstCopy");ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        int32 Value=-1;const FString Read=Fixture.Call("ReadConstCopy",&Value);ASSERT_THAT(IsTrue(Read.IsEmpty(),*Read));ASSERT_THAT(AreEqual(29,Value));
        const FString Cleared=Fixture.Call("ClearConstArray");ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared));Fixture.Collect();ASSERT_THAT(AreEqual(0,*Fixture.Count));
        Value=-1;const FString StillAlive=Fixture.Call("ReadConstCopy",&Value);ASSERT_THAT(IsTrue(StillAlive.IsEmpty(),*StillAlive));ASSERT_THAT(AreEqual(29,Value));
        const FString Released=Fixture.Call("ClearConstSaved");ASSERT_THAT(IsTrue(Released.IsEmpty(),*Released));Fixture.Collect();ASSERT_THAT(AreEqual(1,*Fixture.Count));
        Fixture.Shutdown();ASSERT_THAT(AreEqual(1,*Fixture.Count));
        TestRunner->AddInfo(TEXT("Const object index control: copiedManagedHandle=1 pointeeMutable=1 survivesArrayClear=1 releasedExactlyOnce=1"));
    }

    void ConstObjectIndexRejectsRebindingReadonlyArraySlot()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; class Node {}
void Rebind(const TArray<Node@>& Input, Node@ Other) { Input[0]=Other; }
)AS"));
        ASSERT_THAT(IsFalse(Started));ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("assignment-requires-modifiable-lvalue")),*Fixture.Error));
        TestRunner->AddInfo(TEXT("Const object index control: readonlySlotRebindingRejected=1 exactModifiableLvalueDiagnostic=1"));
    }

    void ConstObjectIndexCopiesNullWithoutRetainingAnotherElement()
    {
        FSourceArrayReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
class Node { ~Node() { Destroyed+=1; } }
TArray<Node@> Values; Node@ Saved;
Node@ ReadConstAt(const TArray<Node@>& Input, int Index) { return Input[Index]; }
void BuildConstNull() { Values.Add(nullptr); Values.Add(Node()); Saved=ReadConstAt(Values,0); }
int ReadConstNull() { return Saved==nullptr?1:0; }
void ClearConstNullArray() { Values.Empty(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));if(!Started)return;
        const FString Built=Fixture.Call("BuildConstNull");ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        int32 Value=-1;const FString Read=Fixture.Call("ReadConstNull",&Value);ASSERT_THAT(IsTrue(Read.IsEmpty(),*Read));ASSERT_THAT(AreEqual(1,Value));
        const FString Cleared=Fixture.Call("ClearConstNullArray");ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared));Fixture.Collect();ASSERT_THAT(AreEqual(1,*Fixture.Count));
        Fixture.Shutdown();ASSERT_THAT(AreEqual(1,*Fixture.Count));
        TestRunner->AddInfo(TEXT("Const object index control: nullHandleCopied=1 unrelatedElementNotRetained=1 releasedExactlyOnce=1"));
    }

};

TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.GlobalArrayRetainsAndClearsCountedElements", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.GlobalArrayRetainsAndClearsCountedElements();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.OwnerDestructionReleasesItsArrayElements", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.OwnerDestructionReleasesItsArrayElements();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.SelfCycleThroughAnArrayIsCollected", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.SelfCycleThroughAnArrayIsCollected();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.SelfCycleThroughNestedArraysIsCollected", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.SelfCycleThroughNestedArraysIsCollected();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.FailedOwnerConstructorReleasesCompletedArrayMembers", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.FailedOwnerConstructorReleasesCompletedArrayMembers();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ShutdownCollectsAnArrayCycleWithoutExplicitCollection", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ShutdownCollectsAnArrayCycleWithoutExplicitCollection();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ExternalReferenceKeepsAnArrayCycleAliveUntilReleased", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ExternalReferenceKeepsAnArrayCycleAliveUntilReleased();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ExternalReferenceCanReleaseAnArrayCycleAfterShutdown", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ExternalReferenceCanReleaseAnArrayCycleAfterShutdown();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.MutualCycleThroughArraysIsCollectedAfterItsRootIsCleared", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.MutualCycleThroughArraysIsCollectedAfterItsRootIsCleared();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.InlineStructArrayCycleIsCollectedAndDestructedOnce", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.InlineStructArrayCycleIsCollectedAndDestructedOnce();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.InsertionAndRemovalRetainOnlyTheRemainingCountedElements", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.InsertionAndRemovalRetainOnlyTheRemainingCountedElements();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.InvalidInsertionAndRemovalDoNotChangeStoredElements", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.InvalidInsertionAndRemovalDoNotChangeStoredElements();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.DirectElementInsertionAliasIsRejectedBeforeStorageMoves", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.DirectElementInsertionAliasIsRejectedBeforeStorageMoves();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.CountedReferenceSortPreservesNullsAliasesAndOwnership", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.CountedReferenceSortPreservesNullsAliasesAndOwnership();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.FailedComparisonPreservesOriginalOrderAndReferences", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.FailedComparisonPreservesOriginalOrderAndReferences();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ComparisonCannotMutateItsArrayBeforePermutationCompletes", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ComparisonCannotMutateItsArrayBeforePermutationCompletes();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.UnorderedElementsRejectSortWithoutLosingTheirReferences", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.UnorderedElementsRejectSortWithoutLosingTheirReferences();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ReserveRetainsCountedElementsNullsAndDuplicateAliases", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ReserveRetainsCountedElementsNullsAndDuplicateAliases();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ReserveDuringComparisonIsRejectedBeforeStorageRelocates", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ReserveDuringComparisonIsRejectedBeforeStorageRelocates();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ResizeAndResetReleaseOnlyRemovedCountedReferences", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ResizeAndResetReleaseOnlyRemovedCountedReferences();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ResizeAndResetDuringComparisonPreserveTheOriginalArray", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ResizeAndResetDuringComparisonPreserveTheOriginalArray();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ResizeConstructsNativeValuesTransactionallyAndRejectsConstructorReentry", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ResizeConstructsNativeValuesTransactionallyAndRejectsConstructorReentry();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.SwapPreservesCountedAliasesNullsAndBounds", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.SwapPreservesCountedAliasesNullsAndBounds();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.SwapDuringComparisonPreservesOriginalOrderAndRecovers", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.SwapDuringComparisonPreservesOriginalOrderAndRecovers();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.SwapDuringElementConstructionPreservesNativeValuesAndRecovers", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.SwapDuringElementConstructionPreservesNativeValuesAndRecovers();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.IteratorBoundsFailuresReleaseTheirIterationScopes", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.IteratorBoundsFailuresReleaseTheirIterationScopes();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.IteratorCopiesAssignmentsAndSelfAssignmentKeepIndependentPositions", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.IteratorCopiesAssignmentsAndSelfAssignmentKeepIndependentPositions();
}
#if AS_ITERATOR_DEBUGGING
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.IterationRejectsStructuralMutationsAndUnwindsEveryFailedCall", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.IterationRejectsStructuralMutationsAndUnwindsEveryFailedCall();
}
#endif
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.IteratorHandleReferencesPreserveAliasesNullsAndExactReleaseCounts", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.IteratorHandleReferencesPreserveAliasesNullsAndExactReleaseCounts();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.AppendPreservesCountedAliasesNullsAndSelfAppend", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.AppendPreservesCountedAliasesNullsAndSelfAppend();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.AppendCopyFailuresPreserveBothArraysAndReleaseOnlyConstructedCandidates", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.AppendCopyFailuresPreserveBothArraysAndReleaseOnlyConstructedCandidates();
}
#if AS_ITERATOR_DEBUGGING
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.AppendRejectsSortingAndIterationMutationsAndRecovers", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.AppendRejectsSortingAndIterationMutationsAndRecovers();
}
#endif
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.UniqueAndRemoveUseHandleIdentityAndReleaseOnlyRemovedReferences", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.UniqueAndRemoveUseHandleIdentityAndReleaseOnlyRemovedReferences();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.UniqueAndRemoveRejectNonComparableValuesEvenWhenEmpty", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.UniqueAndRemoveRejectNonComparableValuesEvenWhenEmpty();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.UniqueAndRemoveFailuresPreserveNativeValuesAndRejectComparisonReentry", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.UniqueAndRemoveFailuresPreserveNativeValuesAndRejectComparisonReentry();
}
#if AS_ITERATOR_DEBUGGING
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.UniqueAndRemoveRejectSortingAndIterationBeforeNoOpReturns", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.UniqueAndRemoveRejectSortingAndIterationBeforeNoOpReturns();
}
#endif
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ValidIndexQueriesPreserveSignedBoundsConstArraysAndIteratorLifetimes", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ValidIndexQueriesPreserveSignedBoundsConstArraysAndIteratorLifetimes();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ConstObjectIndexCopyKeepsManagedElementAliveAfterArrayClear", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ConstObjectIndexCopyKeepsManagedElementAliveAfterArrayClear();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ConstObjectIndexRejectsRebindingReadonlyArraySlot", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ConstObjectIndexRejectsRebindingReadonlyArraySlot();
}
TEST_CASE("AngelscriptBind.Bindings.SourceArrayReferences.ConstObjectIndexCopiesNullWithoutRetainingAnotherElement", "[Bindings][SourceArrayReferences]")
{
	FBindFixture_SourceArrayReferenceTests_SourceArrayReferences_0 FixtureInstance;
	FixtureInstance.ConstObjectIndexCopiesNullWithoutRetainingAnotherElement();
}

#endif
