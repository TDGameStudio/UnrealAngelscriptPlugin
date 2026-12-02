#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Components/ActorComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptComponentDestructionTests
{
    struct FComponentDestructionFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-component-destruction")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASComponentDestruction_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASComponentDestruction_")+Id)),GetTransientPackage());
            World=Instance->GetWorld();if(!World){Error=TEXT("Missing initialized World");return false;}
            FURL URL;URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){Error=TEXT("Could not set component World GameMode");return false;}
            World->InitializeActorsForPlay(URL);return World->AreActorsInitialized();
        }
        AActor* Spawn(UClass* Class)
        {return Class&&CreateWorld()?World->SpawnActor<AActor>(Class,FTransform::Identity):nullptr;}
        void BeginPlay(){if(World&&!World->HasBegunPlay())World->BeginPlay();}
        void TickWorld(float DeltaTime,int32 Count)
        {for(int32 Index=0;Index<Count;++Index){++GFrameCounter;World->Tick(LEVELTICK_All,DeltaTime);}}
        ~FComponentDestructionFixture()
        {
            if(!World)return;
            if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown)World->BeginTearingDown();
            if(Instance)Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World);World->DestroyWorld(false);GEngine->DestroyWorldContext(World);
        }
    };
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,const ValueType& Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        return Test.TestNotNull(Message,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    bool ExpectBoolByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {return VerifyByPath<FBoolProperty,bool>(Test,Object,Path,Expected,Message);}
    bool ExpectIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32 Expected,const TCHAR* Message)
    {return VerifyByPath<FIntProperty,int32>(Test,Object,Path,Expected,Message);}
    bool ReadObjectByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,UObject*& Out,const TCHAR* Message)
    {
        Out=nullptr;
        const auto* Property=Object?FindFProperty<FObjectPropertyBase>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        Out=Property->GetObjectPropertyValue_InContainer(Object);return true;
    }
    bool ExpectComponentRegisteredByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {
        UObject* Value=nullptr;if(!ReadObjectByPath(Test,Object,Path,Value,Message))return false;
        UActorComponent* Component=Cast<UActorComponent>(Value);
        return Test.TestNotNull(*FString::Printf(TEXT("Property '%.*s' should contain an actor component"),Path.Len(),Path.GetData()),Component)&&Test.TestEqual(Message,Component->IsRegistered(),Expected);
    }

    bool ReadIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32& Out,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<FIntProperty>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    void DispatchComponentTick(UActorComponent& Component,float DeltaTime,int32 Count)
    {for(int32 Index=0;Index<Count;++Index)Component.TickComponent(DeltaTime,LEVELTICK_All,&Component.PrimaryComponentTick);}
    struct FComponentDestructionWorld
    {
        FComponentDestructionFixture& Fixture;
        explicit FComponentDestructionWorld(FComponentDestructionFixture& In):Fixture(In){}
        bool IsValid(){return Fixture.CreateWorld();}
        AActor* SpawnActorOfClass(UClass* Class){return Fixture.Spawn(Class);}
        void BeginPlay(AActor&){Fixture.BeginPlay();}
        void DestroyAndDrain(AActor& Actor){Actor.Destroy();Fixture.TickWorld(0.0f,1);}
    };
    struct FNativeVoidInvoker
    {
        FAutomationTestBase& Test;UObject* Object;UFunction* Function;
        FNativeVoidInvoker(FAutomationTestBase& InTest,UObject* InObject,FName Name)
            :Test(InTest),Object(InObject),Function(InObject?InObject->FindFunction(Name):nullptr){}
        bool IsValid()const{return Object&&Function&&Function->NumParms==0;}
        bool Call(){if(!IsValid())return false;Object->ProcessEvent(Function,nullptr);return true;}
    };
    bool RejectOriginalSource(FAutomationTestBase& Test,const TCHAR* Label,const FString& Source,const TArray<FString>& Diagnostics,bool ClassGenErrors)
    {
        if(ClassGenErrors)Test.AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        FComponentDestructionFixture Candidate;
        const bool Ready=Candidate.Load(Source,TEXT("ComponentBoundary.as"));
        Test.AddInfo(FString::Printf(TEXT("Original component boundary [%s] Ready=%d State=%d Diagnostic=%s"),Label,Ready,static_cast<int32>(Candidate.Runtime.GetState()),*Candidate.Error));
        bool Passed=Test.TestFalse(TEXT("Original unsupported component source must fail"),Ready);
        Passed=Test.TestEqual(TEXT("Rejected Runtime state"),Candidate.Runtime.GetState(),EAngelscriptRuntimeState::Failed)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source discovered"),Candidate.Runtime.GetDiscoveredSourceCount(),1)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source cannot publish a module"),Candidate.Runtime.GetPublishedModuleCount(),0)&&Passed;
        Passed=Test.TestNull(TEXT("Rejected source cannot expose an engine"),Candidate.Runtime.GetScriptEngine())&&Passed;
        for(const FString& Diagnostic:Diagnostics)Passed=Test.TestTrue(*FString::Printf(TEXT("Original boundary diagnostic: %s"),*Diagnostic),Candidate.Error.Contains(Diagnostic))&&Passed;
        return Passed;
    }

    template<typename PropertyType,typename ValueType>
    bool GetByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,ValueType& Out)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(*FString(Path),Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    int32 CountRegisteredComponentsByClass(const AActor* Actor,const UClass* Class)
    {
        int32 Count=0;if(!Actor||!Class)return Count;
        for(UActorComponent* Component:Actor->GetComponents())if(Component&&Component->IsRegistered()&&Component->IsA(Class))++Count;
        return Count;
    }

    template<typename StructType>
    bool ReadStructByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,StructType& Out,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<FStructProperty>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property)||!Test.TestTrue(Message,Property->Struct==TBaseStructure<StructType>::Get()))return false;
        Out=*Property->ContainerPtrToValuePtr<StructType>(Object);return true;
    }
    bool ExpectUnsupportedSceneWorldLocationSurface(FAutomationTestBase& Test,const TCHAR* ModuleName)
    {return RejectOriginalSource(Test,ModuleName,TEXT(R"AS(
			UCLASS()
			class ACoverageUnsupportedSceneWorldLocationActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent)
				USceneComponent Child;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Child.SetWorldLocation(FVector(25.0f, 35.0f, 45.0f));
					FVector Location = Child.GetComponentLocation();
				}
			}
			)AS"),{TEXT("unresolved-member-call:SetWorldLocation"),TEXT("unresolved-member-call:GetComponentLocation")},false);}
TEST_CLASS_WITH_FLAGS(ComponentDestructions,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ComponentDestruction)
	{

        FComponentDestructionFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageDestructionComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageComponentDestructionActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageDestructionComponent TestComp;

				UPROPERTY()
				bool WasDestroyed = false;

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
					if (TestComp != nullptr && !TestComp.IsBeingDestroyed())
					{
						TestComp.DestroyComponent();
						WasDestroyed = true;
					}
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentDestruction.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentDestructionActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component destruction actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component destruction actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		Fixture.TickWorld( 0.1f, 1);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WasDestroyed"), true, TEXT("Component should be destroyed"))));
	}

	TEST_METHOD(ComponentSceneAttachmentRuleTransforms)
	{

        FComponentDestructionFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageComponentSceneAttachmentRulesActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent)
				USceneComponent KeepWorldChild;

				UPROPERTY(DefaultComponent)
				USceneComponent KeepRelativeChild;

				UPROPERTY(DefaultComponent)
				USceneComponent SnapChild;

				UPROPERTY()
				bool KeepWorldAttached = false;

				UPROPERTY()
				bool KeepRelativeAttached = false;

				UPROPERTY()
				bool SnapAttached = false;

				UPROPERTY()
				FVector KeepWorldRelativeLocation;

				UPROPERTY()
				FVector KeepRelativeRelativeLocation;

				UPROPERTY()
				FVector SnapRelativeLocation;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Root.SetRelativeLocation(FVector(100.0f, 200.0f, 300.0f));

					KeepWorldChild.DetachFromComponent(
						EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, false);
					KeepWorldChild.SetRelativeLocation(FVector(25.0f, 35.0f, 45.0f));
					KeepWorldChild.AttachToComponent(Root, NAME_None,
						EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);
					KeepWorldAttached = KeepWorldChild.IsAttachedTo(Root);
					KeepWorldRelativeLocation = KeepWorldChild.RelativeLocation;

					KeepRelativeChild.DetachFromComponent(
						EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, false);
					KeepRelativeChild.SetRelativeLocation(FVector(5.0f, 6.0f, 7.0f));
					KeepRelativeChild.AttachToComponent(Root, NAME_None,
						EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
					KeepRelativeAttached = KeepRelativeChild.IsAttachedTo(Root);
					KeepRelativeRelativeLocation = KeepRelativeChild.RelativeLocation;

					SnapChild.DetachFromComponent(
						EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, false);
					SnapChild.SetRelativeLocation(FVector(400.0f, 500.0f, 600.0f));
					SnapChild.AttachToComponent(Root, NAME_None,
						EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, false);
					SnapAttached = SnapChild.IsAttachedTo(Root);
					SnapRelativeLocation = SnapChild.RelativeLocation;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentSceneAttachmentRuleTransforms.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentSceneAttachmentRulesActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component scene attachment rules actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component scene attachment rules actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("KeepWorldAttached"), true, TEXT("KeepWorld child should attach to Root"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("KeepRelativeAttached"), true, TEXT("KeepRelative child should attach to Root"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("SnapAttached"), true, TEXT("SnapToTarget child should attach to Root"))));

		FVector KeepWorldRelativeLocation;
		FVector KeepRelativeRelativeLocation;
		FVector SnapRelativeLocation;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("KeepWorldRelativeLocation"), KeepWorldRelativeLocation, TEXT("KeepWorldRelativeLocation should be readable"))));
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("KeepRelativeRelativeLocation"), KeepRelativeRelativeLocation, TEXT("KeepRelativeRelativeLocation should be readable"))));
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("SnapRelativeLocation"), SnapRelativeLocation, TEXT("SnapRelativeLocation should be readable"))));

		ASSERT_THAT(IsTrue(KeepWorldRelativeLocation.Equals(FVector(-75.0f, -165.0f, -255.0f), 0.01f), TEXT("KeepWorld should recompute relative location against Root")));
		ASSERT_THAT(IsTrue(KeepRelativeRelativeLocation.Equals(FVector(5.0f, 6.0f, 7.0f), 0.01f), TEXT("KeepRelative should keep the relative location unchanged")));
		ASSERT_THAT(IsTrue(SnapRelativeLocation.Equals(FVector::ZeroVector, 0.01f), TEXT("SnapToTarget should clear relative location")));

		ASSERT_THAT(IsTrue(ExpectUnsupportedSceneWorldLocationSurface(
			*TestRunner,
			TEXT("ASCoverageComponentSceneUnsupportedWorldLocationSurface"))));
	}
	TEST_METHOD(ComponentDestructionCallbacksAndState)
	{

        FComponentDestructionFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageDestroyStateComponent : UActorComponent
			{
				UPROPERTY()
				int EndPlayCount = 0;

				UPROPERTY()
				bool DestroyingDuringEndPlay = false;

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					EndPlayCount++;
					DestroyingDuringEndPlay = IsBeingDestroyed();
				}
			}

			UCLASS()
			class ACoverageComponentDestructionStateActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageDestroyStateComponent DestroyProbe;

				UPROPERTY()
				bool DestroyCallCompleted = false;

				UPROPERTY()
				bool BeingDestroyedAfterCall = false;

				UFUNCTION()
				void DestroyProbeComponent()
				{
					if (DestroyProbe == nullptr)
					{
						return;
					}

					DestroyProbe.DestroyComponent();
					DestroyCallCompleted = true;
					BeingDestroyedAfterCall = DestroyProbe.IsBeingDestroyed();
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentDestructionCallbacksState.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentDestructionStateActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component destruction callback/state actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component destruction callback/state actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		UObject* ProbeObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, Actor, TEXT("DestroyProbe"), ProbeObject, TEXT("DestroyProbe should be readable before destruction"))));
		UActorComponent* Probe = Cast<UActorComponent>(ProbeObject);
		ASSERT_THAT(IsNotNull(Probe, TEXT("DestroyProbe should be an actor component")));
		if (Probe == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(Probe->IsRegistered(), TEXT("DestroyProbe should start registered")));

		FNativeVoidInvoker DestroyInvoker(*TestRunner, Actor, FName(TEXT("DestroyProbeComponent")));
		ASSERT_THAT(IsTrue(DestroyInvoker.IsValid(), TEXT("DestroyProbeComponent should be invokable")));
		if (!DestroyInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(DestroyInvoker.Call(), TEXT("DestroyProbeComponent should execute")));

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("DestroyCallCompleted"), true, TEXT("DestroyComponent should return to script after destroying the component"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("BeingDestroyedAfterCall"), true, TEXT("DestroyComponent should mark the component as being destroyed"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Probe, TEXT("EndPlayCount"), 1, TEXT("DestroyComponent should call EndPlay once after BeginPlay"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Probe, TEXT("DestroyingDuringEndPlay"), true, TEXT("IsBeingDestroyed should be true during EndPlay"))));
		ASSERT_THAT(IsTrue(Probe->IsBeingDestroyed(), TEXT("Native IsBeingDestroyed should remain true after DestroyComponent")));
		ASSERT_THAT(IsFalse(Probe->IsRegistered(), TEXT("Native IsRegistered should be false after DestroyComponent")));
		ASSERT_THAT(AreEqual(0, CountRegisteredComponentsByClass(Actor, Probe->GetClass()), TEXT("Native registered component lookup should not return the destroyed component")));
	}

	TEST_METHOD(ComponentDestroyComponentPromoteChildrenAndK2Metadata)
	{

		UFunction* K2DestroyFunction = UActorComponent::StaticClass()->FindFunctionByName(TEXT("K2_DestroyComponent"));
		ASSERT_THAT(IsNotNull(K2DestroyFunction, TEXT("UActorComponent should expose native K2_DestroyComponent")));
		if (K2DestroyFunction == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(FString(TEXT("DestroyComponent")), K2DestroyFunction->GetMetaData(TEXT("ScriptName")), TEXT("K2_DestroyComponent should advertise DestroyComponent as its script name")));

		FObjectProperty* ObjectParameter = FindFProperty<FObjectProperty>(K2DestroyFunction, TEXT("Object"));
		ASSERT_THAT(IsNotNull(ObjectParameter, TEXT("K2_DestroyComponent should expose the Object parameter")));
		if (ObjectParameter == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), ObjectParameter->PropertyClass, TEXT("K2_DestroyComponent Object parameter should be UObject")));

        FComponentDestructionFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageDestroyPromoteChildComponent : USceneComponent
			{
				UPROPERTY()
				int EndPlayCount = 0;

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					EndPlayCount++;
				}
			}

			UCLASS()
			class ACoverageComponentDestroyPromoteActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UCoverageDestroyPromoteChildComponent ParentProbe;

				UPROPERTY(DefaultComponent, Attach=ParentProbe)
				UCoverageDestroyPromoteChildComponent ChildProbe;

				UPROPERTY()
				bool DestroyReturned = false;

				UPROPERTY()
				bool ParentBeingDestroyedAfterCall = false;

				UPROPERTY()
				bool ChildReattachedToRoot = false;

				UFUNCTION()
				void DestroyParentWithPromotedChild()
				{
					if (ParentProbe == nullptr || ChildProbe == nullptr || Root == nullptr)
					{
						return;
					}

					ParentProbe.DestroyComponent(true);
					DestroyReturned = true;
					ParentBeingDestroyedAfterCall = ParentProbe.IsBeingDestroyed();
					ChildReattachedToRoot = ChildProbe.GetAttachParent() == Root;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentDestroyPromoteChildren.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentDestroyPromoteActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("DestroyComponent promote-children actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("DestroyComponent promote-children actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		UObject* ParentProbeObject = nullptr;
		const bool bReadParentProbe = ReadObjectByPath(*TestRunner, Actor, TEXT("ParentProbe"), ParentProbeObject, TEXT("ParentProbe should be readable before destruction"));
		ASSERT_THAT(IsTrue(bReadParentProbe, TEXT("ParentProbe should be readable before destruction")));
		if (!bReadParentProbe)
		{
			return;
		}
		USceneComponent* ParentProbe = Cast<USceneComponent>(ParentProbeObject);
		ASSERT_THAT(IsNotNull(ParentProbe, TEXT("ParentProbe should be a scene component")));
		if (ParentProbe == nullptr)
		{
			return;
		}

		UObject* ChildProbeObject = nullptr;
		const bool bReadChildProbe = ReadObjectByPath(*TestRunner, Actor, TEXT("ChildProbe"), ChildProbeObject, TEXT("ChildProbe should be readable before destruction"));
		ASSERT_THAT(IsTrue(bReadChildProbe, TEXT("ChildProbe should be readable before destruction")));
		if (!bReadChildProbe)
		{
			return;
		}
		USceneComponent* ChildProbe = Cast<USceneComponent>(ChildProbeObject);
		ASSERT_THAT(IsNotNull(ChildProbe, TEXT("ChildProbe should be a scene component")));
		if (ChildProbe == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ParentProbe->IsRegistered(), TEXT("ParentProbe should start registered")));
		ASSERT_THAT(IsTrue(ChildProbe->IsRegistered(), TEXT("ChildProbe should start registered")));

		FNativeVoidInvoker DestroyInvoker(*TestRunner, Actor, FName(TEXT("DestroyParentWithPromotedChild")));
		ASSERT_THAT(IsTrue(DestroyInvoker.IsValid(), TEXT("DestroyParentWithPromotedChild should be invokable")));
		if (!DestroyInvoker.IsValid())
		{
			return;
		}
		const bool bDestroyCallSucceeded = DestroyInvoker.Call();
		ASSERT_THAT(IsTrue(bDestroyCallSucceeded, TEXT("DestroyParentWithPromotedChild should execute")));
		if (!bDestroyCallSucceeded)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("DestroyReturned"), true, TEXT("DestroyComponent(true) should return to script"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ParentBeingDestroyedAfterCall"), true, TEXT("DestroyComponent(true) should mark the parent component as being destroyed"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ChildReattachedToRoot"), true, TEXT("DestroyComponent(true) should promote children to the destroyed component parent"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, ParentProbe, TEXT("EndPlayCount"), 1, TEXT("DestroyComponent(true) should end play on the destroyed parent once"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, ChildProbe, TEXT("EndPlayCount"), 0, TEXT("DestroyComponent(true) should not destroy promoted children"))));
		ASSERT_THAT(IsTrue(ParentProbe->IsBeingDestroyed(), TEXT("Native IsBeingDestroyed should remain true after DestroyComponent(true)")));
		ASSERT_THAT(IsFalse(ParentProbe->IsRegistered(), TEXT("Native IsRegistered should remain false after DestroyComponent(true)")));
		ASSERT_THAT(IsFalse(ChildProbe->IsBeingDestroyed(), TEXT("Native child component should not be marked destroyed after promotion")));
		ASSERT_THAT(IsTrue(ChildProbe->IsRegistered(), TEXT("Native child component should remain registered after promotion")));
	}

};
}
#endif
