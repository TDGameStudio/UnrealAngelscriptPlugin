#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/Package.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectIterator.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FWorldContextSource
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/world-context") / Id);
        bool Write(bool WithStatic = false) const
        {
            FString Code = TEXT(
                "class ARuntimeContextActor : AActor {\n"
                " UPROPERTY() UWorld Before; UPROPERTY() UWorld After;\n"
                " UPROPERTY() UObject BeforeContext; UPROPERTY() UObject AfterContext;\n"
                " UPROPERTY() UWorld BeginWorld; UPROPERTY() UWorld TickWorld; UPROPERTY() UWorld EndWorld;\n"
                " UFUNCTION() UClass ReadClassArgument(const TSubclassOf<AActor>& Class) { return Class.Get(); }\n"
                " UFUNCTION() UClass ReadClassArgumentAfterContext(const TSubclassOf<AActor>& Class) { BeforeContext = __WorldContext(); return Class.Get(); }\n"
                " UFUNCTION() AActor SpawnDirect(const TSubclassOf<AActor>& Class) { return SpawnActor(Class); }\n"
                " UFUNCTION() UWorld ReadWorld() { return GetCurrentWorld(); }\n"
                " UFUNCTION() UWorld ReadGeneric(int Left, int Right) { return GetCurrentWorld(); }\n"
                " UFUNCTION() void DestroyPeer(AActor Peer) { Before = GetCurrentWorld(); Peer.DestroyActor(); After = GetCurrentWorld(); }\n"
                " UFUNCTION() AActor SpawnPeer(const TSubclassOf<AActor>& Class) { BeforeContext = __WorldContext(); AActor Result = SpawnActor(Class); AfterContext = __WorldContext(); return Result; }\n"
                " UFUNCTION(BlueprintOverride) void BeginPlay() { BeginWorld = GetCurrentWorld(); }\n"
                " UFUNCTION(BlueprintOverride) void Tick(float DeltaSeconds) { TickWorld = GetCurrentWorld(); }\n"
                " UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason) { EndWorld = GetCurrentWorld(); }\n"
                "}\n");
            if (WithStatic) Code += TEXT(
                "UFUNCTION(BlueprintCallable, meta = (WorldContext = \"ContextObject\"))\n"
                "UWorld ReadExplicitWorld(AActor ContextObject, int Value) { return GetCurrentWorld(); }\n");
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Code, *(Root / TEXT("WorldContext.as")));
        }
        FAngelscriptRuntimeStartupRequest Request() const
        {
            FAngelscriptRuntimeStartupRequest Result{true, true};
            Result.SourceRoots.Add(Root); Result.ScriptPackageName = TEXT("/Script/AngelscriptWorldContext_") + Id;
            return Result;
        }
    };

    struct FContextWorld
    {
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World = nullptr;
        bool Create()
        {
            if (!GEngine) return false;
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASContext_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
            World = Instance->GetWorld(); if (!World) return false;
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if (!World->SetGameMode(URL)) return false;
            World->InitializeActorsForPlay(URL); return World->AreActorsInitialized();
        }
        AActor* Spawn(UClass* Class) const { return Class ? World->SpawnActor<AActor>(Class, FTransform::Identity) : nullptr; }
        void Tick() const { ++GFrameCounter; World->Tick(LEVELTICK_All, 0.02f); }
        ~FContextWorld()
        {
            if (!World) return;
            if (World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if (!World->bIsTearingDown) World->BeginTearingDown();
            AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance); GEngine->ShutdownWorldNetDriver(World);
            World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    UObject* ReadContextProperty(UObject* Object, const TCHAR* Name)
    {
        auto* Property = Object ? FindFProperty<FObjectProperty>(Object->GetClass(), Name) : nullptr;
        return Property ? Property->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }
    UASFunction* FindStaticWorldFunction(const FWorldContextSource& Source)
    {
        const FString Package = Source.Request().ScriptPackageName;
        for (UASClass* Class : TObjectRange<UASClass>())
            if (Class->GetOutermost()->GetName() == Package)
                if (auto* Function = Cast<UASFunction>(Class->FindFunctionByName(TEXT("ReadExplicitWorld")))) return Function;
        return nullptr;
    }
    UWorld* CallReadWorld(AActor* Actor, bool Generic = false)
    {
        UFunction* Function = Actor->FindFunction(Generic ? TEXT("ReadGeneric") : TEXT("ReadWorld"));
        if (!Function) return nullptr;
        FStructOnScope Parameters(Function);
        Actor->ProcessEvent(Function, Parameters.GetStructMemory());
        auto* Return = CastField<FObjectProperty>(Function->GetReturnProperty());
        return Return ? Cast<UWorld>(Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory())) : nullptr;
    }
}

struct FBindFixture_RuntimeWorldContextTests_WorldContext_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using WorldContext = FBindFixture_RuntimeWorldContextTests_WorldContext_0;

    void CheckNestedEndPlay(bool SeparateRuntimes)
    {
        FWorldContextSource FirstSource, SecondSource;
        ASSERT_THAT(IsTrue(FirstSource.Write())); ASSERT_THAT(IsTrue(SecondSource.Write()));
        FAngelscriptRuntime FirstRuntime, SecondRuntime;
        FirstRuntime.Start(FirstSource.Request()); ASSERT_THAT(IsTrue(FirstRuntime.IsReady(), *FirstRuntime.GetDiagnostic()));
        if (SeparateRuntimes) { SecondRuntime.Start(SecondSource.Request()); ASSERT_THAT(IsTrue(SecondRuntime.IsReady(), *SecondRuntime.GetDiagnostic())); }
        FContextWorld First, Second; ASSERT_THAT(IsTrue(First.Create())); ASSERT_THAT(IsTrue(Second.Create()));
        AActor* Caller = First.Spawn(FirstRuntime.FindScriptClass(TEXT("ARuntimeContextActor")));
        AActor* Peer = Second.Spawn((SeparateRuntimes ? SecondRuntime : FirstRuntime).FindScriptClass(TEXT("ARuntimeContextActor")));
        ASSERT_THAT(IsNotNull(Caller)); ASSERT_THAT(IsNotNull(Peer));
        First.World->BeginPlay(); Second.World->BeginPlay();
        UFunction* Function = Caller->FindFunction(TEXT("DestroyPeer")); ASSERT_THAT(IsNotNull(Function));
        struct { AActor* Peer; } Parameters{Peer};
        Caller->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(IsTrue(Peer->IsActorBeingDestroyed()));
        ASSERT_THAT(IsTrue(ReadContextProperty(Caller, TEXT("Before")) == First.World));
        ASSERT_THAT(IsTrue(ReadContextProperty(Peer, TEXT("EndWorld")) == Second.World));
        ASSERT_THAT(IsTrue(ReadContextProperty(Caller, TEXT("After")) == First.World));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::GetAmbientWorldContext()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetByScriptEngine(FirstRuntime.GetScriptEngine())->GetCurrentWorldContextObject()));
        if (SeparateRuntimes) ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetByScriptEngine(SecondRuntime.GetScriptEngine())->GetCurrentWorldContextObject()));
    }

    void DirectAndGenericCallsUseEachReceiversWorld()
    {
        FWorldContextSource FirstSource, SecondSource;
        ASSERT_THAT(IsTrue(FirstSource.Write())); ASSERT_THAT(IsTrue(SecondSource.Write()));
        FAngelscriptRuntime FirstRuntime, SecondRuntime;
        FirstRuntime.Start(FirstSource.Request()); SecondRuntime.Start(SecondSource.Request());
        ASSERT_THAT(IsTrue(FirstRuntime.IsReady(), *FirstRuntime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(SecondRuntime.IsReady(), *SecondRuntime.GetDiagnostic()));
        FContextWorld First, Second; ASSERT_THAT(IsTrue(First.Create())); ASSERT_THAT(IsTrue(Second.Create()));
        AActor* A = First.Spawn(FirstRuntime.FindScriptClass(TEXT("ARuntimeContextActor")));
        AActor* B = Second.Spawn(SecondRuntime.FindScriptClass(TEXT("ARuntimeContextActor")));
        ASSERT_THAT(IsNotNull(A)); ASSERT_THAT(IsNotNull(B));
        for (bool Generic : {false, true})
        {
            ASSERT_THAT(IsTrue(CallReadWorld(A, Generic) == First.World));
            ASSERT_THAT(IsTrue(CallReadWorld(B, Generic) == Second.World));
            ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
            ASSERT_THAT(IsNull(FAngelscriptEngine::GetAmbientWorldContext()));
        }
    }

    void ActorCallbacksUseTheirWorldAndClearTheContext()
    {
        FWorldContextSource Source; ASSERT_THAT(IsTrue(Source.Write()));
        FAngelscriptRuntime Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        FContextWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.Spawn(Runtime.FindScriptClass(TEXT("ARuntimeContextActor"))); ASSERT_THAT(IsNotNull(Actor));
        Fixture.World->BeginPlay(); Fixture.Tick(); ASSERT_THAT(IsTrue(Actor->Destroy()));
        for (const TCHAR* Property : {TEXT("BeginWorld"), TEXT("TickWorld"), TEXT("EndWorld")})
            ASSERT_THAT(IsTrue(ReadContextProperty(Actor, Property) == Fixture.World));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::GetAmbientWorldContext()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine())->GetCurrentWorldContextObject()));
    }

    void NestedSameRuntimeEndPlayRestoresTheCallerWorld() { CheckNestedEndPlay(false); }
    void NestedCrossRuntimeEndPlayRestoresBothOwners() { CheckNestedEndPlay(true); }

    void ActorCanDestroyThroughTheNativeBinding()
    {
        FWorldContextSource Source; ASSERT_THAT(IsTrue(Source.Write()));
        FAngelscriptRuntime Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        FContextWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Caller = Fixture.Spawn(Runtime.FindScriptClass(TEXT("ARuntimeContextActor")));
        AActor* Peer = Fixture.World->SpawnActor<AActor>(); ASSERT_THAT(IsNotNull(Caller)); ASSERT_THAT(IsNotNull(Peer));
        UFunction* Function = Caller->FindFunction(TEXT("DestroyPeer")); ASSERT_THAT(IsNotNull(Function));
        struct { AActor* Peer; } Parameters{Peer}; Caller->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(IsTrue(Peer->IsActorBeingDestroyed()));
    }

    void ClassArgumentsPreserveRuntimeClassThroughProcessEvent()
    {
        FWorldContextSource Source, PeerSource; ASSERT_THAT(IsTrue(Source.Write())); ASSERT_THAT(IsTrue(PeerSource.Write()));
        FAngelscriptRuntime Runtime, PeerRuntime; Runtime.Start(Source.Request()); PeerRuntime.Start(PeerSource.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(PeerRuntime.IsReady(), *PeerRuntime.GetDiagnostic()));
        FContextWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Caller = Fixture.Spawn(Runtime.FindScriptClass(TEXT("ARuntimeContextActor"))); ASSERT_THAT(IsNotNull(Caller));
        UClass* PeerClass = PeerRuntime.FindScriptClass(TEXT("ARuntimeContextActor")); ASSERT_THAT(IsNotNull(PeerClass));
        for (const TCHAR* Name : {TEXT("ReadClassArgument"), TEXT("ReadClassArgumentAfterContext")})
        {
            UFunction* Function = Caller->FindFunction(Name); ASSERT_THAT(IsNotNull(Function));
            struct { TSubclassOf<AActor> Class; UClass* ReturnValue = nullptr; } Parameters{PeerClass};
            Caller->ProcessEvent(Function, &Parameters);
            ASSERT_THAT(IsTrue(Parameters.ReturnValue == PeerClass, Name));
        }
    }

    void NativeSpawnFromForeignRuntimeRestoresTheCallingScope()
    {
        FWorldContextSource Source, PeerSource; ASSERT_THAT(IsTrue(Source.Write())); ASSERT_THAT(IsTrue(PeerSource.Write()));
        FAngelscriptRuntime Runtime, PeerRuntime; Runtime.Start(Source.Request()); PeerRuntime.Start(PeerSource.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(PeerRuntime.IsReady(), *PeerRuntime.GetDiagnostic()));
        FContextWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Caller = Fixture.Spawn(Runtime.FindScriptClass(TEXT("ARuntimeContextActor"))); ASSERT_THAT(IsNotNull(Caller));
        UClass* PeerClass = PeerRuntime.FindScriptClass(TEXT("ARuntimeContextActor")); ASSERT_THAT(IsNotNull(PeerClass));
        auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); ASSERT_THAT(IsNotNull(Owner));
        {
            FAngelscriptEngineScope Scope(*Owner, Caller);
            AActor* Peer = Fixture.Spawn(PeerClass); ASSERT_THAT(IsNotNull(Peer));
            ASSERT_THAT(IsTrue(Peer->GetClass() == PeerClass)); ASSERT_THAT(IsTrue(Peer->GetWorld() == Fixture.World));
            ASSERT_THAT(IsTrue(FAngelscriptEngine::TryGetCurrentEngine() == Owner));
            ASSERT_THAT(IsTrue(FAngelscriptEngine::TryGetCurrentWorldContextObject() == Caller));
        }
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine())); ASSERT_THAT(IsNull(FAngelscriptEngine::GetAmbientWorldContext()));
    }

    void ScriptSpawnsForeignRuntimeClassWithoutAnIntermediateLocal()
    {
        FWorldContextSource Source, PeerSource; ASSERT_THAT(IsTrue(Source.Write())); ASSERT_THAT(IsTrue(PeerSource.Write()));
        FAngelscriptRuntime Runtime, PeerRuntime; Runtime.Start(Source.Request()); PeerRuntime.Start(PeerSource.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(PeerRuntime.IsReady(), *PeerRuntime.GetDiagnostic()));
        FContextWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Caller = Fixture.Spawn(Runtime.FindScriptClass(TEXT("ARuntimeContextActor"))); ASSERT_THAT(IsNotNull(Caller));
        UClass* PeerClass = PeerRuntime.FindScriptClass(TEXT("ARuntimeContextActor")); ASSERT_THAT(IsNotNull(PeerClass));
        UFunction* Function = Caller->FindFunction(TEXT("SpawnDirect")); ASSERT_THAT(IsNotNull(Function));
        struct { TSubclassOf<AActor> Class; AActor* ReturnValue = nullptr; } Parameters{PeerClass};
        Caller->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetClass() == PeerClass)); ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetWorld() == Fixture.World));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine())); ASSERT_THAT(IsNull(FAngelscriptEngine::GetAmbientWorldContext()));
    }

    void CrossRuntimeSpawnRestoresTheCallingObjectContext()
    {
        FWorldContextSource Source, PeerSource; ASSERT_THAT(IsTrue(Source.Write())); ASSERT_THAT(IsTrue(PeerSource.Write()));
        FAngelscriptRuntime Runtime, PeerRuntime;
        Runtime.Start(Source.Request()); PeerRuntime.Start(PeerSource.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(PeerRuntime.IsReady(), *PeerRuntime.GetDiagnostic()));
        FContextWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Caller = Fixture.Spawn(Runtime.FindScriptClass(TEXT("ARuntimeContextActor"))); ASSERT_THAT(IsNotNull(Caller));
        UClass* PeerClass = PeerRuntime.FindScriptClass(TEXT("ARuntimeContextActor")); ASSERT_THAT(IsNotNull(PeerClass));
        UFunction* Function = Caller->FindFunction(TEXT("SpawnPeer")); ASSERT_THAT(IsNotNull(Function));
        struct { TSubclassOf<AActor> Class; AActor* ReturnValue = nullptr; } Parameters{PeerClass};
        Caller->ProcessEvent(Function, &Parameters);
        ASSERT_THAT(IsNotNull(Parameters.ReturnValue));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetClass() == PeerClass));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue->GetWorld() == Fixture.World));
        ASSERT_THAT(IsTrue(ReadContextProperty(Caller, TEXT("BeforeContext")) == Caller));
        ASSERT_THAT(IsTrue(ReadContextProperty(Caller, TEXT("AfterContext")) == Caller));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine())->GetCurrentWorldContextObject()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetByScriptEngine(PeerRuntime.GetScriptEngine())->GetCurrentWorldContextObject()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
        ASSERT_THAT(IsNull(FAngelscriptEngine::GetAmbientWorldContext()));
    }

    void ForeignHostScopeIsRestoredAfterAReceiverCall()
    {
        FWorldContextSource Source, OtherSource; ASSERT_THAT(IsTrue(Source.Write())); ASSERT_THAT(IsTrue(OtherSource.Write()));
        FAngelscriptRuntime Runtime, Other;
        Runtime.Start(Source.Request()); Other.Start(OtherSource.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic())); ASSERT_THAT(IsTrue(Other.IsReady(), *Other.GetDiagnostic()));
        FContextWorld First, Second; ASSERT_THAT(IsTrue(First.Create())); ASSERT_THAT(IsTrue(Second.Create()));
        AActor* Actor = First.Spawn(Runtime.FindScriptClass(TEXT("ARuntimeContextActor"))); ASSERT_THAT(IsNotNull(Actor));
        auto* OtherOwner = FAngelscriptEngine::TryGetByScriptEngine(Other.GetScriptEngine()); ASSERT_THAT(IsNotNull(OtherOwner));
        {
            FAngelscriptEngineScope HostScope(*OtherOwner, Second.World);
            ASSERT_THAT(IsTrue(CallReadWorld(Actor, true) == First.World));
            ASSERT_THAT(IsTrue(FAngelscriptEngine::TryGetCurrentEngine() == OtherOwner));
            ASSERT_THAT(IsTrue(OtherOwner->GetCurrentWorldContextObject() == Second.World));
            ASSERT_THAT(IsTrue(FAngelscriptEngine::GetAmbientWorldContext() == Second.World));
        }
        ASSERT_THAT(IsNull(FAngelscriptEngine::GetAmbientWorldContext()));
    }

    void StoppingRuntimeRetiresPublishedStaticFunctionRoutes()
    {
        FWorldContextSource Source; ASSERT_THAT(IsTrue(Source.Write(true)));
        FAngelscriptRuntime Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UASFunction* Function = FindStaticWorldFunction(Source); ASSERT_THAT(IsNotNull(Function));
        auto* Class = CastChecked<UASClass>(Function->GetOuter()); ASSERT_THAT(IsNotNull(Function->ScriptFunction));
        Runtime.Stop();
        ASSERT_THAT(IsNull(Class->OwnerScriptEngine)); ASSERT_THAT(IsNull(Function->ScriptFunction));
        FStructOnScope Parameters(Function);
        auto* Return = CastField<FObjectProperty>(Function->GetReturnProperty()); ASSERT_THAT(IsNotNull(Return));
        Function->RuntimeCallEvent(Class->GetDefaultObject(), Parameters.GetStructMemory());
        ASSERT_THAT(IsNull(Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory())));
    }

    void StaticWorldArgumentControlsDirectEventDispatch()
    {
        FWorldContextSource Source; ASSERT_THAT(IsTrue(Source.Write(true)));
        FAngelscriptRuntime Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); ASSERT_THAT(IsNotNull(Owner));
        UASFunction* Function = FindStaticWorldFunction(Source);
        ASSERT_THAT(IsNotNull(Function)); ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(FUNC_Static)));
        ASSERT_THAT(IsTrue(CastChecked<UASClass>(Function->GetOuter())->OwnerScriptEngine == Runtime.GetScriptEngine()));
        FContextWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create())); AActor* Context = Fixture.World->SpawnActor<AActor>(); ASSERT_THAT(IsNotNull(Context));
        FStructOnScope Parameters(Function);
        auto* Input = FindFProperty<FObjectProperty>(Function, TEXT("ContextObject"));
        auto* Return = CastField<FObjectProperty>(Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Input)); ASSERT_THAT(IsNotNull(Return));
        Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Context);
        Function->RuntimeCallEvent(CastChecked<UClass>(Function->GetOuter())->GetDefaultObject(), Parameters.GetStructMemory());
        ASSERT_THAT(IsTrue(Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory()) == Fixture.World));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine())); ASSERT_THAT(IsNull(FAngelscriptEngine::GetAmbientWorldContext()));
    }
};

TEST_CASE("AngelscriptBind.Game.WorldContext.DirectAndGenericCallsUseEachReceiversWorld", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.DirectAndGenericCallsUseEachReceiversWorld();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.ActorCallbacksUseTheirWorldAndClearTheContext", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.ActorCallbacksUseTheirWorldAndClearTheContext();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.NestedSameRuntimeEndPlayRestoresTheCallerWorld", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.NestedSameRuntimeEndPlayRestoresTheCallerWorld();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.NestedCrossRuntimeEndPlayRestoresBothOwners", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.NestedCrossRuntimeEndPlayRestoresBothOwners();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.ActorCanDestroyThroughTheNativeBinding", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.ActorCanDestroyThroughTheNativeBinding();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.ClassArgumentsPreserveRuntimeClassThroughProcessEvent", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.ClassArgumentsPreserveRuntimeClassThroughProcessEvent();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.NativeSpawnFromForeignRuntimeRestoresTheCallingScope", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.NativeSpawnFromForeignRuntimeRestoresTheCallingScope();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.ScriptSpawnsForeignRuntimeClassWithoutAnIntermediateLocal", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.ScriptSpawnsForeignRuntimeClassWithoutAnIntermediateLocal();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.CrossRuntimeSpawnRestoresTheCallingObjectContext", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.CrossRuntimeSpawnRestoresTheCallingObjectContext();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.ForeignHostScopeIsRestoredAfterAReceiverCall", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.ForeignHostScopeIsRestoredAfterAReceiverCall();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.StoppingRuntimeRetiresPublishedStaticFunctionRoutes", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.StoppingRuntimeRetiresPublishedStaticFunctionRoutes();
}
TEST_CASE("AngelscriptBind.Game.WorldContext.StaticWorldArgumentControlsDirectEventDispatch", "[Game][WorldContext]")
{
	FBindFixture_RuntimeWorldContextTests_WorldContext_0 FixtureInstance;
	FixtureInstance.StaticWorldArgumentControlsDirectEventDispatch();
}

#endif
