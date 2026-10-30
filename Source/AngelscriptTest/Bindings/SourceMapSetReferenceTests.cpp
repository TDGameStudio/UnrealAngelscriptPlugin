#include "CQTest.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include "as_vm_object.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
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
        bool Start(const FString& Source)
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
TEST_CLASS_WITH_FLAGS(SourceMapSetReferences, "Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(MapCycleRetainsItsRootAndCollectsAfterClear)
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
    TEST_METHOD(MapCycleReleasesAfterShutdownAndFinalExternalReference)
    {
        FSourceMapSetReferenceFixture Fixture; const bool Started = Fixture.Start(ContainerCycleSource(false));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        void* Pinned = Fixture.PinRoot(); ON_SCOPE_EXIT { if (Pinned) asVmRelease(Pinned); };
        ASSERT_THAT(IsTrue(Pinned != nullptr));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        asVmRelease(Pinned); Pinned = nullptr; ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(FailedConstructorReleasesItsMapElements)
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
    TEST_METHOD(SetCycleRetainsItsRootAndCollectsAfterClear)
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
    TEST_METHOD(SetCycleReleasesAfterShutdownAndFinalExternalReference)
    {
        FSourceMapSetReferenceFixture Fixture; const bool Started = Fixture.Start(ContainerCycleSource(true));
        ASSERT_THAT(IsTrue(Started, *Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Call("Build").IsEmpty(), *Fixture.Error));
        void* Pinned = Fixture.PinRoot(); ON_SCOPE_EXIT { if (Pinned) asVmRelease(Pinned); };
        ASSERT_THAT(IsTrue(Pinned != nullptr));
        Fixture.Shutdown(); ASSERT_THAT(AreEqual(0, *Fixture.Count));
        asVmRelease(Pinned); Pinned = nullptr; ASSERT_THAT(AreEqual(1, *Fixture.Count));
    }
    TEST_METHOD(FailedConstructorReleasesItsSetElements)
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
    TEST_METHOD(MapKeyReferencesParticipateInCycleCollection)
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
    TEST_METHOD(MapNestedArrayValuesParticipateInCycleCollection)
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
    TEST_METHOD(MapFindAndValueExportsRetainNullsAliasesAndOwnedHandleResults)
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

    TEST_METHOD(MapKeyExportsOwnSourceHandlesAfterTheirMapIsCleared)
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

};
#endif
