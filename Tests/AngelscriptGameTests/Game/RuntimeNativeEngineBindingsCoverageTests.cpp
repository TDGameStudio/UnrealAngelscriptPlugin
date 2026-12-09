#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeNativeEngineBindingsCoverageTests_NativeEngineBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeEngineBindingsCoverage = FBindFixture_RuntimeNativeEngineBindingsCoverageTests_NativeEngineBindingsCoverage_0;

    struct FNativeEngineBindingRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FNativeEngineBindingRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Owner(){return Fixture.CompiledOwner && Fixture.CompiledOwner->IsReady()?FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine()):nullptr;}
        bool Compile(const TCHAR* Name,const FString& Filename,const FString& Source)
        {AngelscriptPreprocessorTestUtils::FCompileObservation Observation;return Fixture.Compile(FName(Name),Filename,Source,Observation);}
    };
    static bool CompileAnnotatedModuleFromMemory(FNativeEngineBindingRuntime* Program,const TCHAR* Name,const FString& Filename,const FString& Source)
    {return Program && Program->Compile(Name,Filename,Source);}
    static UClass* FindGeneratedClass(FNativeEngineBindingRuntime* Program,const TCHAR* Name)
    {return Program && Program->Owner()?Program->Fixture.CompiledOwner->FindScriptClass(Name):nullptr;}
    static UFunction* FindGeneratedFunction(UClass* Class,FName Name)
    {return Class?Class->FindFunctionByName(Name):nullptr;}
    static bool ExecuteGeneratedIntEventOnGameThread(FNativeEngineBindingRuntime* Program,UObject* Object,UFunction* Function,int32& Result)
    {
        if(!IsInGameThread() || !Program || !Program->Owner() || !Object || !Function || Function->NumParms!=1 || !CastField<FIntProperty>(Function->GetReturnProperty()))return false;
        FAngelscriptEngineScope Scope(*Program->Owner(),Object);
        if(auto* Script=Cast<UASFunction>(Function))Script->RuntimeCallEvent(Object,&Result);else Object->ProcessEvent(Function,&Result);
        return true;
    }
    class FScopedAngelscriptModule
    {
        asIScriptModule* Module=nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test,FNativeEngineBindingRuntime& Program,const TCHAR* Name,const FString& Source)
        {
            if(!Program.Compile(Name,FString(Name)+TEXT(".as"),Source))return;
            Module=Program.Fixture.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Native binding disk module published"),Module);
        }
        bool IsValid()const{return Module!=nullptr;}
        asIScriptModule& GetModule()const{check(Module);return *Module;}
    };
    class FASGlobalFunctionInvoker
    {
        FAutomationTestBase& Test;
        FNativeEngineBindingRuntime& Program;
        asIScriptContext* Context=nullptr;
        bool Ready=false;
    public:
        FASGlobalFunctionInvoker(FAutomationTestBase& InTest,FNativeEngineBindingRuntime& InProgram,asIScriptModule& Module,const TCHAR* Declaration):Test(InTest),Program(InProgram)
        {
            const bool Factory=FString(Declaration)==TEXT("int VerifyActorComponentFactoryContract(AActor)");
            const bool Controller=FString(Declaration)==TEXT("int VerifyPlayerControllerContract(APlayerController)");
            if(!Test.TestTrue(TEXT("Exact original native object declaration"),Factory || Controller))return;
            asIScriptFunction* Found=nullptr;
            for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
            {
                auto* Function=Module.GetFunctionByIndex(Index);
                if(!Function || Function->GetObjectType() || *Function->GetNamespace() || FCStringAnsi::Strcmp(Function->GetName(),Factory?"VerifyActorComponentFactoryContract":"VerifyPlayerControllerContract")!=0)continue;
                if(!Test.TestNull(TEXT("Original global native function has unique identity"),Found))return;Found=Function;
            }
            if(!Test.TestNotNull(TEXT("Original native object function published"),Found) || !Test.TestEqual(TEXT("Original native object function returns int"),Found->GetReturnTypeId(),int32(asTYPEID_INT32)) || !Test.TestEqual(TEXT("Original native object function has one object argument"),Found->GetParamCount(),asUINT(1)))return;
            int32 TypeId=0;asDWORD Flags=0;
            if(!Test.TestTrue(TEXT("Original object parameter metadata exists"),Found->GetParam(0,&TypeId,&Flags)>=0))return;
            const auto* Type=Module.GetEngine()->GetTypeInfoById(TypeId);
            if(!Test.TestNotNull(TEXT("Original native object parameter identity"),Type) || !Test.TestTrue(TEXT("Original exact Actor or PlayerController type"),FCStringAnsi::Strcmp(Type->GetName(),Factory?"AActor":"APlayerController")==0) || !Test.TestTrue(TEXT("Original object value is not an output reference"),(Flags&asTM_INOUTREF)==0))return;
            FAngelscriptEngineScope Scope(*Program.Owner());Context=Module.GetEngine()->CreateContext();
            Ready=Test.TestNotNull(TEXT("Original native object call context"),Context) && Test.TestEqual(TEXT("Prepare original native object call"),Context->Prepare(Found),int32(asSUCCESS));
        }
        ~FASGlobalFunctionInvoker(){if(Context){FAngelscriptEngineScope Scope(*Program.Owner());Context->Release();}}
        bool IsValid()const{return Ready;}
        void AddArgObject(UObject* Object)
        {if(Ready){FAngelscriptEngineScope Scope(*Program.Owner());Ready=Test.TestEqual(TEXT("Bind original native object argument"),Context->SetArgObject(0,Object),int32(asSUCCESS));}}
        template<typename T>T CallAndReturn(T Default)
        {
            if(!Ready)return Default;FAngelscriptEngineScope Scope(*Program.Owner());
            if(!Test.TestEqual(TEXT("Execute original native object function"),Context->Execute(),int32(asEXECUTION_FINISHED)))return Default;
            return T(int32(Context->GetReturnDWord()));
        }
    };

public:
	void NativeActorMethods()
	{
		FNativeEngineBindingRuntime Program(*TestRunner);

		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Program,
			TEXT("ASNativeActorBindingTest"),
			TEXT("ASNativeActorBindingTest.as"),
			TEXT(R"AS(
				UCLASS()
				class ABindingExampleActor : AActor
				{
					UFUNCTION()
					int ReadNativeBindings()
					{
						FVector Location = GetActorLocation();
						FRotator Rotation = GetActorRotation();
						UClass RuntimeType = GetClass();
						FName ClassName = RuntimeType.GetName();
						FString Path = GetPathName();
						FString FullName = GetFullName();
						bool bActorType = IsA(RuntimeType);

						if (Path.Len() < 0 || FullName.Len() < 0 || !bActorType)
						{
							return 0;
						}
						return 1;
					}
				}
				)AS"));
		ASSERT_THAT(IsTrue(bCompiled, TEXT("Compile annotated actor module using native bindings should succeed")));
		if (!bCompiled) return;
		FAngelscriptEngineScope Scope(*Program.Owner());

		UClass* RuntimeClass = FindGeneratedClass(&Program, TEXT("ABindingExampleActor"));
		ASSERT_THAT(IsNotNull(RuntimeClass, TEXT("Generated actor class should exist")));

		UFunction* ReadNativeBindingsFunction = FindGeneratedFunction(RuntimeClass, TEXT("ReadNativeBindings"));
		ASSERT_THAT(IsNotNull(ReadNativeBindingsFunction, TEXT("Native actor binding test function should exist")));

		AActor* RuntimeActor = RuntimeClass->GetDefaultObject<AActor>();
		ASSERT_THAT(IsNotNull(RuntimeActor, TEXT("Generated actor default object should exist")));

		int32 Result = 0;
		ASSERT_THAT(IsTrue(ExecuteGeneratedIntEventOnGameThread(&Program, RuntimeActor, ReadNativeBindingsFunction, Result), TEXT("Native actor binding reflected call should execute on the game thread")));
		ASSERT_THAT(AreEqual(1, Result, TEXT("Script class should call bridged native AActor and UObject methods")));
	}

	void NativeComponentMethods()
	{
		FNativeEngineBindingRuntime Program(*TestRunner);

		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Program,
			TEXT("ASNativeComponentBindingTest"),
			TEXT("ASNativeComponentBindingTest.as"),
			TEXT(R"AS(
				UCLASS()
				class UBindingSceneComponent : USceneComponent
				{
					UFUNCTION()
					int ReadComponentBindings()
					{
						FScopedMovementUpdate ScopedMove(this);
						if (!IsValid(GetOwner()))
						{
							return 10;
						}
						if (!IsValid(GetPackage()) || !IsValid(GetOutermost()))
						{
							return 20;
						}

						Deactivate();
						Activate();

						SetRelativeLocation(FVector(1.0, 2.0, 3.0));
						SetComponentVelocity(FVector(4.0, 5.0, 6.0));
						FVector Relative = GetRelativeLocation();
						FTransform Transform = GetComponentTransform();
						FVector Velocity = GetComponentVelocity();

						if (!Relative.Equals(FVector(1.0, 2.0, 3.0)))
						{
							return 30;
						}
						if (!Transform.GetTranslation().Equals(Relative))
						{
							return 40;
						}
						if (!Velocity.Equals(FVector(4.0, 5.0, 6.0)))
						{
							return 45;
						}
						if (GetNumChildrenComponents() != 1)
						{
							return 50;
						}
						USceneComponent ChildByClass = GetChildComponentByClass(USceneComponent::StaticClass());
						if (!IsValid(ChildByClass) || !(ChildByClass.GetName() == FName("ScriptSceneChild")))
						{
							return 55;
						}
						TArray<USceneComponent> ChildComponents;
						GetChildrenComponentsByClass(USceneComponent::StaticClass(), false, ChildComponents);
						if (ChildComponents.Num() != 1)
						{
							return 60;
						}
						if (!IsValid(ChildComponents[0]) || !(ChildComponents[0].GetName() == FName("ScriptSceneChild")))
						{
							return 65;
						}
						UActorComponent FoundByClass = GetOwner().GetComponent(USceneComponent::StaticClass());
						if (!IsValid(FoundByClass))
						{
							return 80;
						}
						if (!(FoundByClass.GetName() == FName("ScriptScene")))
						{
							return 90;
						}
						UActorComponent FoundByName = GetOwner().GetComponent(USceneComponent::StaticClass(), FName("ScriptScene"));
						if (!IsValid(FoundByName))
						{
							return 100;
						}
						if (!(FoundByName.GetName() == FName("ScriptScene")))
						{
							return 110;
						}
						if (!IsValid(USceneComponent::Get(GetOwner())))
						{
							return 120;
						}
						if (!(USceneComponent::Get(GetOwner()).GetName() == FName("ScriptScene")))
						{
							return 130;
						}
						if (!IsValid(USceneComponent::Get(GetOwner(), FName("ScriptScene"))))
						{
							return 140;
						}
						if (!(USceneComponent::Get(GetOwner(), FName("ScriptScene")).GetName() == FName("ScriptScene")))
						{
							return 150;
						}

						TArray<USceneComponent> SceneComponents;
						SceneComponents.Add(USceneComponent::Get(GetOwner()));
						SceneComponents.Empty();
						GetOwner().GetComponentsByClass(SceneComponents);
						bool bFoundSceneComponent = false;
						for (int Index = 0; Index < SceneComponents.Num(); ++Index)
						{
							if (IsValid(SceneComponents[Index]) && SceneComponents[Index].GetName() == FName("ScriptScene"))
							{
								bFoundSceneComponent = true;
							}
						}
						if (!bFoundSceneComponent)
						{
							return 170;
						}

						TArray<UActorComponent> AllComponents;
						GetOwner().GetComponentsByClass(AllComponents);
						bool bFoundActorComponent = false;
						for (int Index = 0; Index < AllComponents.Num(); ++Index)
						{
							if (IsValid(AllComponents[Index]) && AllComponents[Index].GetName() == FName("ScriptScene"))
							{
								bFoundActorComponent = true;
							}
						}
						if (!bFoundActorComponent)
						{
							return 190;
						}

						return ComponentHasTag(NAME_None) ? 0 : 1;
					}
				}
				)AS"));
		ASSERT_THAT(IsTrue(bCompiled, TEXT("Compile annotated scene component module using native bindings should succeed")));
		if (!bCompiled) return;
		FAngelscriptEngineScope Scope(*Program.Owner());

		UClass* RuntimeClass = FindGeneratedClass(&Program, TEXT("UBindingSceneComponent"));
		ASSERT_THAT(IsNotNull(RuntimeClass, TEXT("Generated scene component class should exist")));

		UFunction* ReadComponentBindingsFunction = FindGeneratedFunction(RuntimeClass, TEXT("ReadComponentBindings"));
		ASSERT_THAT(IsNotNull(ReadComponentBindingsFunction, TEXT("Native component binding test function should exist")));

		AActor* OuterActor = NewObject<AActor>(GetTransientPackage(), AActor::StaticClass());
		ASSERT_THAT(IsNotNull(OuterActor, TEXT("Transient outer actor should be created")));

		USceneComponent* RuntimeComponent = NewObject<USceneComponent>(OuterActor, RuntimeClass, TEXT("ScriptScene"));
		ASSERT_THAT(IsNotNull(RuntimeComponent, TEXT("Generated scene component instance should be created")));

		OuterActor->AddOwnedComponent(RuntimeComponent);
		USceneComponent* ChildComponent = NewObject<USceneComponent>(OuterActor, USceneComponent::StaticClass(), TEXT("ScriptSceneChild"));
		ASSERT_THAT(IsNotNull(ChildComponent, TEXT("Transient child scene component should be created")));
		if (ChildComponent != nullptr)
		{
			OuterActor->AddOwnedComponent(ChildComponent);
			ChildComponent->AttachToComponent(RuntimeComponent, FAttachmentTransformRules::KeepRelativeTransform);
		}

		int32 Result = 0;
		ASSERT_THAT(IsTrue(ExecuteGeneratedIntEventOnGameThread(&Program, RuntimeComponent, ReadComponentBindingsFunction, Result), TEXT("Native component binding reflected call should execute on the game thread")));
		ASSERT_THAT(AreEqual(
			1,
			Result,
			*FString::Printf(TEXT("Script component should call bridged native component methods; AS returned %d"), Result)));
	}

	void ActorComponentFactoryContract()
	{
		FNativeEngineBindingRuntime Program(*TestRunner);

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& HostActor = Spawner.SpawnActor<AActor>();
		USceneComponent* RootComponent = NewObject<USceneComponent>(&HostActor, USceneComponent::StaticClass(), TEXT("BindingFactoryRoot"));
		ASSERT_THAT(IsNotNull(RootComponent, TEXT("Actor/component factory contract should create a root scene component")));
		if (RootComponent == nullptr)
		{
			return;
		}
		HostActor.AddInstanceComponent(RootComponent);
		HostActor.SetRootComponent(RootComponent);
		RootComponent->RegisterComponent();

		FScopedAngelscriptModule Mod(*TestRunner, Program, TEXT("ASNativeEngine_ActorComponentFactoryContract"), TEXT(R"AS(
			int VerifyActorComponentFactoryContract(AActor Host)
			{
				if (Host == nullptr)
				{
					return 0;
				}

				Host.SetReplicates(true);
				Host.SetActorScale3D(FVector(2.0f, 2.0f, 2.0f));
				Host.SetActorTickInterval(0.25f);

				if (Host.GetActorNameOrLabel().IsEmpty())
				{
					return 20;
				}

				UActorComponent Created = Host.CreateComponent(USceneComponent::StaticClass(), FName("BindingCreatedScene"));
				if (!IsValid(Created) || Created.GetOwner() != Host)
				{
					return 30;
				}

				UActorComponent Found = Host.GetComponent(USceneComponent::StaticClass(), FName("BindingCreatedScene"));
				if (Found != Created)
				{
					return 40;
				}

				UActorComponent Existing = Host.GetOrCreateComponent(USceneComponent::StaticClass(), FName("BindingCreatedScene"));
				if (Existing != Created)
				{
					return 50;
				}

				TArray<UActorComponent> Components;
				Host.GetAllComponents(UActorComponent::StaticClass(), Components);
				return Components.Num() > 0 ? 1 : 60;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Mod.IsValid(), TEXT("Actor/component factory contract module should compile")));
		if (!Mod.IsValid())
		{
			return;
		}

		FAngelscriptEngineScope WorldContextScope(*Program.Owner(), &HostActor);

		FASGlobalFunctionInvoker Invoker(
			*TestRunner,
			Program,
			Mod.GetModule(),
			TEXT("int VerifyActorComponentFactoryContract(AActor)"));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Actor/component factory contract function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}

		Invoker.AddArgObject(&HostActor);
		ASSERT_THAT(AreEqual(
			1,
			Invoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("AActor component factory helpers should dispatch through manual bindings")));
		ASSERT_THAT(IsTrue(HostActor.GetIsReplicated(), TEXT("SetReplicates should update native actor replication state")));
		ASSERT_THAT(IsTrue(HostActor.GetActorScale3D().Equals(FVector(2.0f, 2.0f, 2.0f)), TEXT("SetActorScale3D should update native actor scale")));
		ASSERT_THAT(IsNear(0.25f, HostActor.GetActorTickInterval(), 0.001f, TEXT("SetActorTickInterval should update native actor tick interval")));
	}

	void PlayerControllerContract()
	{
		FNativeEngineBindingRuntime Program(*TestRunner);

		FScopedAngelscriptModule Mod(*TestRunner, Program, TEXT("ASNativeEngine_PlayerControllerContract"), TEXT(R"AS(
			int VerifyPlayerControllerContract(APlayerController Controller)
			{
				if (Controller == nullptr)
				{
					return 0;
				}
				if (!Controller.IsPlayerController())
				{
					return 10;
				}

				ULocalPlayer LocalPlayer = Controller.GetLocalPlayer();
				APlayerState PlayerState = Controller.GetPlayerState();
				APlayerCameraManager CameraManager = Controller.GetPlayerCameraManager();
				return LocalPlayer == nullptr && PlayerState == nullptr && CameraManager == nullptr ? 1 : 20;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Mod.IsValid(), TEXT("PlayerController contract module should compile")));
		if (!Mod.IsValid())
		{
			return;
		}

		APlayerController* Controller = NewObject<APlayerController>(GetTransientPackage(), APlayerController::StaticClass());
		ASSERT_THAT(IsNotNull(Controller, TEXT("Transient player controller should be created")));
		if (Controller == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(
			*TestRunner,
			Program,
			Mod.GetModule(),
			TEXT("int VerifyPlayerControllerContract(APlayerController)"));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("PlayerController contract function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}

		Invoker.AddArgObject(Controller);
		ASSERT_THAT(AreEqual(
			1,
			Invoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("APlayerController accessors should resolve and dispatch through manual bindings")));
	}

	void ComponentDestroy()
	{
		FNativeEngineBindingRuntime Program(*TestRunner);

		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Program,
			TEXT("ASComponentDestroyCompat"),
			TEXT("ASComponentDestroyCompat.as"),
			TEXT(R"AS(
				UCLASS()
				class UDestroyBindingComponent : UActorComponent
				{
					UFUNCTION()
					int DestroySelf()
					{
						DestroyComponent();
						return 1;
					}
				}
				)AS"));
		ASSERT_THAT(IsTrue(bCompiled, TEXT("Compile annotated destroy component module should succeed")));
		if (!bCompiled) return;
		FAngelscriptEngineScope Scope(*Program.Owner());

		UClass* RuntimeClass = FindGeneratedClass(&Program, TEXT("UDestroyBindingComponent"));
		ASSERT_THAT(IsNotNull(RuntimeClass, TEXT("Generated destroy component class should exist")));

		UFunction* DestroySelfFunction = FindGeneratedFunction(RuntimeClass, TEXT("DestroySelf"));
		ASSERT_THAT(IsNotNull(DestroySelfFunction, TEXT("Destroy component function should exist")));

		AActor* OuterActor = NewObject<AActor>(GetTransientPackage(), AActor::StaticClass());
		ASSERT_THAT(IsNotNull(OuterActor, TEXT("Transient actor should be created for destroy component test")));

		UActorComponent* RuntimeComponent = NewObject<UActorComponent>(OuterActor, RuntimeClass, TEXT("DestroyBindingComponent"));
		ASSERT_THAT(IsNotNull(RuntimeComponent, TEXT("Destroy binding component should be created")));

		OuterActor->AddOwnedComponent(RuntimeComponent);

		int32 Result = 0;
		if (!TestRunner->TestTrue(TEXT("Destroy component reflected call should execute on the game thread"), ExecuteGeneratedIntEventOnGameThread(&Program, RuntimeComponent, DestroySelfFunction, Result)))
		{
			return;
		}

		if (!TestRunner->TestEqual(TEXT("Destroy component function should return success"), Result, 1))
		{
			return;
		}

		const bool bDestroyStateReported = TestRunner->TestTrue(TEXT("DestroyComponent binding should mark the component as being destroyed"), RuntimeComponent->IsBeingDestroyed());
		(void)bDestroyStateReported;
	}

	void ComponentActivationAndTag()
	{
		FNativeEngineBindingRuntime Program(*TestRunner);

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();

		AActor& HostActor = Spawner.SpawnActor<AActor>();

		const bool bCompiled = CompileAnnotatedModuleFromMemory(
			&Program,
			TEXT("ASComponentActivationAndTagCompat"),
			TEXT("ASComponentActivationAndTagCompat.as"),
			TEXT(R"AS(
				UCLASS()
				class UBindingActivationComponent : UActorComponent
				{
					UFUNCTION()
					int VerifyTagBindings()
					{
						MarkRenderStateDirty();
						SetbTickInEditor(true);
						SetbIsEditorOnly(false);
						SetIsVisualizationComponent(false);
						EComponentCreationMethod CreationMethod = GetComponentCreationMethod();

						if (IsVisualizationComponent())
						{
							return 0;
						}
						if (!ComponentHasTag(FName("Probe")))
						{
							return 0;
						}
						if (ComponentHasTag(NAME_None))
						{
							return 0;
						}
						return 1;
					}

					UFUNCTION()
					int DeactivateSelf()
					{
						Deactivate();
						return 1;
					}

					UFUNCTION()
					int ReactivateSelf()
					{
						Activate(true);
						return 1;
					}
				}
				)AS"));
		ASSERT_THAT(IsTrue(bCompiled, TEXT("Compile annotated activation component module should succeed")));
		if (!bCompiled) return;
		FAngelscriptEngineScope Scope(*Program.Owner());

		UClass* RuntimeClass = FindGeneratedClass(&Program, TEXT("UBindingActivationComponent"));
		ASSERT_THAT(IsNotNull(RuntimeClass, TEXT("Generated activation component class should exist")));

		UFunction* VerifyTagBindingsFunction = FindGeneratedFunction(RuntimeClass, TEXT("VerifyTagBindings"));
		UFunction* DeactivateSelfFunction = FindGeneratedFunction(RuntimeClass, TEXT("DeactivateSelf"));
		UFunction* ReactivateSelfFunction = FindGeneratedFunction(RuntimeClass, TEXT("ReactivateSelf"));
		ASSERT_THAT(IsNotNull(VerifyTagBindingsFunction, TEXT("VerifyTagBindings function should exist")));
		ASSERT_THAT(IsNotNull(DeactivateSelfFunction, TEXT("DeactivateSelf function should exist")));
		ASSERT_THAT(IsNotNull(ReactivateSelfFunction, TEXT("ReactivateSelf function should exist")));

		UActorComponent* RuntimeComponent = NewObject<UActorComponent>(&HostActor, RuntimeClass, TEXT("ActivationBindingComponent"));
		ASSERT_THAT(IsNotNull(RuntimeComponent, TEXT("Generated activation component instance should be created")));

		HostActor.AddInstanceComponent(RuntimeComponent);
		RuntimeComponent->ComponentTags.Add(TEXT("Probe"));
		RuntimeComponent->RegisterComponent();
		ASSERT_THAT(IsTrue(RuntimeComponent->IsRegistered(), TEXT("Activation component should register into the spawned world")));

		RuntimeComponent->Activate(true);
		ASSERT_THAT(IsTrue(RuntimeComponent->IsActive(), TEXT("Activation component should start active before script toggles it")));

		int32 TagResult = 0;
		ASSERT_THAT(IsTrue(ExecuteGeneratedIntEventOnGameThread(&Program, RuntimeComponent, VerifyTagBindingsFunction, TagResult), TEXT("VerifyTagBindings reflected call should execute on the game thread")));
		ASSERT_THAT(AreEqual(1, TagResult, TEXT("Tag compatibility probe should pass")));

		int32 DeactivateResult = 0;
		ASSERT_THAT(IsTrue(ExecuteGeneratedIntEventOnGameThread(&Program, RuntimeComponent, DeactivateSelfFunction, DeactivateResult), TEXT("DeactivateSelf reflected call should execute on the game thread")));
		ASSERT_THAT(AreEqual(1, DeactivateResult, TEXT("DeactivateSelf should report success")));
		ASSERT_THAT(IsFalse(RuntimeComponent->IsActive(), TEXT("Deactivate binding should clear the active state")));

		int32 ReactivateResult = 0;
		ASSERT_THAT(IsTrue(ExecuteGeneratedIntEventOnGameThread(&Program, RuntimeComponent, ReactivateSelfFunction, ReactivateResult), TEXT("ReactivateSelf reflected call should execute on the game thread")));
		ASSERT_THAT(AreEqual(1, ReactivateResult, TEXT("ReactivateSelf should report success")));

		ASSERT_THAT(IsTrue(RuntimeComponent->IsActive(), TEXT("Activate(true) binding should restore the active state")));
	}
};

TEST_CASE("AngelscriptBind.Game.NativeEngineBindingsCoverage.NativeActorMethods", "[Game][NativeEngineBindingsCoverage]")
{
	FBindFixture_RuntimeNativeEngineBindingsCoverageTests_NativeEngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NativeActorMethods();
}
TEST_CASE("AngelscriptBind.Game.NativeEngineBindingsCoverage.NativeComponentMethods", "[Game][NativeEngineBindingsCoverage]")
{
	FBindFixture_RuntimeNativeEngineBindingsCoverageTests_NativeEngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.NativeComponentMethods();
}
TEST_CASE("AngelscriptBind.Game.NativeEngineBindingsCoverage.ActorComponentFactoryContract", "[Game][NativeEngineBindingsCoverage]")
{
	FBindFixture_RuntimeNativeEngineBindingsCoverageTests_NativeEngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ActorComponentFactoryContract();
}
TEST_CASE("AngelscriptBind.Game.NativeEngineBindingsCoverage.PlayerControllerContract", "[Game][NativeEngineBindingsCoverage]")
{
	FBindFixture_RuntimeNativeEngineBindingsCoverageTests_NativeEngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.PlayerControllerContract();
}
TEST_CASE("AngelscriptBind.Game.NativeEngineBindingsCoverage.ComponentDestroy", "[Game][NativeEngineBindingsCoverage]")
{
	FBindFixture_RuntimeNativeEngineBindingsCoverageTests_NativeEngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ComponentDestroy();
}
TEST_CASE("AngelscriptBind.Game.NativeEngineBindingsCoverage.ComponentActivationAndTag", "[Game][NativeEngineBindingsCoverage]")
{
	FBindFixture_RuntimeNativeEngineBindingsCoverageTests_NativeEngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ComponentActivationAndTag();
}

#endif
