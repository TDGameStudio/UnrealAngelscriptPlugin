#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/EngineBaseTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/CoreNet.h"
#include "UObject/CoreNetTypes.h"
#include "UObject/FieldIterator.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeNetworkInheritanceTests
{
    struct FNativeAsserter
    {
        FAutomationTestBase& Test;
        explicit FNativeAsserter(FAutomationTestBase& InTest):Test(InTest){}
        template<typename T> bool IsNotNull(T* Value,const TCHAR* Message){return Test.TestNotNull(Message,Value);}
        bool IsTrue(bool Value,const TCHAR* Message){return Test.TestTrue(Message,Value);}
        template<typename T> bool AreEqual(T Expected,T Actual,const TCHAR* Message){return Test.TestEqual(Message,Actual,Expected);}
    };
	struct FNetworkInheritanceWorldFixture
	{
		TStrongObjectPtr<UGameInstance> Instance;
		UWorld* World = nullptr;
		bool Create()
		{
			if (!GEngine) return false;
			Instance.Reset(NewObject<UGameInstance>(GEngine));
			AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASRuntimeWorld_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
			World = Instance->GetWorld(); if (!World) return false;
			FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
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
			if (Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
			GEngine->ShutdownWorldNetDriver(World);
			World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
			World = nullptr; Instance.Reset();
		}
		~FNetworkInheritanceWorldFixture() { Destroy(); }
	};
    struct FNetworkInheritanceRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source,const TCHAR* Filename)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-network-inheritance")/Id);
            if(!Test.TestTrue(TEXT("Write retained networking source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNetworkInheritance_")+Id;
            Runtime.Start(Request);return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FNetworkInheritanceRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {
        return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;
    }
    UFunction* FindGeneratedFunction(UClass* OwnerClass,FName FuncName)
    {
        if(UASClass* ScriptClass=Cast<UASClass>(OwnerClass)){OwnerClass=ScriptClass->GetMostUpToDateClass();}
        return OwnerClass!=nullptr?OwnerClass->FindFunctionByName(FuncName):nullptr;
    }

    UClass* FindGeneratedClass(FNetworkInheritanceRuntime* Program,const TCHAR* Name)
    {
        return Program!=nullptr?Program->Runtime.FindScriptClass(Name):nullptr;
    }
    struct FNetworkActorSpawner
    {
        FNetworkInheritanceWorldFixture Fixture;
        bool Initialized=false;
        void InitializeGameSubsystems(){Initialized=Fixture.Create();}
    };
    AActor* SpawnScriptActor(FAutomationTestBase& Test,FNetworkActorSpawner& Spawner,UClass* Class)
    {
        if(!Test.TestTrue(TEXT("Real Game World initialized for retained Actor defaults"),Spawner.Initialized))return nullptr;
        return Class&&Class->IsChildOf(AActor::StaticClass())?Spawner.Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity):nullptr;
    }
}
namespace AngelscriptRuntimeNetworkInheritanceTests
{
	static const FName RpcModuleName(TEXT("ASCoverageNetworking_RPCMetadata"));
	static const FName ReplicationModuleName(TEXT("ASCoverageNetworking_ReplicationMetadata"));
	static const FName ActorConfigModuleName(TEXT("ASCoverageNetworking_ActorConfig"));

	static FName ResolveReplicatedPropertyName(const UClass* OwnerClass, const FLifetimeProperty& LifetimeProperty)
	{
		for (TFieldIterator<FProperty> It(OwnerClass); It; ++It)
		{
			if (It->RepIndex == LifetimeProperty.RepIndex)
			{
				return It->GetFName();
			}
		}

		return NAME_None;
	}

	static TSet<FName> CollectReplicatedPropertyNames(
		const UClass* OwnerClass,
		const TArray<FLifetimeProperty>& LifetimeProperties)
	{
		TSet<FName> PropertyNames;
		for (const FLifetimeProperty& LifetimeProperty : LifetimeProperties)
		{
			const FName PropertyName = ResolveReplicatedPropertyName(OwnerClass, LifetimeProperty);
			if (PropertyName != NAME_None)
			{
				PropertyNames.Add(PropertyName);
			}
		}

		return PropertyNames;
	}

	static UFunction* RequireGeneratedFunction(FAutomationTestBase& Test, UClass* OwnerClass, FName FunctionName)
	{
		FNativeAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(OwnerClass, TEXT("networking generated class should be available for function lookup")))
		{
			return nullptr;
		}

		UFunction* Function = FindGeneratedFunction(OwnerClass, FunctionName);
		(void)LocalAssert.IsNotNull(Function, *FString::Printf(TEXT("networking function '%s' should be generated"), *FunctionName.ToString()));
		return Function;
	}

	static FProperty* RequireGeneratedProperty(FAutomationTestBase& Test, UClass* OwnerClass, FName PropertyName)
	{
		FNativeAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(OwnerClass, TEXT("networking generated class should be available for property lookup")))
		{
			return nullptr;
		}

		FProperty* Property = FindFProperty<FProperty>(OwnerClass, PropertyName);
		(void)LocalAssert.IsNotNull(Property, *FString::Printf(TEXT("networking property '%s' should be generated"), *PropertyName.ToString()));
		return Property;
	}

	static void AssertNetFunctionFlags(
		FAutomationTestBase& Test,
		const UFunction* Function,
		const TCHAR* Context,
		EFunctionFlags RequiredEndpointFlag,
		bool bExpectedReliable,
		bool bExpectedValidate)
	{
		if (Function == nullptr)
		{
			return;
		}

		FNativeAsserter LocalAssert(Test);
		(void)LocalAssert.IsTrue(
			Function->HasAnyFunctionFlags(FUNC_Net),
			*FString::Printf(TEXT("%s should carry FUNC_Net"), Context));
		(void)LocalAssert.IsTrue(
			Function->HasAnyFunctionFlags(RequiredEndpointFlag),
			*FString::Printf(TEXT("%s should carry the expected RPC endpoint flag"), Context));
		(void)LocalAssert.AreEqual(
			bExpectedReliable,
			Function->HasAnyFunctionFlags(FUNC_NetReliable),
			*FString::Printf(TEXT("%s reliability flag should match declaration"), Context));
		(void)LocalAssert.AreEqual(
			bExpectedValidate,
			Function->HasAnyFunctionFlags(FUNC_NetValidate),
			*FString::Printf(TEXT("%s validation flag should match declaration"), Context));
	}
}

namespace AngelscriptRuntimeNetworkInheritanceTests
{
struct FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritance_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NetworkInheritance = FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritance_0;

	void InheritedReplicationLifetimeList()
	{
		FNetworkInheritanceRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_InheritedReplicationList"));

		UClass* ParentClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingInheritedReplicationList.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingReplicationParent : AActor
			{
				ACoverageNetworkingReplicationParent()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				int ParentReplicatedValue = 11;

				UPROPERTY(ReplicatedUsing=OnRep_ParentTrackedValue)
				int ParentTrackedValue = 12;

				UFUNCTION()
				void OnRep_ParentTrackedValue()
				{
				}
			}

			UCLASS()
			class ACoverageNetworkingReplicationChild : ACoverageNetworkingReplicationParent
			{
				UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
				int ChildOwnerOnlyValue = 21;

				UPROPERTY(ReplicatedUsing=OnRep_ChildTrackedValue, ReplicationCondition=SkipOwner)
				int ChildTrackedValue = 22;

				UFUNCTION()
				void OnRep_ChildTrackedValue()
				{
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingReplicationParent"));
		ASSERT_THAT(IsNotNull(ParentClass, TEXT("inherited replication parent actor should compile")));
		if (ParentClass == nullptr)
		{
			return;
		}

		UClass* ChildClass = FindGeneratedClass(&Engine, TEXT("ACoverageNetworkingReplicationChild"));
		ASSERT_THAT(IsNotNull(ChildClass, TEXT("inherited replication child actor should compile")));
		if (ChildClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(ParentClass, ChildClass->GetSuperClass(),
			TEXT("child replication class should preserve the script parent class")));

		using namespace AngelscriptRuntimeNetworkInheritanceTests;
		FProperty* ParentReplicatedValue = RequireGeneratedProperty(*TestRunner, ChildClass, TEXT("ParentReplicatedValue"));
		FProperty* ParentTrackedValue = RequireGeneratedProperty(*TestRunner, ChildClass, TEXT("ParentTrackedValue"));
		FProperty* ChildOwnerOnlyValue = RequireGeneratedProperty(*TestRunner, ChildClass, TEXT("ChildOwnerOnlyValue"));
		FProperty* ChildTrackedValue = RequireGeneratedProperty(*TestRunner, ChildClass, TEXT("ChildTrackedValue"));
		ASSERT_THAT(IsNotNull(ParentReplicatedValue, TEXT("inherited unconditional property should be visible on child")));
		ASSERT_THAT(IsNotNull(ParentTrackedValue, TEXT("inherited RepNotify property should be visible on child")));
		ASSERT_THAT(IsNotNull(ChildOwnerOnlyValue, TEXT("child OwnerOnly property should be generated")));
		ASSERT_THAT(IsNotNull(ChildTrackedValue, TEXT("child RepNotify property should be generated")));
		if (ParentReplicatedValue == nullptr
			|| ParentTrackedValue == nullptr
			|| ChildOwnerOnlyValue == nullptr
			|| ChildTrackedValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(COND_None,
			ParentReplicatedValue->GetBlueprintReplicationCondition(),
			TEXT("inherited unconditional property should preserve COND_None")));
		ASSERT_THAT(IsTrue(ParentTrackedValue->HasAnyPropertyFlags(CPF_RepNotify),
			TEXT("inherited RepNotify property should keep CPF_RepNotify on the child surface")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_ParentTrackedValue")),
			ParentTrackedValue->RepNotifyFunc,
			TEXT("inherited RepNotify property should preserve the parent callback name")));
		ASSERT_THAT(AreEqual(COND_OwnerOnly,
			ChildOwnerOnlyValue->GetBlueprintReplicationCondition(),
			TEXT("child replicated property should preserve COND_OwnerOnly")));
		ASSERT_THAT(IsTrue(ChildTrackedValue->HasAnyPropertyFlags(CPF_RepNotify),
			TEXT("child RepNotify property should carry CPF_RepNotify")));
		ASSERT_THAT(AreEqual(COND_SkipOwner,
			ChildTrackedValue->GetBlueprintReplicationCondition(),
			TEXT("child RepNotify property should preserve COND_SkipOwner")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_ChildTrackedValue")),
			ChildTrackedValue->RepNotifyFunc,
			TEXT("child RepNotify property should preserve the child callback name")));

		UASClass* ChildASClass = Cast<UASClass>(ChildClass);
		ASSERT_THAT(IsNotNull(ChildASClass, TEXT("inherited replication child should be backed by UASClass")));
		if (ChildASClass == nullptr)
		{
			return;
		}

		TArray<FLifetimeProperty> LifetimeProperties;
		ChildASClass->GetLifetimeScriptReplicationList(LifetimeProperties);
		const TSet<FName> LifetimePropertyNames = CollectReplicatedPropertyNames(ChildClass, LifetimeProperties);

		ASSERT_THAT(AreEqual(4, LifetimeProperties.Num(),
			TEXT("child lifetime replication list should include inherited and direct replicated properties")));
		ASSERT_THAT(AreEqual(4, LifetimePropertyNames.Num(),
			TEXT("child lifetime replication entries should resolve to unique names")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("ParentReplicatedValue"))),
			TEXT("child lifetime list should include inherited unconditional property")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("ParentTrackedValue"))),
			TEXT("child lifetime list should include inherited RepNotify property")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("ChildOwnerOnlyValue"))),
			TEXT("child lifetime list should include direct OwnerOnly property")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("ChildTrackedValue"))),
			TEXT("child lifetime list should include direct RepNotify property")));
        TestRunner->AddInfo(TEXT("Retained networking inheritance/defaults: InheritedReplicationLifetimeList assertions=21 scripts=1"));
	}


	void ActorReplicationDefaults()
	{
		FNetworkInheritanceRuntime Engine;

		static const FName ModuleName(AngelscriptRuntimeNetworkInheritanceTests::ActorConfigModuleName);

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingActorConfig.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingConfigActor : AActor
			{
				ACoverageNetworkingConfigActor()
				{
					SetReplicates(true);
					SetReplicateMovement(true);
				}

				UPROPERTY(Replicated)
				int Health = 100;
			}
			)AS"),
			TEXT("ACoverageNetworkingConfigActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking actor config class should compile")));

		AActor* DefaultActor = ScriptClass != nullptr ? Cast<AActor>(ScriptClass->GetDefaultObject()) : nullptr;
		ASSERT_THAT(IsNotNull(DefaultActor, TEXT("networking actor config CDO should be an actor")));
		if (DefaultActor == nullptr)
		{
			return;
		}

		// The historical CDO boundary is deferred by the user; the new Runtime also applies
		// method defaults to script CDOs after UE property initialization. These original assertions check instances.
		FNetworkActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* ScriptActor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptActor, TEXT("networking actor config instance should spawn")));
		if (ScriptActor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ScriptActor->GetIsReplicated(),
			TEXT("default SetReplicates(true) should enable replication on spawned actors")));
		ASSERT_THAT(IsTrue(ScriptActor->IsReplicatingMovement(),
			TEXT("default SetReplicateMovement(true) should enable movement replication on spawned actors")));

		FProperty* HealthProperty = AngelscriptRuntimeNetworkInheritanceTests::RequireGeneratedProperty(*TestRunner, ScriptClass, TEXT("Health"));
		ASSERT_THAT(IsTrue(HealthProperty != nullptr && HealthProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("actor config replicated property should carry CPF_Net")));
        TestRunner->AddInfo(TEXT("Retained networking inheritance/defaults: ActorReplicationDefaults assertions=6 scripts=1"));
	}


};

TEST_CASE("AngelscriptBind.Game.NetworkInheritance.InheritedReplicationLifetimeList", "[Game][NetworkInheritance]")
{
	FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritance_0 FixtureInstance;
	FixtureInstance.InheritedReplicationLifetimeList();
}
TEST_CASE("AngelscriptBind.Game.NetworkInheritance.ActorReplicationDefaults", "[Game][NetworkInheritance]")
{
	FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritance_0 FixtureInstance;
	FixtureInstance.ActorReplicationDefaults();
}

    static const TCHAR* RetainedInheritedActorSource=TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingReplicationParent : AActor
			{
				ACoverageNetworkingReplicationParent()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				int ParentReplicatedValue = 11;

				UPROPERTY(ReplicatedUsing=OnRep_ParentTrackedValue)
				int ParentTrackedValue = 12;

				UFUNCTION()
				void OnRep_ParentTrackedValue()
				{
				}
			}

			UCLASS()
			class ACoverageNetworkingReplicationChild : ACoverageNetworkingReplicationParent
			{
				UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
				int ChildOwnerOnlyValue = 21;

				UPROPERTY(ReplicatedUsing=OnRep_ChildTrackedValue, ReplicationCondition=SkipOwner)
				int ChildTrackedValue = 22;

				UFUNCTION()
				void OnRep_ChildTrackedValue()
				{
				}
			}
			)AS");
    static const TCHAR* RetainedActorDefaultsSource=TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingConfigActor : AActor
			{
				ACoverageNetworkingConfigActor()
				{
					SetReplicates(true);
					SetReplicateMovement(true);
				}

				UPROPERTY(Replicated)
				int Health = 100;
			}
			)AS");
struct FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritanceControls_1 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NetworkInheritanceControls = FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritanceControls_1;

    void NativeInheritedActorListsResolveParentAndChildFieldsWithExactConditions()
    {
        FNetworkInheritanceRuntime Program;ASSERT_THAT(IsTrue(Program.Start(*TestRunner,RetainedInheritedActorSource,TEXT("InheritedNativeActorProbe.as"))));
        UClass* Parent=Program.Runtime.FindScriptClass(TEXT("ACoverageNetworkingReplicationParent"));ASSERT_THAT(IsNotNull(Parent));
        UClass* Child=Program.Runtime.FindScriptClass(TEXT("ACoverageNetworkingReplicationChild"));ASSERT_THAT(IsNotNull(Child));ASSERT_THAT(AreEqual(Parent,Child->GetSuperClass()));
        UObject* Cdo=Child->GetDefaultObject();ASSERT_THAT(IsNotNull(Cdo));
        FNetworkInheritanceWorldFixture World;ASSERT_THAT(IsTrue(World.Create()));
        AActor* Actor=World.World->SpawnActor<AActor>(Child,FTransform::Identity);ASSERT_THAT(IsNotNull(Actor));ASSERT_THAT(IsTrue(Actor->GetIsReplicated()));
        TArray<FLifetimeProperty> CdoLifetime,InstanceLifetime;
        Cdo->GetLifetimeReplicatedProps(CdoLifetime);Actor->GetLifetimeReplicatedProps(InstanceLifetime);
        ASSERT_THAT(AreEqual(14,CdoLifetime.Num()));ASSERT_THAT(AreEqual(14,InstanceLifetime.Num()));
        const TCHAR* Names[]={TEXT("ParentReplicatedValue"),TEXT("ParentTrackedValue"),TEXT("ChildOwnerOnlyValue"),TEXT("ChildTrackedValue")};
        const ELifetimeCondition Conditions[]={COND_None,COND_None,COND_OwnerOnly,COND_SkipOwner};const int32 Values[]={11,12,21,22};
        for(int32 DiagnosticIndex=0;DiagnosticIndex<UE_ARRAY_COUNT(Names);++DiagnosticIndex)
        {
            FIntProperty* DiagnosticProperty=FindFProperty<FIntProperty>(Child,Names[DiagnosticIndex]);
            if(DiagnosticProperty)
            {
                TestRunner->AddInfo(FString::Printf(TEXT("Inherited default observation: field=%s owner=%s cdo=%d instance=%d expected=%d"),Names[DiagnosticIndex],*DiagnosticProperty->GetOwnerClass()->GetName(),DiagnosticProperty->GetPropertyValue_InContainer(Cdo),DiagnosticProperty->GetPropertyValue_InContainer(Actor),Values[DiagnosticIndex]));
            }
        }
        UASClass* DiagnosticClass=Cast<UASClass>(Child);
        asIScriptFunction* DiagnosticConstructor=DiagnosticClass?DiagnosticClass->ConstructFunction:nullptr;
        asUINT DiagnosticBytecodeLength=0;
        if(DiagnosticConstructor)DiagnosticConstructor->GetByteCode(&DiagnosticBytecodeLength);
        TestRunner->AddInfo(FString::Printf(TEXT("Inherited constructor observation: constructor=%s exactScriptOwner=%d bytecodeDwords=%u"),DiagnosticConstructor?UTF8_TO_TCHAR(DiagnosticConstructor->GetDeclaration()):TEXT("none"),DiagnosticConstructor&&DiagnosticConstructor->GetObjectType()==DiagnosticClass->ScriptTypePtr,DiagnosticBytecodeLength));
        TSet<int32> Indices;int32 CdoMatches=0,InstanceMatches=0;
        for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        {
            FIntProperty* Property=FindFProperty<FIntProperty>(Child,Names[Index]);ASSERT_THAT(IsNotNull(Property));
            ASSERT_THAT(AreEqual(Index<2?Parent:Child,Property->GetOwnerClass()));
            ASSERT_THAT(IsTrue(Child->ClassReps.IsValidIndex(Property->RepIndex)&&Child->ClassReps[Property->RepIndex].Property==Property));
            ASSERT_THAT(IsFalse(Indices.Contains(Property->RepIndex)));Indices.Add(Property->RepIndex);
            const FLifetimeProperty* CdoEntry=CdoLifetime.FindByPredicate([&](const FLifetimeProperty& Entry){return Entry.RepIndex==Property->RepIndex;});
            const FLifetimeProperty* InstanceEntry=InstanceLifetime.FindByPredicate([&](const FLifetimeProperty& Entry){return Entry.RepIndex==Property->RepIndex;});
            ASSERT_THAT(IsTrue(CdoEntry&&CdoEntry->Condition==Conditions[Index]));++CdoMatches;
            ASSERT_THAT(IsTrue(InstanceEntry&&InstanceEntry->Condition==Conditions[Index]));++InstanceMatches;
            ASSERT_THAT(AreEqual(Values[Index],Property->GetPropertyValue_InContainer(Actor)));
        }
        ASSERT_THAT(AreEqual(4,Indices.Num()));ASSERT_THAT(AreEqual(4,CdoMatches));ASSERT_THAT(AreEqual(4,InstanceMatches));
        TestRunner->AddInfo(TEXT("Inherited Actor lifetime: nativeCdo=14 nativeInstance=14 exactScriptFields=4 parentFields=2 childFields=2 uniqueIndices=4 conditions=1 instanceDefaults=4 inheritedReplicationEnabled=1 realWorld=1"));
    }
    void InheritedComponentCdoAndWorldInstanceKeepDeclarationDefaults()
    {
        FNetworkInheritanceRuntime Program;
        ASSERT_THAT(IsTrue(Program.Start(*TestRunner,TEXT(R"AS(
class UInheritedNetworkComponentParent : UActorComponent
{
    UPROPERTY() int ParentValue=31;
}
class UInheritedNetworkComponentChild : UInheritedNetworkComponentParent
{
    UPROPERTY() int ChildValue=41;
    UPROPERTY() int ChildFollowing=ChildValue+1;
}
)AS"),TEXT("InheritedComponentDefaults.as"))));
        UClass* Parent=Program.Runtime.FindScriptClass(TEXT("UInheritedNetworkComponentParent"));ASSERT_THAT(IsNotNull(Parent));
        UClass* Child=Program.Runtime.FindScriptClass(TEXT("UInheritedNetworkComponentChild"));ASSERT_THAT(IsNotNull(Child));
        UActorComponent* Cdo=Cast<UActorComponent>(Child->GetDefaultObject());ASSERT_THAT(IsNotNull(Cdo));
        FNetworkInheritanceWorldFixture World;ASSERT_THAT(IsTrue(World.Create()));
        AActor* Owner=World.World->SpawnActor<AActor>();ASSERT_THAT(IsNotNull(Owner));
        UActorComponent* Component=NewObject<UActorComponent>(Owner,Child);ASSERT_THAT(IsNotNull(Component));
        Owner->AddInstanceComponent(Component);Component->RegisterComponent();
        ASSERT_THAT(IsTrue(Component->IsRegistered()));ASSERT_THAT(AreEqual(World.World,Component->GetWorld()));
        const TCHAR* Names[]={TEXT("ParentValue"),TEXT("ChildValue"),TEXT("ChildFollowing")};
        const int32 Expected[]={31,41,42};
        for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        {
            FIntProperty* Property=FindFProperty<FIntProperty>(Child,Names[Index]);ASSERT_THAT(IsNotNull(Property));
            TestRunner->AddInfo(FString::Printf(TEXT("Inherited component observation: field=%s cdo=%d instance=%d expected=%d offset=%d parentPropertiesSize=%d parentContainerSize=%d"),Names[Index],Property->GetPropertyValue_InContainer(Cdo),Property->GetPropertyValue_InContainer(Component),Expected[Index],Property->GetOffset_ForInternal(),Parent->GetPropertiesSize(),CastChecked<UASClass>(Parent)->GetContainerSize()));
        }
        for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        {
            FIntProperty* Property=FindFProperty<FIntProperty>(Child,Names[Index]);
            ASSERT_THAT(AreEqual(Expected[Index],Property->GetPropertyValue_InContainer(Cdo)));
            ASSERT_THAT(AreEqual(Expected[Index],Property->GetPropertyValue_InContainer(Component)));
        }
        TestRunner->AddInfo(TEXT("Inherited component defaults: parent=31 child=41 following=42 exactCdoAndWorldInstance=1 registered=1"));
    }
    void NativeParentContainerBoundsExcludeChildDeclaredFields()
    {
        const FString Source=FString(RetainedInheritedActorSource)+TEXT(R"AS(
class UParentBoundaryComponent : UActorComponent
{
    UPROPERTY() int ParentValue=31;
}
class UChildBoundaryComponent : UParentBoundaryComponent
{
    UPROPERTY() int ChildValue=41;
    UPROPERTY() int FollowingValue=ChildValue+1;
}
)AS");
        FNetworkInheritanceRuntime Program;ASSERT_THAT(IsTrue(Program.Start(*TestRunner,Source,TEXT("NativeParentContainerBoundary.as"))));
        struct FBoundaryCase {const TCHAR* Kind;const TCHAR* Parent;const TCHAR* Child;const TCHAR* ParentField;const TCHAR* ChildFields[2];};
        const FBoundaryCase Cases[]={
            {TEXT("Actor"),TEXT("ACoverageNetworkingReplicationParent"),TEXT("ACoverageNetworkingReplicationChild"),TEXT("ParentTrackedValue"),{TEXT("ChildOwnerOnlyValue"),TEXT("ChildTrackedValue")}},
            {TEXT("Component"),TEXT("UParentBoundaryComponent"),TEXT("UChildBoundaryComponent"),TEXT("ParentValue"),{TEXT("ChildValue"),TEXT("FollowingValue")}}
        };
        struct FProbe {FIntProperty* Property;UASClass* Parent;UASClass* Child;};TArray<FProbe> Probes;
        for(const FBoundaryCase& Entry:Cases)
        {
            UASClass* Parent=Cast<UASClass>(Program.Runtime.FindScriptClass(Entry.Parent));
            UASClass* Child=Cast<UASClass>(Program.Runtime.FindScriptClass(Entry.Child));
            ASSERT_THAT(IsNotNull(Parent));ASSERT_THAT(IsNotNull(Child));ASSERT_THAT(AreEqual(static_cast<UClass*>(Parent),Child->GetSuperClass()));
            FIntProperty* ParentProperty=FindFProperty<FIntProperty>(Parent,Entry.ParentField);ASSERT_THAT(IsNotNull(ParentProperty));
            ASSERT_THAT(IsTrue(ParentProperty->IsInContainer(Parent)));ASSERT_THAT(IsTrue(ParentProperty->IsInContainer(Child)));
            for(const TCHAR* Field:Entry.ChildFields)
            {
                FIntProperty* Property=FindFProperty<FIntProperty>(Child,Field);ASSERT_THAT(IsNotNull(Property));
                ASSERT_THAT(AreEqual(static_cast<UClass*>(Child),Property->GetOwnerClass()));
                TestRunner->AddInfo(FString::Printf(TEXT("Native parent boundary observation: kind=%s field=%s offset=%d size=%d parentReflectionSize=%d parentContainerSize=%d inNativeParent=%d inActualParent=%d inChild=%d"),Entry.Kind,Field,Property->GetOffset_ForInternal(),Property->GetSize(),Parent->GetPropertiesSize(),Parent->GetContainerSize(),Property->IsInContainer(Parent),Property->IsInContainer(Parent->GetContainerSize()),Property->IsInContainer(Child)));
                Probes.Add({Property,Parent,Child});
            }
        }
        ASSERT_THAT(AreEqual(4,Probes.Num()));
        for(const FProbe& Probe:Probes)
        {
            ASSERT_THAT(IsTrue(Probe.Property->IsInContainer(Probe.Child)));
            ASSERT_THAT(IsFalse(Probe.Property->IsInContainer(Probe.Parent->GetContainerSize())));
            ASSERT_THAT(IsFalse(Probe.Property->IsInContainer(Probe.Parent),TEXT("UE must not copy child-owned fields from a parent CDO")));
        }
        TestRunner->AddInfo(TEXT("Native parent boundaries: actorChildFields=2 componentChildFields=2 nativeParentContainsChild=0 ownChildContainsFields=1 constructorPolicyChanged=0"));
    }
    void ScriptMethodDefaultsMatchNativeActorSettersAtTheInstanceBoundary()
    {
        FNetworkInheritanceRuntime Program;ASSERT_THAT(IsTrue(Program.Start(*TestRunner,RetainedActorDefaultsSource,TEXT("ActorDefaultsNativeOracle.as"))));
        UClass* Class=Program.Runtime.FindScriptClass(TEXT("ACoverageNetworkingConfigActor"));ASSERT_THAT(IsNotNull(Class));
        AActor* ScriptCdo=Cast<AActor>(Class->GetDefaultObject());ASSERT_THAT(IsNotNull(ScriptCdo));
        const AActor* NativeCdo=GetDefault<AActor>();ASSERT_THAT(IsNotNull(NativeCdo));
        ASSERT_THAT(IsTrue(ScriptCdo->GetIsReplicated(), TEXT("Script CDO replication defaults follow UE property initialization")));
        ASSERT_THAT(IsTrue(ScriptCdo->IsReplicatingMovement(), TEXT("Script CDO movement defaults follow UE property initialization")));
        FNetworkInheritanceWorldFixture World;ASSERT_THAT(IsTrue(World.Create()));
        AActor* Script=World.World->SpawnActor<AActor>(Class,FTransform::Identity);ASSERT_THAT(IsNotNull(Script));
        AActor* Native=World.World->SpawnActor<AActor>();ASSERT_THAT(IsNotNull(Native));Native->SetReplicates(true);Native->SetReplicateMovement(true);
        ASSERT_THAT(IsTrue(Script->GetIsReplicated()));ASSERT_THAT(IsTrue(Script->IsReplicatingMovement()));
        ASSERT_THAT(AreEqual(Native->GetIsReplicated(),Script->GetIsReplicated()));ASSERT_THAT(AreEqual(Native->IsReplicatingMovement(),Script->IsReplicatingMovement()));
        ASSERT_THAT(AreEqual(Native->GetLocalRole(),Script->GetLocalRole()));ASSERT_THAT(AreEqual(Native->GetRemoteRole(),Script->GetRemoteRole()));
        FIntProperty* Health=FindFProperty<FIntProperty>(Class,TEXT("Health"));ASSERT_THAT(IsNotNull(Health));ASSERT_THAT(AreEqual(100,Health->GetPropertyValue_InContainer(Script)));
        TestRunner->AddInfo(TEXT("Actor default native oracle: realWorld=1 cdoUsesScriptDefaults=1 instanceReplication=1 movementReplication=1 nativeSettersMatch=1 localAndRemoteRolesMatch=1 health=100"));
    }
};

TEST_CASE("AngelscriptBind.Game.NetworkInheritanceControls.NativeInheritedActorListsResolveParentAndChildFieldsWithExactConditions", "[Game][NetworkInheritanceControls]")
{
	FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritanceControls_1 FixtureInstance;
	FixtureInstance.NativeInheritedActorListsResolveParentAndChildFieldsWithExactConditions();
}
TEST_CASE("AngelscriptBind.Game.NetworkInheritanceControls.InheritedComponentCdoAndWorldInstanceKeepDeclarationDefaults", "[Game][NetworkInheritanceControls]")
{
	FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritanceControls_1 FixtureInstance;
	FixtureInstance.InheritedComponentCdoAndWorldInstanceKeepDeclarationDefaults();
}
TEST_CASE("AngelscriptBind.Game.NetworkInheritanceControls.NativeParentContainerBoundsExcludeChildDeclaredFields", "[Game][NetworkInheritanceControls]")
{
	FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritanceControls_1 FixtureInstance;
	FixtureInstance.NativeParentContainerBoundsExcludeChildDeclaredFields();
}
TEST_CASE("AngelscriptBind.Game.NetworkInheritanceControls.ScriptMethodDefaultsMatchNativeActorSettersAtTheInstanceBoundary", "[Game][NetworkInheritanceControls]")
{
	FBindFixture_RuntimeNetworkInheritanceTests_NetworkInheritanceControls_1 FixtureInstance;
	FixtureInstance.ScriptMethodDefaultsMatchNativeActorSettersAtTheInstanceBoundary();
}

}
#endif
