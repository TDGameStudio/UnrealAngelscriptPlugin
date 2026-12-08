#include "as_scriptengine.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"
#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/EngineBaseTypes.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "RuntimeNetworkWorldTestUtils.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimePrimitiveComponentTests
{
	struct FPrimitiveComponentWorldFixture
	{
		AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup InactiveWorldCleanup;
		TStrongObjectPtr<UGameInstance> Instance;
		UWorld* World = nullptr;
		bool Create(UClass* GameModeClass = nullptr)
		{
			if (!GEngine) return false;
			InactiveWorldCleanup.Begin();
			Instance.Reset(NewObject<UGameInstance>(GEngine));
			Instance->InitializeStandalone(FName(*(TEXT("ASRuntimeWorld_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
			World = Instance->GetWorld(); if (!World) return false;
			FURL URL;
			const FString GameOption=GameModeClass?TEXT("game=")+GameModeClass->GetPathName():TEXT("game=/Script/Engine.GameModeBase");
			URL.AddOption(*GameOption);
			if (!World->SetGameMode(URL)) return false;
			World->InitializeActorsForPlay(URL);
			return World->AreActorsInitialized();
		}
		void Begin() { World->BeginPlay(); }
		void Tick()
		{
			// The engine loop advances this outside UWorld::Tick; synchronous tests must advance it too.
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 0.02f);
		}
		void End() { if (World && World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit); }
		void Destroy()
		{
			if (!World) { Instance.Reset(); return; }
			End(); if (!World->bIsTearingDown) World->BeginTearingDown();
			if (Instance) Instance->Shutdown();
			GEngine->ShutdownWorldNetDriver(World);
			World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
			World = nullptr; Instance.Reset();
		}
		~FPrimitiveComponentWorldFixture() { Destroy(); }
	};

    struct FPrimitiveComponentRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        FAutomationTestBase* Test=nullptr;
        bool Start(FAutomationTestBase& InTest,const FString& Source,const TCHAR* Filename)
        {
            Test=&InTest;
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-primitive-components")/Id);
            if(!Test->TestTrue(TEXT("Write exact retained PrimitiveComponent disk source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASPrimitiveComponents_")+Id;
            Runtime.Start(Request);return Test->TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    static FString ASTEST_AS(const char* Source){return FString(UTF8_TO_TCHAR(Source));}
    UClass* CompileScriptModule(FAutomationTestBase& Test,FPrimitiveComponentRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;}
    struct FPrimitiveActorSpawner
    {
        FPrimitiveComponentWorldFixture Fixture;
        bool Initialized=false;
        void InitializeGameSubsystems(){Initialized=Fixture.Create();}
        UWorld& GetWorld(){return *Fixture.World;}
    };
    AActor* SpawnScriptActor(FAutomationTestBase& Test,FPrimitiveActorSpawner& Spawner,UClass* Class)
    {
        if(!Test.TestTrue(TEXT("Real PrimitiveComponent Game World initialized"),Spawner.Initialized))return nullptr;
        if(!Class||!Class->IsChildOf(AActor::StaticClass()))return nullptr;
        AActor* Actor=Spawner.Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity);
        if(Actor)Test.TestTrue(TEXT("Script Actor belongs to the actual initialized World"),Actor->GetWorld()==Spawner.Fixture.World&&Actor->IsActorInitialized());
        return Actor;
    }
    void BeginPlayActor(FPrimitiveComponentRuntime& Program,AActor& Actor)
    {
        FAutomationTestBase& Test=*Program.Test;
        UWorld* World=Actor.GetWorld();
        if(!Test.TestNotNull(TEXT("Actual PrimitiveComponent World"),World))return;
        if(!Test.TestFalse(TEXT("World has not begun before native BeginPlay"),World->HasBegunPlay()))return;
        World->BeginPlay();
        bool Good=Test.TestTrue(TEXT("Native World BeginPlay completed"),World->HasBegunPlay());
        Good&=Test.TestTrue(TEXT("Native Actor BeginPlay completed"),Actor.HasActorBegunPlay());
        auto* Root=Cast<UPrimitiveComponent>(Actor.GetRootComponent());
        Good&=Test.TestNotNull(TEXT("Actual native root scene component"),Root);
        if(Root)Good&=Test.TestTrue(TEXT("Native root scene component registered in this World"),Root->IsRegistered()&&Root->GetWorld()==World&&Root->GetOwner()==&Actor);
        Good&=Test.TestNull(TEXT("Native PrimitiveComponent BeginPlay leaves no ambient Engine"),FAngelscriptEngine::TryGetCurrentEngine());
        if(Good)Test.AddInfo(TEXT("PrimitiveComponent native lifecycle: realWorld=1 nativeWorldBeginPlay=1 actorBegunPlay=1 rootRegistered=1 rootPrimitive=1 nativeOwnerAndWorld=1 ambientEngine=0"));
    }
    template<typename PropertyType,typename ValueType>
    bool GetByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,ValueType& Out)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(*FString(Path),Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,const ValueType& Expected,const TCHAR* Message)
    {
        ValueType Value{};return GetByPath<PropertyType,ValueType>(Test,Object,Path,Value)&&Test.TestEqual(Message,Value,Expected);
    }
    bool ExpectBoolByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {return VerifyByPath<FBoolProperty,bool>(Test,Object,Path,Expected,Message);}
    bool ExpectIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32 Expected,const TCHAR* Message)
    {return VerifyByPath<FIntProperty,int32>(Test,Object,Path,Expected,Message);}
    template<typename StructType>
    bool ReadStructByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,StructType& OutValue,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<FStructProperty>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        if(!Test.TestTrue(TEXT("Exact reflected native struct type"),Property->Struct==TBaseStructure<StructType>::Get()))return false;
        OutValue=*Property->ContainerPtrToValuePtr<StructType>(Object);return true;
    }

    static const TCHAR* PrimitiveControlSource=TEXT(R"AS(
UCLASS()
class APrimitiveSparseControl : AActor
{
    UPROPERTY(DefaultComponent, RootComponent) USphereComponent Root;
    UPROPERTY() int HitCount=0;
    UPROPERTY() FVector LastNormal;
    UPROPERTY() FVector LastImpulse;
    UPROPERTY() AActor LastActor;
    UPROPERTY() UPrimitiveComponent LastSelf;
    UPROPERTY() UPrimitiveComponent LastOtherComponent;
    UFUNCTION(BlueprintOverride) void BeginPlay(){Root.SetCollisionEnabled(ECollisionEnabled::NoCollision);}
    UFUNCTION() void HandleHit(UPrimitiveComponent SelfComponent,AActor OtherActor,UPrimitiveComponent OtherComponent,FVector Impulse,const FHitResult& Hit)
    {
        HitCount+=1;LastNormal=Hit.Normal;LastImpulse=Impulse;
        LastActor=OtherActor;LastSelf=SelfComponent;LastOtherComponent=OtherComponent;
    }
    UFUNCTION() void WrongSignature(int Value){HitCount+=Value;}
}
int BindPrimitiveHitGood(APrimitiveSparseControl Host,UPrimitiveComponent Component)
{
    Component.OnComponentHit.AddUFunction(Host,FName("HandleHit"));
    Component.OnComponentHit.AddUFunction(Host,FName("HandleHit"));
    return Component.OnComponentHit.IsBound()?1:0;
}
int UnbindPrimitiveHit(APrimitiveSparseControl Host,UPrimitiveComponent Component)
{
    Component.OnComponentHit.Unbind(Host,FName("HandleHit"));
    return Component.OnComponentHit.IsBound()?1:0;
}
int UnbindPrimitiveHitObject(APrimitiveSparseControl Host,UPrimitiveComponent Component)
{
    Component.OnComponentHit.UnbindObject(Host);
    return Component.OnComponentHit.IsBound()?1:0;
}
int ClearPrimitiveHit(APrimitiveSparseControl Host,UPrimitiveComponent Component)
{
    Component.OnComponentHit.Clear();return Component.OnComponentHit.IsBound()?1:0;
}
int BindPrimitiveHitNull(APrimitiveSparseControl Host,UPrimitiveComponent Component)
{
    UObject Missing=nullptr;Component.OnComponentHit.AddUFunction(Missing,FName("HandleHit"));return 7;
}
int BindPrimitiveHitMissing(APrimitiveSparseControl Host,UPrimitiveComponent Component)
{
    Component.OnComponentHit.AddUFunction(Host,FName("MissingHitHandler"));return 8;
}
int BindPrimitiveHitWrong(APrimitiveSparseControl Host,UPrimitiveComponent Component)
{
    Component.OnComponentHit.AddUFunction(Host,FName("WrongSignature"));return 9;
}
)AS");
    asCScriptFunction* FindPrimitiveGlobal(asCScriptEngine& Engine,const char* Name)
    {
        asCScriptFunction* Result=nullptr;
        for(const asCDefinitions* Graph:Engine.GetRegisteredDefinitions())
            for(asCScriptFunction* Function:Graph->GetFunctions())
                if(Function&&!Function->objectType&&Function->name==Name&&Engine.FindPublishedExecutable(Function->GetStableKey()))
                {if(Result&&Result!=Function)return nullptr;Result=Function;}
        return Result;
    }
    struct FPrimitiveControlFixture
    {
        FPrimitiveComponentRuntime Program;
        FPrimitiveActorSpawner Spawner;
        AActor* Actor=nullptr;
        UPrimitiveComponent* Root=nullptr;
        asCScriptEngine* Engine=nullptr;
        asIScriptContext* Context=nullptr;
        ~FPrimitiveControlFixture(){if(Context)Context->Release();}
        bool Create(FAutomationTestBase& Test)
        {
            UClass* Class=CompileScriptModule(Test,Program,NAME_None,TEXT("PrimitiveSparseControl.as"),PrimitiveControlSource,TEXT("APrimitiveSparseControl"));
            if(!Test.TestNotNull(TEXT("Primitive control class"),Class))return false;
            Spawner.InitializeGameSubsystems();Actor=SpawnScriptActor(Test,Spawner,Class);
            if(!Test.TestNotNull(TEXT("Primitive control actor"),Actor))return false;
            BeginPlayActor(Program,*Actor);Root=Cast<UPrimitiveComponent>(Actor->GetRootComponent());
            Engine=static_cast<asCScriptEngine*>(Program.Runtime.GetScriptEngine());
            if(!Test.TestNotNull(TEXT("Native primitive control root"),Root)||!Test.TestNotNull(TEXT("Primitive control SDK"),Engine))return false;
            Context=Engine->CreateContext();return Test.TestNotNull(TEXT("Primitive control context"),Context);
        }
        int Execute(FAutomationTestBase& Test,const char* Name)
        {
            asCScriptFunction* Function=FindPrimitiveGlobal(*Engine,Name);
            if(!Test.TestNotNull(TEXT("Unique published primitive control function"),Function))return -1;
            if(!Test.TestEqual(TEXT("Prepare primitive control"),Context->Prepare(Function),0))return -1;
            if(!Test.TestEqual(TEXT("Set primitive control actor"),Context->SetArgObject(0,Actor),0)||!Test.TestEqual(TEXT("Set primitive control component"),Context->SetArgObject(1,Root),0))return -1;
            return Context->Execute();
        }
        bool Call(FAutomationTestBase& Test,const char* Name,int32 Expected)
        {
            return Test.TestEqual(TEXT("Primitive native control finished"),Execute(Test,Name),static_cast<int>(asEXECUTION_FINISHED))
                &&Test.TestEqual(TEXT("Primitive native control return"),static_cast<int32>(Context->GetReturnDWord()),Expected);
        }
    };
    bool PrimitiveObjectFieldEquals(FAutomationTestBase& Test,AActor* Actor,const TCHAR* Name,UObject* Expected)
    {
        const auto* Property=FindFProperty<FObjectPropertyBase>(Actor->GetClass(),Name);
        return Test.TestNotNull(Name,Property)&&Test.TestTrue(Name,Property->GetObjectPropertyValue_InContainer(Actor)==Expected);
    }

TEST_CLASS_WITH_FLAGS(PrimitiveComponents,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
TEST_METHOD(PrimitiveRendering)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_Rendering"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveRendering.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveRenderingActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UStaticMeshComponent MeshComp;

				UPROPERTY()
				bool InitiallyVisible = false;

				UPROPERTY()
				bool AfterSetVisible = false;

				UPROPERTY()
				bool InitiallyCastsShadow = false;

				UPROPERTY()
				bool AfterSetCastShadow = false;

				UPROPERTY()
				bool CustomDepthCallAccepted = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					InitiallyVisible = MeshComp.IsVisible();

					MeshComp.SetVisibility(false);
					AfterSetVisible = MeshComp.IsVisible();

					MeshComp.SetCastShadow(false);
					AfterSetCastShadow = true;

					MeshComp.SetRenderCustomDepth(true);
					MeshComp.SetCustomDepthStencilValue(128);
					CustomDepthCallAccepted = true;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveRenderingActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive rendering actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive rendering actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("InitiallyVisible"), true, TEXT("Component should be initially visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AfterSetVisible"), false, TEXT("Component should be invisible after SetVisibility(false)"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AfterSetCastShadow"), true, TEXT("SetCastShadow should be callable from AS"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CustomDepthCallAccepted"), true, TEXT("Custom depth setters should be callable from AS"))));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveRendering originalAssertions=6 originalScripts=1"));
	}

TEST_METHOD(PrimitiveCollisionSetup)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_CollisionSetup"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveCollisionSetup.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveCollisionSetupActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UStaticMeshComponent MeshComp;

				UPROPERTY()
				bool CollisionEnabledSet = false;

				UPROPERTY()
				bool ProfileSet = false;

				UPROPERTY()
				bool GenerateOverlapEventsSet = false;

				UPROPERTY()
				bool CollisionModesCovered = false;

				UPROPERTY()
				bool CommonProfilesCovered = false;

				UPROPERTY()
				bool NotifyRigidBodyCollisionSet = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Set collision enabled
					MeshComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					CollisionEnabledSet = (MeshComp.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);

					// Set collision profile
					MeshComp.SetCollisionProfileName(FName("BlockAll"));
					ProfileSet = (MeshComp.GetCollisionProfileName() == FName("BlockAll"));

					// Enable overlap events
					MeshComp.SetGenerateOverlapEvents(true);
					GenerateOverlapEventsSet = MeshComp.GetGenerateOverlapEvents();

					// Exercise collision enabled modes with readback.
					MeshComp.SetCollisionEnabled(ECollisionEnabled::NoCollision);
					bool bNoCollision = MeshComp.GetCollisionEnabled() == ECollisionEnabled::NoCollision;
					MeshComp.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					bool bQueryOnly = MeshComp.GetCollisionEnabled() == ECollisionEnabled::QueryOnly;
					MeshComp.SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
					bool bPhysicsOnly = MeshComp.GetCollisionEnabled() == ECollisionEnabled::PhysicsOnly;
					MeshComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					bool bQueryAndPhysics = MeshComp.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics;
					CollisionModesCovered = bNoCollision && bQueryOnly && bPhysicsOnly && bQueryAndPhysics;

					// Exercise common built-in profiles with readback.
					MeshComp.SetCollisionProfileName(FName("NoCollision"));
					bool bNoCollisionProfile = MeshComp.GetCollisionProfileName() == FName("NoCollision");
					MeshComp.SetCollisionProfileName(FName("BlockAll"));
					bool bBlockAllProfile = MeshComp.GetCollisionProfileName() == FName("BlockAll");
					MeshComp.SetCollisionProfileName(FName("OverlapAll"));
					bool bOverlapAllProfile = MeshComp.GetCollisionProfileName() == FName("OverlapAll");
					MeshComp.SetCollisionProfileName(FName("BlockAllDynamic"));
					bool bBlockAllDynamicProfile = MeshComp.GetCollisionProfileName() == FName("BlockAllDynamic");
					MeshComp.SetCollisionProfileName(FName("OverlapAllDynamic"));
					bool bOverlapAllDynamicProfile = MeshComp.GetCollisionProfileName() == FName("OverlapAllDynamic");
					MeshComp.SetCollisionProfileName(FName("IgnoreOnlyPawn"));
					bool bIgnoreOnlyPawnProfile = MeshComp.GetCollisionProfileName() == FName("IgnoreOnlyPawn");
					MeshComp.SetCollisionProfileName(FName("OverlapOnlyPawn"));
					bool bOverlapOnlyPawnProfile = MeshComp.GetCollisionProfileName() == FName("OverlapOnlyPawn");
					MeshComp.SetCollisionProfileName(FName("Pawn"));
					bool bPawnProfile = MeshComp.GetCollisionProfileName() == FName("Pawn");
					MeshComp.SetCollisionProfileName(FName("PhysicsActor"));
					bool bPhysicsActorProfile = MeshComp.GetCollisionProfileName() == FName("PhysicsActor");
					CommonProfilesCovered =
						bNoCollisionProfile
						&& bBlockAllProfile
						&& bOverlapAllProfile
						&& bBlockAllDynamicProfile
						&& bOverlapAllDynamicProfile
						&& bIgnoreOnlyPawnProfile
						&& bOverlapOnlyPawnProfile
						&& bPawnProfile
						&& bPhysicsActorProfile;

					MeshComp.SetNotifyRigidBodyCollision(true);
					NotifyRigidBodyCollisionSet = true;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveCollisionSetupActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive collision setup actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive collision setup actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CollisionEnabledSet"), true, TEXT("Collision enabled should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ProfileSet"), true, TEXT("Collision profile should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GenerateOverlapEventsSet"), true, TEXT("Generate overlap events should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CollisionModesCovered"), true, TEXT("Collision enabled modes should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CommonProfilesCovered"), true, TEXT("Common collision profiles should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NotifyRigidBodyCollisionSet"), true, TEXT("Rigid body collision notification should be set"))));

		UStaticMeshComponent* MeshComp = Actor->FindComponentByClass<UStaticMeshComponent>();
		ASSERT_THAT(IsNotNull(MeshComp, TEXT("Collision setup mesh component should exist")));
		if (MeshComp == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(MeshComp->BodyInstance.bNotifyRigidBodyCollision, TEXT("Rigid body collision notification should round-trip to BodyInstance")));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveCollisionSetup originalAssertions=10 originalScripts=1"));
	}

TEST_METHOD(PrimitiveCollisionConfigurationReadback)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_CollisionConfigurationReadback"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveCollisionConfigurationReadback.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveCollisionConfigurationReadbackActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent SphereComp;

				UPROPERTY()
				bool CollisionEnabledRoundTripped = false;

				UPROPERTY()
				bool ObjectTypeRoundTripped = false;

				UPROPERTY()
				bool ChannelResponseRoundTripped = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					SphereComp.SetCollisionEnabled(ECollisionEnabled::NoCollision);
					bool bNoCollision = SphereComp.GetCollisionEnabled() == ECollisionEnabled::NoCollision;
					SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					bool bQueryOnly = SphereComp.GetCollisionEnabled() == ECollisionEnabled::QueryOnly;
					SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					bool bQueryAndPhysics = SphereComp.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics;
					CollisionEnabledRoundTripped = bNoCollision && bQueryOnly && bQueryAndPhysics;

					SphereComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
					bool bWorldDynamic = SphereComp.GetCollisionObjectType() == ECollisionChannel::ECC_WorldDynamic;
					SphereComp.SetCollisionObjectType(ECollisionChannel::ECC_Pawn);
					bool bPawn = SphereComp.GetCollisionObjectType() == ECollisionChannel::ECC_Pawn;
					ObjectTypeRoundTripped = bWorldDynamic && bPawn;

					SphereComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Block);
					bool bPawnBlocks = SphereComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block;
					SphereComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Overlap);
					bool bVisibilityOverlaps = SphereComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Overlap;
					SphereComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
					bool bCameraIgnores = SphereComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;
					ChannelResponseRoundTripped = bPawnBlocks && bVisibilityOverlaps && bCameraIgnores;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveCollisionConfigurationReadbackActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive collision configuration readback actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive collision configuration readback actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CollisionEnabledRoundTripped"), true, TEXT("SetCollisionEnabled should round-trip through GetCollisionEnabled"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectTypeRoundTripped"), true, TEXT("SetCollisionObjectType should round-trip through GetCollisionObjectType"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ChannelResponseRoundTripped"), true, TEXT("SetCollisionResponseToChannel should round-trip through GetCollisionResponseToChannel"))));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveCollisionConfigurationReadback originalAssertions=5 originalScripts=1"));
	}

TEST_METHOD(PrimitiveCollisionEvents)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_CollisionEvents"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveCollisionEvents.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveCollisionEventsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent SphereComp;

				UPROPERTY()
				int BeginOverlapCount = 0;

				UPROPERTY()
				int EndOverlapCount = 0;

				UPROPERTY()
				FString OverlappedActorName;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					SphereComp.SetCollisionProfileName(FName("OverlapAll"));
					SphereComp.SetGenerateOverlapEvents(true);
					SphereComp.SetSphereRadius(100.0f);

					SphereComp.OnComponentBeginOverlap.AddUFunction(this, FName("HandleBeginOverlap"));
					SphereComp.OnComponentEndOverlap.AddUFunction(this, FName("HandleEndOverlap"));
				}

				UFUNCTION()
				void HandleBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor,
					UPrimitiveComponent OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
				{
					BeginOverlapCount++;
					if (OtherActor != nullptr)
					{
						OverlappedActorName = OtherActor.GetName().ToString();
					}
				}

				UFUNCTION()
				void HandleEndOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor,
					UPrimitiveComponent OtherComp, int32 OtherBodyIndex)
				{
					EndOverlapCount++;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveCollisionEventsActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive collision events actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive collision events actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Spawn another actor to overlap with
		UWorld& World = Spawner.GetWorld();
		AActor* OverlapActor = World.SpawnActor<AActor>(AActor::StaticClass(), FVector(50.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(OverlapActor, TEXT("Overlap actor should spawn")));
		if (OverlapActor == nullptr)
		{
			return;
		}

		// Add a sphere component to the overlap actor
		USphereComponent* OverlapSphere = NewObject<USphereComponent>(OverlapActor);
		ASSERT_THAT(IsNotNull(OverlapSphere, TEXT("Overlap sphere component should be created")));
		if (OverlapSphere == nullptr)
		{
			return;
		}
		OverlapSphere->SetSphereRadius(50.0f);
		OverlapSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		OverlapSphere->SetCollisionProfileName(TEXT("OverlapAll"));
		OverlapSphere->SetupAttachment(OverlapActor->GetRootComponent());
		OverlapSphere->RegisterComponent();

		USphereComponent* SphereComp = Cast<USphereComponent>(Actor->GetRootComponent());
		ASSERT_THAT(IsNotNull(SphereComp, TEXT("Primitive collision events actor should have a sphere root component")));
		if (SphereComp == nullptr)
		{
			return;
		}

		FHitResult SweepResult;
		SphereComp->OnComponentBeginOverlap.Broadcast(SphereComp, OverlapActor, OverlapSphere, 0, false, SweepResult);
		SphereComp->OnComponentEndOverlap.Broadcast(SphereComp, OverlapActor, OverlapSphere, 0);

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BeginOverlapCount"), 1, TEXT("Begin overlap delegate broadcast should invoke AS handler once"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EndOverlapCount"), 1, TEXT("End overlap delegate broadcast should invoke AS handler once"))));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveCollisionEvents originalAssertions=7 originalScripts=1"));
	}

TEST_METHOD(PrimitivePhysics)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_Physics"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitivePhysics.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitivePhysicsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent SphereComp;

				UPROPERTY()
				bool PhysicsEnabled = false;

				UPROPERTY()
				bool GravityEnabled = false;

				UPROPERTY()
				bool ImpulseApplied = false;

				UPROPERTY()
				bool ForceApplied = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

					// Enable physics simulation
					SphereComp.SetSimulatePhysics(true);
					PhysicsEnabled = SphereComp.IsSimulatingPhysics();

					// Enable gravity
					SphereComp.SetEnableGravity(true);
					GravityEnabled = SphereComp.IsGravityEnabled();

					// Apply impulse
					SphereComp.AddImpulse(FVector(0.0f, 0.0f, 1000.0f), NAME_None, false);
					ImpulseApplied = true;

					// Apply force
					SphereComp.AddForce(FVector(0.0f, 0.0f, 500.0f), NAME_None, false);
					ForceApplied = true;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitivePhysicsActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive physics actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive physics actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PhysicsEnabled"), true, TEXT("Physics should be enabled"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GravityEnabled"), true, TEXT("Gravity should be enabled"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ImpulseApplied"), true, TEXT("Impulse should be applied"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ForceApplied"), true, TEXT("Force should be applied"))));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitivePhysics originalAssertions=6 originalScripts=1"));
	}

TEST_METHOD(PrimitivePhysicsStateReadback)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_PhysicsStateReadback"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitivePhysicsStateReadback.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitivePhysicsStateReadbackActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent SphereComp;

				UPROPERTY()
				bool SimulatePhysicsEnabled = false;

				UPROPERTY()
				bool SimulatePhysicsDisabled = false;

				UPROPERTY()
				bool GravityDisabled = false;

				UPROPERTY()
				bool MassOverrideRoundTripped = false;

				UPROPERTY()
				bool LinearVelocityRoundTripped = false;

				UPROPERTY()
				bool AngularVelocityRoundTripped = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					SphereComp.SetSimulatePhysics(true);
					SimulatePhysicsEnabled = SphereComp.IsSimulatingPhysics();

					SphereComp.SetEnableGravity(false);
					GravityDisabled = !SphereComp.IsGravityEnabled();

					SphereComp.SetMassOverrideInKg(NAME_None, 125.0f, true);
					float Mass = SphereComp.GetMass();
					MassOverrideRoundTripped = Mass > 124.0f && Mass < 126.0f;

					FVector TargetLinearVelocity = FVector(120.0f, 30.0f, 0.0f);
					SphereComp.SetPhysicsLinearVelocity(TargetLinearVelocity, false, NAME_None);
					FVector LinearVelocity = SphereComp.GetPhysicsLinearVelocity(NAME_None);
					LinearVelocityRoundTripped =
						LinearVelocity.X > 119.0f
						&& LinearVelocity.X < 121.0f
						&& LinearVelocity.Y > 29.0f
						&& LinearVelocity.Y < 31.0f;

					FVector TargetAngularVelocity = FVector(0.0f, 45.0f, 90.0f);
					SphereComp.SetPhysicsAngularVelocityInDegrees(TargetAngularVelocity, false, NAME_None);
					FVector AngularVelocity = SphereComp.GetPhysicsAngularVelocityInDegrees(NAME_None);
					AngularVelocityRoundTripped =
						AngularVelocity.Y > 44.0f
						&& AngularVelocity.Y < 46.0f
						&& AngularVelocity.Z > 89.0f
						&& AngularVelocity.Z < 91.0f;

					SphereComp.SetSimulatePhysics(false);
					SimulatePhysicsDisabled = !SphereComp.IsSimulatingPhysics();
				}
			}
			)AS"),
			TEXT("ACoveragePrimitivePhysicsStateReadbackActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive physics state readback actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive physics state readback actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SimulatePhysicsEnabled"), true, TEXT("SetSimulatePhysics(true) should round-trip through IsSimulatingPhysics"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SimulatePhysicsDisabled"), true, TEXT("SetSimulatePhysics(false) should round-trip through IsSimulatingPhysics"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GravityDisabled"), true, TEXT("SetEnableGravity(false) should round-trip through IsGravityEnabled"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("MassOverrideRoundTripped"), true, TEXT("SetMassOverrideInKg should round-trip through GetMass"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LinearVelocityRoundTripped"), true, TEXT("SetPhysicsLinearVelocity should round-trip through GetPhysicsLinearVelocity"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AngularVelocityRoundTripped"), true, TEXT("SetPhysicsAngularVelocityInDegrees should round-trip through GetPhysicsAngularVelocityInDegrees"))));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitivePhysicsStateReadback originalAssertions=8 originalScripts=1"));
	}

TEST_METHOD(PrimitiveCollisionResponse)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_CollisionResponse"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveCollisionResponse.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveCollisionResponseActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UStaticMeshComponent MeshComp;

				UPROPERTY()
				bool ResponseSet = false;

				UPROPERTY()
				bool AllChannelsSet = false;

				UPROPERTY()
				bool ObjectTypeSet = false;

				UPROPERTY()
				bool BlockResponseSet = false;

				UPROPERTY()
				bool OverlapResponseSet = false;

				UPROPERTY()
				bool IgnoreResponseSet = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Set response to specific channel
					MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Block);
					BlockResponseSet = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block;

					MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Overlap);
					OverlapResponseSet = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Overlap;

					MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
					IgnoreResponseSet = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;
					ResponseSet = BlockResponseSet && OverlapResponseSet && IgnoreResponseSet;

					// Set response to all channels
					MeshComp.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
					AllChannelsSet =
						MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Block;

					// Set object type
					MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
					ObjectTypeSet = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_WorldDynamic;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveCollisionResponseActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive collision response actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive collision response actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ResponseSet"), true, TEXT("Collision response should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BlockResponseSet"), true, TEXT("Block response should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("OverlapResponseSet"), true, TEXT("Overlap response should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IgnoreResponseSet"), true, TEXT("Ignore response should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AllChannelsSet"), true, TEXT("All channels response should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectTypeSet"), true, TEXT("Collision object type should round-trip"))));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveCollisionResponse originalAssertions=8 originalScripts=1"));
	}

TEST_METHOD(PrimitiveCollisionChannelMatrixReadback)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_CollisionChannelMatrix"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveCollisionChannelMatrix.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveCollisionChannelMatrixActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UStaticMeshComponent MeshComp;

				UPROPERTY()
				bool BuiltInObjectTypesRoundTripped = false;

				UPROPERTY()
				bool BuiltInTraceChannelsRoundTripped = false;

				UPROPERTY()
				bool AllResponsesRoundTripped = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldStatic);
					bool bWorldStatic = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_WorldStatic;
					MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
					bool bWorldDynamic = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_WorldDynamic;
					MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_Pawn);
					bool bPawn = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_Pawn;
					MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_PhysicsBody);
					bool bPhysicsBody = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_PhysicsBody;
					MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_Vehicle);
					bool bVehicle = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_Vehicle;
					MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_Destructible);
					bool bDestructible = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_Destructible;
					BuiltInObjectTypesRoundTripped =
						bWorldStatic
						&& bWorldDynamic
						&& bPawn
						&& bPhysicsBody
						&& bVehicle
						&& bDestructible;

					MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
					bool bVisibility = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block;
					MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
					bool bCamera = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;
					BuiltInTraceChannelsRoundTripped = bVisibility && bCamera;

					MeshComp.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
					AllResponsesRoundTripped =
						MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_WorldStatic) == ECollisionResponse::ECR_Ignore
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic) == ECollisionResponse::ECR_Ignore
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Ignore
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Ignore
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_PhysicsBody) == ECollisionResponse::ECR_Ignore
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Vehicle) == ECollisionResponse::ECR_Ignore
						&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Destructible) == ECollisionResponse::ECR_Ignore;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveCollisionChannelMatrixActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive collision channel matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive collision channel matrix actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BuiltInObjectTypesRoundTripped"), true, TEXT("Built-in object channels should round-trip through object type"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BuiltInTraceChannelsRoundTripped"), true, TEXT("Built-in trace channels should round-trip through responses"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AllResponsesRoundTripped"), true, TEXT("SetCollisionResponseToAllChannels should affect built-in and game channels"))));

		UPrimitiveComponent* MeshComp = Cast<UPrimitiveComponent>(Actor->GetRootComponent());
		ASSERT_THAT(IsNotNull(MeshComp, TEXT("Primitive collision channel matrix actor should keep a primitive root")));
		if (MeshComp == nullptr)
		{
			return;
		}

		MeshComp->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap);
		MeshComp->SetCollisionResponseToChannel(ECC_GameTraceChannel18, ECR_Block);
		ASSERT_THAT(AreEqual(
			static_cast<int32>(ECR_Overlap),
			static_cast<int32>(MeshComp->GetCollisionResponseToChannel(ECC_GameTraceChannel1)),
			TEXT("Game trace channel 1 should round-trip through primitive collision responses")));
		ASSERT_THAT(AreEqual(
			static_cast<int32>(ECR_Block),
			static_cast<int32>(MeshComp->GetCollisionResponseToChannel(ECC_GameTraceChannel18)),
			TEXT("Game trace channel 18 should round-trip through primitive collision responses")));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveCollisionChannelMatrixReadback originalAssertions=8 originalScripts=1"));
	}

TEST_METHOD(PrimitiveTraceObjectQueryReadback)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_TraceObjectQuery"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveTraceObjectQuery.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveTraceObjectQueryActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent SphereComp;

				UPROPERTY()
				bool TraceChannelsReadable = false;

				UPROPERTY()
				bool ObjectQueryChannelsValidated = false;

				UPROPERTY()
				bool ObjectQueryParamsRoundTripped = false;

				UPROPERTY()
				bool ResponseContainerRoundTripped = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TraceChannelsReadable =
						int(ECollisionChannel::ECC_Visibility) >= 0
						&& int(ECollisionChannel::ECC_Camera) >= 0;

					ObjectQueryChannelsValidated =
						FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_WorldStatic)
						&& FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_WorldDynamic)
						&& FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Pawn)
						&& FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_PhysicsBody)
						&& !FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Visibility)
						&& !FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Camera);

					FCollisionObjectQueryParams ObjectParams;
					ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic);
					ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);
					ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_Pawn);
					int64 BeforeRemove = ObjectParams.GetQueryBitfield64();
					ObjectParams.RemoveObjectTypesToQuery(ECollisionChannel::ECC_Pawn);
					int64 AfterRemove = ObjectParams.GetQueryBitfield64();
					ObjectQueryParamsRoundTripped =
						ObjectParams.IsValid()
						&& BeforeRemove != 0
						&& AfterRemove != 0
						&& BeforeRemove != AfterRemove
						&& ObjectParams.GetObjectTypesToQuery() == AfterRemove;

					FCollisionResponseContainer Responses(ECollisionResponse::ECR_Ignore);
					bool bSetVisibility = Responses.SetResponse(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
					bool bSetPawn = Responses.SetResponse(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
					bool bSetAll = Responses.SetAllChannels(ECollisionResponse::ECR_Block);
					ResponseContainerRoundTripped =
						bSetVisibility
						&& bSetPawn
						&& bSetAll
						&& Responses.GetResponse(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block
						&& Responses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block
						&& Responses.GetResponse(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Block;

					SphereComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
					SphereComp.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveTraceObjectQueryActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive trace object query actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive trace object query actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("TraceChannelsReadable"), true, TEXT("Trace channel enums should be readable"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectQueryChannelsValidated"), true, TEXT("Object query validation should distinguish object and trace channels"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectQueryParamsRoundTripped"), true, TEXT("Object query params should round-trip channel bitfields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ResponseContainerRoundTripped"), true, TEXT("Response container should round-trip channel responses"))));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveTraceObjectQueryReadback originalAssertions=6 originalScripts=1"));
	}

TEST_METHOD(PrimitiveHitEvents)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_HitEvents"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveHitEvents.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveHitEventsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UStaticMeshComponent MeshComp;

				UPROPERTY()
				int HitCount = 0;

				UPROPERTY()
				FVector HitNormal;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					MeshComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					MeshComp.SetNotifyRigidBodyCollision(true);

					MeshComp.OnComponentHit.AddUFunction(this, FName("HandleHit"));
				}

				UFUNCTION()
				void HandleHit(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp,
					FVector NormalImpulse, const FHitResult& Hit)
				{
					HitCount++;
					HitNormal = Hit.Normal;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveHitEventsActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive hit events actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive hit events actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify event was bound (actual hit would require physics simulation)
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("HitCount"), 0, TEXT("Hit count should be 0 initially"))));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveHitEvents originalAssertions=3 originalScripts=1"));
	}

TEST_METHOD(PrimitiveHiddenInGame)
	{
		FPrimitiveComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoveragePrimitive_HiddenInGame"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoveragePrimitiveHiddenInGame.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoveragePrimitiveHiddenInGameActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UStaticMeshComponent MeshComp;

				UPROPERTY()
				bool InitiallyHidden = true;

				UPROPERTY()
				bool SetHiddenInGameAccepted = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					MeshComp.SetHiddenInGame(true);
					SetHiddenInGameAccepted = true;
				}
			}
			)AS"),
			TEXT("ACoveragePrimitiveHiddenInGameActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Primitive hidden in game actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FPrimitiveActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Primitive hidden in game actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SetHiddenInGameAccepted"), true, TEXT("SetHiddenInGame should be callable from AS"))));
		UStaticMeshComponent* MeshComponent = Actor->FindComponentByClass<UStaticMeshComponent>();
		ASSERT_THAT(IsNotNull(MeshComponent, TEXT("Primitive hidden actor should own a static mesh component")));
		if (MeshComponent == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(MeshComponent->bHiddenInGame, TEXT("SetHiddenInGame(true) should update native hidden state")));
	    TestRunner->AddInfo(TEXT("Retained PrimitiveComponent: PrimitiveHiddenInGame originalAssertions=5 originalScripts=1"));
	}

    TEST_METHOD(NativeSparseHitDispatchAndRemovalPreservePayloads)
    {
        FPrimitiveControlFixture Control;ASSERT_THAT(IsTrue(Control.Create(*TestRunner)));
        ASSERT_THAT(IsTrue(Control.Call(*TestRunner,"BindPrimitiveHitGood",1)));
        ASSERT_THAT(IsTrue(Control.Root->OnComponentHit.Contains(Control.Actor,FName(TEXT("HandleHit")))));
        AActor* Other=Control.Spawner.GetWorld().SpawnActor<AActor>();ASSERT_THAT(IsNotNull(Other));
        auto* OtherComponent=NewObject<USphereComponent>(Other);ASSERT_THAT(IsNotNull(OtherComponent));
        Other->AddInstanceComponent(OtherComponent);Other->SetRootComponent(OtherComponent);
        OtherComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);OtherComponent->RegisterComponent();
        FHitResult Hit;Hit.Normal=FVector(0.0,0.6,0.8);const FVector Impulse(12.0,23.0,34.0);
        Control.Root->OnComponentHit.Broadcast(Control.Root,Other,OtherComponent,Impulse,Hit);
        ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty,int32>(*TestRunner,Control.Actor,TEXT("HitCount"),1,TEXT("Duplicate sparse binding invokes once"))));
        ASSERT_THAT(IsTrue(PrimitiveObjectFieldEquals(*TestRunner,Control.Actor,TEXT("LastActor"),Other)));
        ASSERT_THAT(IsTrue(PrimitiveObjectFieldEquals(*TestRunner,Control.Actor,TEXT("LastSelf"),Control.Root)));
        ASSERT_THAT(IsTrue(PrimitiveObjectFieldEquals(*TestRunner,Control.Actor,TEXT("LastOtherComponent"),OtherComponent)));
        FVector Normal,ObservedImpulse;
        ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner,Control.Actor,TEXT("LastNormal"),Normal,TEXT("Native hit normal"))));
        ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner,Control.Actor,TEXT("LastImpulse"),ObservedImpulse,TEXT("Native hit impulse"))));
        ASSERT_THAT(IsTrue(Normal.Equals(Hit.Normal,0.0)&&ObservedImpulse.Equals(Impulse,0.0)));
        Hit.Normal=FVector(-1.0,0.0,0.0);const FVector SecondImpulse(-7.0,8.0,9.0);
        Control.Root->OnComponentHit.Broadcast(OtherComponent,nullptr,nullptr,SecondImpulse,Hit);
        ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty,int32>(*TestRunner,Control.Actor,TEXT("HitCount"),2,TEXT("Second sparse dispatch invokes once"))));
        ASSERT_THAT(IsTrue(PrimitiveObjectFieldEquals(*TestRunner,Control.Actor,TEXT("LastActor"),nullptr)));
        ASSERT_THAT(IsTrue(PrimitiveObjectFieldEquals(*TestRunner,Control.Actor,TEXT("LastSelf"),OtherComponent)));
        ASSERT_THAT(IsTrue(PrimitiveObjectFieldEquals(*TestRunner,Control.Actor,TEXT("LastOtherComponent"),nullptr)));
        ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner,Control.Actor,TEXT("LastNormal"),Normal,TEXT("Second native hit normal"))));
        ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner,Control.Actor,TEXT("LastImpulse"),ObservedImpulse,TEXT("Second native hit impulse"))));
        ASSERT_THAT(IsTrue(Normal.Equals(Hit.Normal,0.0)&&ObservedImpulse.Equals(SecondImpulse,0.0)));
        ASSERT_THAT(IsTrue(Control.Call(*TestRunner,"UnbindPrimitiveHit",0)));
        Control.Root->OnComponentHit.Broadcast(Control.Root,Other,OtherComponent,Impulse,Hit);
        ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty,int32>(*TestRunner,Control.Actor,TEXT("HitCount"),2,TEXT("Unbound sparse hit does not dispatch"))));
        ASSERT_THAT(IsTrue(Control.Call(*TestRunner,"BindPrimitiveHitGood",1)));
        ASSERT_THAT(IsTrue(Control.Call(*TestRunner,"UnbindPrimitiveHitObject",0)));
        ASSERT_THAT(IsFalse(Control.Root->OnComponentHit.IsBound()));
        ASSERT_THAT(IsTrue(Control.Call(*TestRunner,"BindPrimitiveHitGood",1)));
        ASSERT_THAT(IsTrue(Control.Call(*TestRunner,"ClearPrimitiveHit",0)));
        Control.Root->OnComponentHit.Broadcast(Control.Root,Other,OtherComponent,Impulse,Hit);
        ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty,int32>(*TestRunner,Control.Actor,TEXT("HitCount"),2,TEXT("Cleared sparse hit does not dispatch"))));
        ASSERT_THAT(IsTrue(Control.Program.Runtime.IsReady()&&FAngelscriptEngine::TryGetCurrentEngine()==nullptr));
        TestRunner->AddInfo(TEXT("Primitive sparse control: nativeStorage=1 duplicateUnique=1 nativeBroadcasts=2 objectAndNullPayloads=1 vectorAndHitPayloads=1 unbind=1 unbindObject=1 clear=1 ambientEngine=0 physicsGeneratedHitClaimed=0"));
    }
    TEST_METHOD(SparseBindingErrorsLeaveOwnerUnboundAndContextCanRetry)
    {
        FPrimitiveControlFixture Control;ASSERT_THAT(IsTrue(Control.Create(*TestRunner)));
        struct FInvalidBinding{const char* Function;const TCHAR* Error;};
        const FInvalidBinding Invalid[]={{"BindPrimitiveHitNull",TEXT("Null object")},{"BindPrimitiveHitMissing",TEXT("Could not find function")},{"BindPrimitiveHitWrong",TEXT("not compatible")}};
        for(const auto& Case:Invalid)
        {
            ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_EXCEPTION),Control.Execute(*TestRunner,Case.Function)));
            const FString Error=Control.Context->GetExceptionString()?UTF8_TO_TCHAR(Control.Context->GetExceptionString()):TEXT("");
            ASSERT_THAT(IsTrue(Error.Contains(Case.Error),*Error));
            ASSERT_THAT(IsFalse(Control.Root->OnComponentHit.IsBound()));
            ASSERT_THAT(IsTrue(Control.Call(*TestRunner,"BindPrimitiveHitGood",1)));
            ASSERT_THAT(IsTrue(Control.Root->OnComponentHit.Contains(Control.Actor,FName(TEXT("HandleHit")))));
            ASSERT_THAT(IsTrue(Control.Call(*TestRunner,"ClearPrimitiveHit",0)));
        }
        ASSERT_THAT(IsTrue(Control.Program.Runtime.IsReady()&&FAngelscriptEngine::TryGetCurrentEngine()==nullptr));
        TestRunner->AddInfo(TEXT("Primitive sparse errors: nullTarget=1 missingFunction=1 incompatibleSignature=1 nativeOwnerUnchanged=1 sameContextRecovery=3 runtimeReady=1 ambientEngine=0"));
    }

};
}
#endif
