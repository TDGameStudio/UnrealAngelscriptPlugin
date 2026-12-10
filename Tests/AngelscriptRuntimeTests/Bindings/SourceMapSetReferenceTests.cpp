#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include "as_vm_object.h"
#include "Misc/ScopeExit.h"
#include "Misc/Guid.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FSourceMapSetReferenceFixture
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
        ~FSourceMapSetReferenceFixture() { Shutdown(); if (Snapshot) Snapshot->Release(); }
        void Shutdown() { if (Engine.Ptr) { Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr; } }
        bool Start(const FString& Source,bool TagSourceValues=false)
        {
            for (const FName Name : {FName(TEXT("TArray.Declaration")), FName(TEXT("TArray.MethodSurface")), FName(TEXT("TMap.Declaration")), FName(TEXT("TMap.MethodSurface")), FName(TEXT("TSet.Declaration")), FName(TEXT("TSet.MethodSurface"))})
            {
                bool Found = false;
                for (const FAngelscriptBindRecord& Record : FAngelscriptBind::GetRegisteredCollection().GetRecords())
                    if (Record.BindName == Name) { if (!Collection.Append(Record, Error)) return false; Found = true; break; }
                if (!Found) { Error = TEXT("Missing production container binding"); return false; }
            }
            if (!Collection.Finalize(Error) || !Collection.ExecuteToHost(Error)) return false;
            Host = Collection.RetainHostGraph();
            auto Types = ConstCastSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext>(Host->GetIdentityContext());
            Input = MakeUnique<FSourceExecutionInput>(Source, Types, Host.Get());
            // Production Host graphs share their process identity registry.
            // Independent test programs must not reuse one source module scope.
            Input->Options.StableScope=TEXT("source-map-set-")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
            Input->Options.TagSourceValueStorage=TagSourceValues;
            Builder = MakeUnique<asCBuilder>(Input->Sources, Input->Options);
            if (!Builder->RunThrough()) { Error = DescribeBuilderFailure(*Builder); return false; }
            Definitions = Builder->GetDefinitions(); auto Emitted = EmitFromSession(*Builder);
            if (!Emitted.Image) { Error = TEXT("No emitted image"); return false; }
            if (Engine.Ptr->InjectDefinitions(*Host) != asERegistrationResult::Succeeded
                || RegisterCompiledDefinitions(*Engine.Ptr, *Builder) != asERegistrationResult::Succeeded)
            { Error = TEXT("Could not register source container definitions"); return false; }
            if (asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
            { Error = TEXT("Could not link source container image"); return false; }
            auto* Global = Engine.Ptr->FindGlobalProperty("", "Destroyed");
            if (!Global) { Error = TEXT("Missing destructor counter"); return false; }
            void* Storage = nullptr; CountLease = Engine.Ptr->AcquireBoundGlobalStorage(Global->GetStableKey(), Storage);
            Count = static_cast<int32*>(Storage);
            return Count && Engine.Ptr->InitializeScriptGlobals(Error) == asSUCCESS;
        }
        FString Call(const char* Name,int32* ReturnValue=nullptr)
        {
            asCScriptFunction* Function = nullptr;
            for (auto* Candidate : Definitions->GetFunctions()) if (Candidate && Candidate->name == Name) Function = Candidate;
            asIScriptContext* Context = Engine.Ptr->CreateContext();
            const int Prepared = Function ? Context->Prepare(Function) : -999;
            const int Executed = Prepared >= 0 ? Context->Execute() : -999;
            Error = Executed == asEXECUTION_FINISHED ? FString() : FString::Printf(TEXT("%s prepare=%d execution=%d: %s"), UTF8_TO_TCHAR(Name), Prepared, Executed,
                Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("no exception"));
            if(Executed==asEXECUTION_FINISHED && ReturnValue) *ReturnValue=static_cast<int32>(Context->GetReturnDWord());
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
    FString ContainerCycleSource(bool IsSet)
    {
        FString Source = TEXT("int Destroyed; class Node { TMap<int, Node@> Links; ~Node() { Destroyed += 1; } } Node@ Root; ")
            TEXT("void Build() { Root = Node(); Root.Links.Add(7, Root); } void Clear() { Root = nullptr; }");
        if (IsSet)
        {
            Source.ReplaceInline(TEXT("TMap<int, Node@> Links;"), TEXT("TSet<Node@> Links;"));
            Source.ReplaceInline(TEXT("Root.Links.Add(7, Root);"), TEXT("Root.Links.Add(Root);"));
        }
        return Source;
    }
}
struct FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void MapCycleRetainsItsRootAndCollectsAfterClear()
    {
        FSourceMapSetReferenceFixture Fixture; const bool Started = Fixture.Start(ContainerCycleSource(false));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void MapCycleReleasesAfterShutdownAndFinalExternalReference()
    {
        FSourceMapSetReferenceFixture Fixture; const bool Started = Fixture.Start(ContainerCycleSource(false));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        void* Pinned = Fixture.PinRoot(); ON_SCOPE_EXIT { if (Pinned) asVmRelease(Pinned); };
        ASSERT_THAT(IsTrue(Pinned != nullptr));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        asVmRelease(Pinned); Pinned = nullptr; ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void FailedConstructorReleasesItsMapElements()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(
            "int Destroyed; int Zero() { return 0; } class Leaf { ~Leaf() { Destroyed += 1; } } "
            "class Owner { TMap<int, Leaf@> Children; Owner() { Children.Add(7, Leaf()); int Fail = 1 / Zero(); } ~Owner() { Destroyed += 100; } } "
            "void Build() { Owner(); }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsFalse(Fixture.Call("Build").IsEmpty()));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }

    void FindOrAddFailedValueConstructorReleasesMembersWithoutPublishingOrCallingWholeDestructor()
    {
        for(const bool Tagged:{false,true})
        {
            FSourceMapSetReferenceFixture Fixture;
            const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
bool ShouldFail=true;
int Zero() { return 0; }
class Leaf { ~Leaf() { Destroyed+=1; } }
struct Payload
{
    TMap<int,Leaf@> Children;
    Payload()
    {
        Children.Add(7,Leaf());
        if(ShouldFail) { int Failure=1/Zero(); }
    }
    ~Payload() { Destroyed+=100; }
}
TMap<int,Payload> Values;
void Build() { Values.FindOrAdd(7); }
int Count() { return Values.Num(); }
void AllowConstruction() { ShouldFail=false; }
void Clear() { Values.Reset(); }
)AS"),Tagged);
            ASSERT_THAT(IsTrue(Started,*Fixture.Error));
            auto* Payload=Fixture.Definitions->FindType("Payload"); ASSERT_THAT(IsNotNull(Payload));
            const int32 TypeReferencesBefore=Payload->AddRef(); Payload->Release();
            ASSERT_THAT(IsFalse(Fixture.Call("Build").IsEmpty()));
            ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("Divide by zero")),*Fixture.Error));
            int32 Count=-1;
            ASSERT_THAT(IsTrue(Fixture.Call("Count",&Count).IsEmpty(),*Fixture.Error));
            ASSERT_THAT(AreEqual(0,Count));
            const int32 TypeReferencesAfter=Payload->AddRef(); Payload->Release();
            ASSERT_THAT(AreEqual(TypeReferencesBefore,TypeReferencesAfter));
            Fixture.Collect();
            ASSERT_THAT(AreEqual(1,*Fixture.Count));
            ASSERT_THAT(IsTrue(Fixture.Call("AllowConstruction").IsEmpty(),*Fixture.Error));
            ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(),*Fixture.Error));
            ASSERT_THAT(IsTrue(Fixture.Call("Count",&Count).IsEmpty(),*Fixture.Error));
            ASSERT_THAT(AreEqual(1,Count));
            // Insertion copies a fully constructed temporary; its destructor
            // runs once, while the failed constructor never becomes complete.
            ASSERT_THAT(AreEqual(101,*Fixture.Count));
            ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(),*Fixture.Error));
            Fixture.Collect();
            ASSERT_THAT(AreEqual(202,*Fixture.Count));
            Fixture.Shutdown();
            ASSERT_THAT(AreEqual(202,*Fixture.Count));
        }
    }

    void FindOrAddFailureReleasesOnlyCompletedMembersAndRetainsExternalRoots()
    {
        for(const bool Tagged:{false,true})
        {
            FSourceMapSetReferenceFixture Fixture;
            const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
int ConstructorCount;
int Zero() { return 0; }
class Leaf { ~Leaf() { Destroyed+=1; } }
Leaf@ Root;
struct Part
{
    TMap<int,Leaf@> Children;
    Part()
    {
        ConstructorCount+=1;
        Children.Add(7,Root);
        if(ConstructorCount==2) { int Failure=1/Zero(); }
    }
    ~Part() { Destroyed+=10; }
}
struct Payload
{
    Part First;
    Part Failing;
    Part Unconstructed;
    ~Payload() { Destroyed+=1000; }
}
TMap<int,Payload> Values;
void CreateRoot() { Root=Leaf(); }
void Build() { Values.FindOrAdd(7); }
int Count() { return Values.Num(); }
int Constructors() { return ConstructorCount; }
void ClearRoot() { Root=nullptr; }
)AS"),Tagged);
            ASSERT_THAT(IsTrue(Started,*Fixture.Error));
            ASSERT_THAT(IsTrue(Fixture.Call("CreateRoot").IsEmpty(),*Fixture.Error));
            void* Root=Fixture.PinRoot(); ON_SCOPE_EXIT { if(Root) asVmRelease(Root); };
            ASSERT_THAT(IsNotNull(Root));
            const int32 RootReferencesBefore=asVmGetRefCount(Root);
            ASSERT_THAT(IsTrue(RootReferencesBefore>=2));
            ASSERT_THAT(IsFalse(Fixture.Call("Build").IsEmpty()));
            ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("Divide by zero")),*Fixture.Error));
            int32 Count=-1;
            ASSERT_THAT(IsTrue(Fixture.Call("Count",&Count).IsEmpty(),*Fixture.Error));
            ASSERT_THAT(AreEqual(0,Count));
            ASSERT_THAT(IsTrue(Fixture.Call("Constructors",&Count).IsEmpty(),*Fixture.Error));
            ASSERT_THAT(AreEqual(2,Count));
            // The failure must balance member holds without consuming the
            // external root; compare the real baseline including any GC hold.
            ASSERT_THAT(AreEqual(RootReferencesBefore,asVmGetRefCount(Root)));
            Fixture.Collect(); ASSERT_THAT(AreEqual(10,*Fixture.Count));
            ASSERT_THAT(IsTrue(Fixture.Call("ClearRoot").IsEmpty(),*Fixture.Error));
            Fixture.Collect(); ASSERT_THAT(AreEqual(10,*Fixture.Count));
            asVmRelease(Root); Root=nullptr;
            Fixture.Collect(); ASSERT_THAT(AreEqual(11,*Fixture.Count));
            Fixture.Shutdown(); ASSERT_THAT(AreEqual(11,*Fixture.Count));
        }
    }

    void OwnedFactoryResultsReleaseAtExpressionAndExceptionBoundaries()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
int Zero() { return 0; }
class Leaf
{
    int Value=7;
    int Read() { return Destroyed*100+Value; }
    ~Leaf() { Destroyed+=1; }
}
Leaf@ Make() { return Leaf(); }
int Use() { return Make().Read(); }
void Drop() { Make(); }
void DropAndThrow() { Leaf@ Held=Make(); int Failure=1/Zero(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        int32 Value=-1;
        ASSERT_THAT(IsTrue(Fixture.Call("Use",&Value).IsEmpty(),*Fixture.Error));
        ASSERT_THAT(AreEqual(7,Value));
        ASSERT_THAT(AreEqual(1,*Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Drop").IsEmpty(),*Fixture.Error));
        ASSERT_THAT(AreEqual(2,*Fixture.Count));
        ASSERT_THAT(IsFalse(Fixture.Call("DropAndThrow").IsEmpty()));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("Divide by zero")),*Fixture.Error));
        ASSERT_THAT(AreEqual(3,*Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(3,*Fixture.Count));
    }

    void SetAppendOwnsArrayAndSetElementsAndPreservesIndependentSources()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
class Leaf { int Id; Leaf(int Value) { Id=Value; } ~Leaf() { Destroyed+=1; } }
TSet<Leaf@> Values; TSet<Leaf@> Other; TArray<Leaf@> Input; Leaf@ Shared;
void Build()
{
    Shared=Leaf(7); Input.Add(Shared); Input.Add(Shared); Input.Add(nullptr);
    Other.Add(Shared); Other.Add(Leaf(9)); Values.Append(Input); Values.Append(Other); Values.Append(Values);
    Input.Reset(); Other.Reset();
}
int Read()
{
    int Sum=0; const TSet<Leaf@>& ReadOnly=Values; auto It=ReadOnly.Iterator();
    while(It.CanProceed) { const Leaf@ Value=It.Proceed(); if(Value!=nullptr) Sum+=Value.Id; }
    return Values.Num()*100+Sum;
}
void ClearValues() { Values.Reset(); }
void ClearShared() { Shared=nullptr; }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(),*Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        int32 Value=-1; ASSERT_THAT(IsTrue(Fixture.Call("Read",&Value).IsEmpty(),*Fixture.Error));
        ASSERT_THAT(AreEqual(316,Value));
        ASSERT_THAT(IsTrue(Fixture.Call("ClearValues").IsEmpty(),*Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1,*Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("ClearShared").IsEmpty(),*Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(2,*Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2,*Fixture.Count));
    }
    void SetIteratorCopiesGuardMutationReportBoundsAndRejectRetiredOwners()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TSet<int> Values;
void Build() { Values.Add(7); Values.Add(9); }
void AddWhileIterating() { auto It=Values.Iterator(); auto Copy=It; Values.Add(11); }
void RemoveWhileIterating() { auto It=Values.Iterator(); Values.Remove(99); }
void ResetWhileIterating() { auto It=Values.Iterator(); Values.Reset(); }
void EmptyWhileIterating() { auto It=Values.Iterator(); Values.Empty(); }
void AssignWhileIterating() { auto It=Values.Iterator(); TSet<int> Other; Values=Other; }
void AppendSetWhileIterating() { auto It=Values.Iterator(); TSet<int> Other; Other.Add(11); Values.Append(Other); }
void AppendArrayWhileIterating() { auto It=Values.Iterator(); TArray<int> Other; Other.Add(11); Values.Append(Other); }
int Read() { int Sum=0; auto It=Values.Iterator(); while(It.CanProceed) Sum+=It.Proceed(); return Values.Num()*100+Sum; }
void Recover() { Values.Add(11); Values.Remove(11); }
void EmptyProceed() { TSet<int> Empty; auto It=Empty.Iterator(); It.Proceed(); }
void ExhaustedProceed() { auto It=Values.Iterator(); while(It.CanProceed) It.Proceed(); It.Proceed(); }
TSetIterator<int> MakeDead() { TSet<int> Local; Local.Add(3); return Local.Iterator(); }
void UseDead() { auto It=MakeDead(); It.Proceed(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(),*Fixture.Error));
        for(const char* Function:{"AddWhileIterating","RemoveWhileIterating","ResetWhileIterating","EmptyWhileIterating","AssignWhileIterating","AppendSetWhileIterating","AppendArrayWhileIterating"})
        {
            const FString Error=Fixture.Call(Function); ASSERT_THAT(IsTrue(Error.Contains(TEXT("while iterating")),*Error));
            int32 Value=-1; ASSERT_THAT(IsTrue(Fixture.Call("Read",&Value).IsEmpty(),*Fixture.Error)); ASSERT_THAT(AreEqual(216,Value));
            ASSERT_THAT(IsTrue(Fixture.Call("Recover").IsEmpty(),*Fixture.Error));
        }
        for(const char* Function:{"EmptyProceed","ExhaustedProceed"})
        {
            const FString Error=Fixture.Call(Function); ASSERT_THAT(IsTrue(Error.Contains(TEXT("Iterator out of bounds.")),*Error));
            ASSERT_THAT(IsTrue(Fixture.Call("Recover").IsEmpty(),*Fixture.Error));
        }
        const FString Invalidated=Fixture.Call("UseDead"); ASSERT_THAT(IsTrue(Invalidated.Contains(TEXT("invalidated")),*Invalidated));
        ASSERT_THAT(IsTrue(Fixture.Call("Recover").IsEmpty(),*Fixture.Error));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
    }
    void SetCycleRetainsItsRootAndCollectsAfterClear()
    {
        FSourceMapSetReferenceFixture Fixture; const bool Started = Fixture.Start(ContainerCycleSource(true));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void SetCycleReleasesAfterShutdownAndFinalExternalReference()
    {
        FSourceMapSetReferenceFixture Fixture; const bool Started = Fixture.Start(ContainerCycleSource(true));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        void* Pinned = Fixture.PinRoot(); ON_SCOPE_EXIT { if (Pinned) asVmRelease(Pinned); };
        ASSERT_THAT(IsTrue(Pinned != nullptr));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        asVmRelease(Pinned); Pinned = nullptr; ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void FailedConstructorReleasesItsSetElements()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(
            "int Destroyed; int Zero() { return 0; } class Leaf { ~Leaf() { Destroyed += 1; } } "
            "class Owner { TSet<Leaf@> Children; Owner() { Children.Add(Leaf()); int Fail = 1 / Zero(); } ~Owner() { Destroyed += 100; } } "
            "void Build() { Owner(); }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsFalse(Fixture.Call("Build").IsEmpty()));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void MapKeyReferencesParticipateInCycleCollection()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(
            "int Destroyed; class Node { TMap<Node@, int> Keys; ~Node() { Destroyed += 1; } } Node@ Root; "
            "void Build() { Root = Node(); Root.Keys.Add(Root, 7); } void Clear() { Root = nullptr; }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void MapNestedArrayValuesParticipateInCycleCollection()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started = Fixture.Start(TEXT(
            "int Destroyed; class Node { TMap<int, TArray<Node@>> Rows; ~Node() { Destroyed += 1; } } Node@ Root; "
            "void Build() { Root = Node(); TArray<Node@> Row; Row.Add(Root); Root.Rows.Add(7, Row); } void Clear() { Root = nullptr; }"));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(), *Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    void MapFindAndValueExportsRetainNullsAliasesAndOwnedHandleResults()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; bool FoundKey;
class Leaf { int Id; Leaf(int Value) { Id=Value; } ~Leaf() { Destroyed+=1; } }
TMap<int,Leaf@> Values; TArray<Leaf@> Exported; Leaf@ Found;
void Build()
{
    Leaf@ Shared=Leaf(7); Values.Add(1,Shared); Values.Add(2,Shared);
    Values.Add(3,nullptr); Values.Add(4,Leaf(9));
    Values.GetValues(Exported); FoundKey=Values.Find(1,Found); Values.Reset();
}
int Read()
{
    int Sum=0; for(int i=0;i<Exported.Num();i++) if(Exported[i]!=nullptr) Sum+=Exported[i].Id;
    return (FoundKey?10000:0)+Exported.Num()*1000+Found.Id*100+Sum;
}
void ClearExports() { Exported.Reset(); }
void ClearFound() { Found=nullptr; }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(),*Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        int32 Value=-1; const FString ReadError=Fixture.Call("Read",&Value);
        ASSERT_THAT(IsTrue(ReadError.IsEmpty(),*ReadError)); ASSERT_THAT(AreEqual(14723,Value));
        ASSERT_THAT(IsTrue(Fixture.Call("ClearExports").IsEmpty(),*Fixture.Error)); Fixture.Collect(); ASSERT_THAT(AreEqual(1,*Fixture.Count));
        ASSERT_THAT(IsTrue(Fixture.Call("ClearFound").IsEmpty(),*Fixture.Error)); Fixture.Collect(); ASSERT_THAT(AreEqual(2,*Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2,*Fixture.Count));
    }

    void MapKeyExportsOwnSourceHandlesAfterTheirMapIsCleared()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
class Leaf { int Id; Leaf(int Value) { Id=Value; } ~Leaf() { Destroyed+=1; } }
TMap<Leaf@,int> Values; TArray<Leaf@> Keys;
void Build() { Values.Add(Leaf(5),11); Values.Add(Leaf(8),12); Values.GetKeys(Keys); Values.Reset(); }
int Read() { int Sum=0; for(int i=0;i<Keys.Num();i++) Sum+=Keys[i].Id; return Keys.Num()*100+Sum; }
void Clear() { Keys.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(),*Fixture.Error));
        Fixture.Collect(); ASSERT_THAT(AreEqual(0,*Fixture.Count));
        int32 Value=-1; const FString ReadError=Fixture.Call("Read",&Value);
        ASSERT_THAT(IsTrue(ReadError.IsEmpty(),*ReadError)); ASSERT_THAT(AreEqual(213,Value));
        ASSERT_THAT(IsTrue(Fixture.Call("Clear").IsEmpty(),*Fixture.Error)); Fixture.Collect(); ASSERT_THAT(AreEqual(2,*Fixture.Count));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(2,*Fixture.Count));
    }

    void MapIteratorCopiesBlockStructuralChangesAndUnwindTheirHolds()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TMap<int,int> Map;
void Build() { Map.Add(1,10); Map.Add(2,20); }
void AddWhileIterating() { auto It=Map.Iterator(); auto Copy=It; Map.Add(3,30); }
void RemoveWhileIterating() { auto It=Map.Iterator(); Map.Remove(99); }
void ResetWhileIterating() { auto It=Map.Iterator(); Map.Reset(); }
void EmptyWhileIterating() { auto It=Map.Iterator(); Map.Empty(); }
void AssignWhileIterating() { auto It=Map.Iterator(); TMap<int,int> Other; Map=Other; }
int Read() { return Map.Num()*100+Map[1]+Map[2]; }
void RecoverAfterStructuralChange() { Map.Add(3,30); Map.Remove(3); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        for(const char* Name : {"AddWhileIterating","RemoveWhileIterating","ResetWhileIterating","EmptyWhileIterating","AssignWhileIterating"})
        {
            const FString Error=Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.Contains(TEXT("while iterating")),*Error));
            int32 Value=-1; const FString Read=Fixture.Call("Read",&Value); ASSERT_THAT(IsTrue(Read.IsEmpty(),*Read)); ASSERT_THAT(AreEqual(230,Value));
            const FString Recovered=Fixture.Call("RecoverAfterStructuralChange"); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered));
        }
    }

    void MapIteratorsReportBoundsBeforeProceedAndAfterExhaustion()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed; TMap<int,int> Map;
void BeforeKey() { auto It=Map.Iterator(); It.GetKey(); }
void BeforeValue() { auto It=Map.Iterator(); It.GetValue(); }
void BeforeSetValue() { auto It=Map.Iterator(); It.SetValue(19); }
void BeforeRemoveCurrent() { auto It=Map.Iterator(); It.RemoveCurrent(); }
void EmptyProceed() { TMap<int,int> Empty; auto It=Empty.Iterator(); It.Proceed(); }
void Build() { Map.Add(7,9); }
void Exhaust() { auto It=Map.Iterator(); It.Proceed(); It.Proceed(); }
int RecoverAfterBounds() { Map.Reset(); Map.Add(7,9); return Map.Num(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Built=Fixture.Call("Build"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        for(const char* Name : {"BeforeKey","BeforeValue","BeforeSetValue","BeforeRemoveCurrent","EmptyProceed","Exhaust"})
        { const FString Error=Fixture.Call(Name); ASSERT_THAT(IsTrue(Error.Contains(TEXT("Iterator out of bounds.")),*Error)); int32 Count=-1; const FString Recovery=Fixture.Call("RecoverAfterBounds",&Count); ASSERT_THAT(IsTrue(Recovery.IsEmpty(),*Recovery)); ASSERT_THAT(AreEqual(1,Count)); }
    }

    void MapIteratorsDetectRetiredLocalOwners()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
TMapIterator<int,int> MakeDead() { TMap<int,int> Local; Local.Add(1,2); return Local.Iterator(); }
void UseDead() { auto It=MakeDead(); It.Proceed(); }
int RecoverAfterRetiredOwner() { TMap<int,int> Local; Local.Add(3,4); auto It=Local.Iterator(); It.Proceed(); return It.GetKey()*10+It.GetValue(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); const FString Error=Fixture.Call("UseDead"); ASSERT_THAT(IsTrue(Error.Contains(TEXT("invalidated")),*Error));
        int32 Value=-1; const FString Recovered=Fixture.Call("RecoverAfterRetiredOwner",&Value); ASSERT_THAT(IsTrue(Recovered.IsEmpty(),*Recovered)); ASSERT_THAT(AreEqual(34,Value));
    }

    void MapIteratorRemovalKeepsTraversalAndInvalidatesCopies()
    {
        FSourceMapSetReferenceFixture Fixture;
        const bool Started=Fixture.Start(TEXT(R"AS(
int Destroyed;
class IterationLeaf { int Id; IterationLeaf(int Value) { Id=Value; } ~IterationLeaf() { Destroyed+=1; } }
TMap<int,IterationLeaf@> Map;
void BuildRemovalMap() { Map.Add(1,IterationLeaf(10)); Map.Add(2,IterationLeaf(20)); Map.Add(3,IterationLeaf(30)); }
int RemoveThroughIterator()
{
    auto It=Map.Iterator(); int Sum=0;
    while(It.CanProceed) { It.Proceed(); Sum+=It.GetKey()*100+It.GetValue().Id; It.SetValue(It.GetValue()); It.RemoveCurrent(); }
    return Map.Num()*10000+Sum;
}
void ReadRetiredIteratorCopy() { auto It=Map.Iterator(); auto Copy=It; It.Proceed(); Copy.Proceed(); It.RemoveCurrent(); Copy.GetValue(); }
int RemainingAfterIteratorRemoval() { return Map.Num(); }
void ClearRemovalMap() { Map.Reset(); }
)AS"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const FString Built=Fixture.Call("BuildRemovalMap"); ASSERT_THAT(IsTrue(Built.IsEmpty(),*Built));
        int32 Value=-1; const FString Removed=Fixture.Call("RemoveThroughIterator",&Value); ASSERT_THAT(IsTrue(Removed.IsEmpty(),*Removed)); ASSERT_THAT(AreEqual(660,Value));
        Fixture.Collect(); ASSERT_THAT(AreEqual(3,*Fixture.Count));
        const FString Rebuilt=Fixture.Call("BuildRemovalMap"); ASSERT_THAT(IsTrue(Rebuilt.IsEmpty(),*Rebuilt));
        const FString Invalidated=Fixture.Call("ReadRetiredIteratorCopy"); ASSERT_THAT(IsTrue(Invalidated.Contains(TEXT("invalidated")),*Invalidated));
        const FString Remaining=Fixture.Call("RemainingAfterIteratorRemoval",&Value); ASSERT_THAT(IsTrue(Remaining.IsEmpty(),*Remaining)); ASSERT_THAT(AreEqual(2,Value));
        Fixture.Collect(); ASSERT_THAT(AreEqual(4,*Fixture.Count));
        const FString Cleared=Fixture.Call("ClearRemovalMap"); ASSERT_THAT(IsTrue(Cleared.IsEmpty(),*Cleared));
        Fixture.Collect(); ASSERT_THAT(AreEqual(6,*Fixture.Count)); Fixture.Shutdown(); ASSERT_THAT(AreEqual(6,*Fixture.Count));
    }

};

TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapCycleRetainsItsRootAndCollectsAfterClear", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapCycleRetainsItsRootAndCollectsAfterClear();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapCycleReleasesAfterShutdownAndFinalExternalReference", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapCycleReleasesAfterShutdownAndFinalExternalReference();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.FailedConstructorReleasesItsMapElements", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.FailedConstructorReleasesItsMapElements();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.FindOrAddFailedValueConstructorReleasesMembersWithoutPublishingOrCallingWholeDestructor", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.FindOrAddFailedValueConstructorReleasesMembersWithoutPublishingOrCallingWholeDestructor();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.FindOrAddFailureReleasesOnlyCompletedMembersAndRetainsExternalRoots", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.FindOrAddFailureReleasesOnlyCompletedMembersAndRetainsExternalRoots();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.OwnedFactoryResultsReleaseAtExpressionAndExceptionBoundaries", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.OwnedFactoryResultsReleaseAtExpressionAndExceptionBoundaries();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.SetAppendOwnsArrayAndSetElementsAndPreservesIndependentSources", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.SetAppendOwnsArrayAndSetElementsAndPreservesIndependentSources();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.SetIteratorCopiesGuardMutationReportBoundsAndRejectRetiredOwners", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.SetIteratorCopiesGuardMutationReportBoundsAndRejectRetiredOwners();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.SetCycleRetainsItsRootAndCollectsAfterClear", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.SetCycleRetainsItsRootAndCollectsAfterClear();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.SetCycleReleasesAfterShutdownAndFinalExternalReference", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.SetCycleReleasesAfterShutdownAndFinalExternalReference();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.FailedConstructorReleasesItsSetElements", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.FailedConstructorReleasesItsSetElements();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapKeyReferencesParticipateInCycleCollection", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapKeyReferencesParticipateInCycleCollection();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapNestedArrayValuesParticipateInCycleCollection", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapNestedArrayValuesParticipateInCycleCollection();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapFindAndValueExportsRetainNullsAliasesAndOwnedHandleResults", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapFindAndValueExportsRetainNullsAliasesAndOwnedHandleResults();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapKeyExportsOwnSourceHandlesAfterTheirMapIsCleared", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapKeyExportsOwnSourceHandlesAfterTheirMapIsCleared();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapIteratorCopiesBlockStructuralChangesAndUnwindTheirHolds", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapIteratorCopiesBlockStructuralChangesAndUnwindTheirHolds();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapIteratorsReportBoundsBeforeProceedAndAfterExhaustion", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapIteratorsReportBoundsBeforeProceedAndAfterExhaustion();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapIteratorsDetectRetiredLocalOwners", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapIteratorsDetectRetiredLocalOwners();
}
TEST_CASE("AngelscriptBind.Bindings.SourceMapSetReferences.MapIteratorRemovalKeepsTraversalAndInvalidatesCopies", "[Bindings][SourceMapSetReferences]")
{
	FBindFixture_SourceMapSetReferenceTests_SourceMapSetReferences_0 FixtureInstance;
	FixtureInstance.MapIteratorRemovalKeepsTraversalAndInvalidatesCopies();
}

#endif
