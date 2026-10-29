#include "CQTest.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_property.h"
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
        FString Call(const char* Name)
        {
            asCScriptFunction* Function = nullptr;
            for (auto* Candidate : Definitions->GetFunctions()) if (Candidate && Candidate->name == Name) Function = Candidate;
            asIScriptContext* Context = Engine.Ptr->CreateContext();
            const int Prepared = Function ? Context->Prepare(Function) : -999;
            const int Executed = Prepared >= 0 ? Context->Execute() : -999;
            Error = Executed == asEXECUTION_FINISHED ? FString() : FString::Printf(TEXT("%s prepare=%d execution=%d: %s"), UTF8_TO_TCHAR(Name), Prepared, Executed,
                Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("no exception"));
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
};
#endif
