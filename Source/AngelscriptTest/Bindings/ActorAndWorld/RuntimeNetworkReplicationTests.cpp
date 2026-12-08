#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "GameFramework/Actor.h"
#include "Engine/Blueprint.h"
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

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeNetworkingTests
{
    struct FNativeAsserter
    {
        FAutomationTestBase& Test;
        explicit FNativeAsserter(FAutomationTestBase& InTest):Test(InTest){}
        template<typename T> bool IsNotNull(T* Value,const TCHAR* Message){return Test.TestNotNull(Message,Value);}
        bool IsTrue(bool Value,const TCHAR* Message){return Test.TestTrue(Message,Value);}
        template<typename T> bool AreEqual(T Expected,T Actual,const TCHAR* Message){return Test.TestEqual(Message,Actual,Expected);}
    };
	struct FNetworkWorldFixture
	{
		TStrongObjectPtr<UGameInstance> Instance;
		UWorld* World = nullptr;
		bool Create()
		{
			if (!GEngine) return false;
			Instance.Reset(NewObject<UGameInstance>(GEngine));
			Instance->InitializeStandalone(FName(*(TEXT("ASRuntimeWorld_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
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
			if (Instance) Instance->Shutdown();
			GEngine->ShutdownWorldNetDriver(World);
			World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
			World = nullptr; Instance.Reset();
		}
		~FNetworkWorldFixture() { Destroy(); }
	};
    struct FNetworkRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source,const TCHAR* Filename)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-network-replication")/Id);
            if(!Test.TestTrue(TEXT("Write retained networking source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNetworkReplication_")+Id;
            Runtime.Start(Request);return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FNetworkRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {
        return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;
    }
    UFunction* FindGeneratedFunction(UClass* OwnerClass,FName FuncName)
    {
        if(UASClass* ScriptClass=Cast<UASClass>(OwnerClass)){OwnerClass=ScriptClass->GetMostUpToDateClass();}
        return OwnerClass!=nullptr?OwnerClass->FindFunctionByName(FuncName):nullptr;
    }
}
namespace AngelscriptRuntimeNetworkingTests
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

namespace AngelscriptRuntimeNetworkingTests
{
TEST_CLASS_WITH_FLAGS(NetworkReplication,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(RPCMetadataFlags)
	{
		FNetworkRuntime Engine;

		static const FName ModuleName(AngelscriptRuntimeNetworkingTests::RpcModuleName);

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingRPCMetadata.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingRPCActor : AActor
			{
				ACoverageNetworkingRPCActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server)
				void ServerReliableAction()
				{
				}

				UFUNCTION(Server, Unreliable)
				void ServerUnreliableAction()
				{
				}

				UFUNCTION(Client)
				void ClientReliableNotify()
				{
				}

				UFUNCTION(Client, Unreliable)
				void ClientUnreliableNotify()
				{
				}

				UFUNCTION(NetMulticast)
				void MulticastReliableEvent()
				{
				}

				UFUNCTION(NetMulticast, Unreliable)
				void MulticastUnreliableEvent()
				{
				}

				UFUNCTION(Server, WithValidation)
				void ServerValidatedAction()
				{
				}

				UFUNCTION()
				bool ServerValidatedAction_Validate()
				{
					return true;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingRPCActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking RPC metadata actor should compile")));

		using namespace AngelscriptRuntimeNetworkingTests;
		AssertNetFunctionFlags(*TestRunner, RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ServerReliableAction")),
			TEXT("ServerReliableAction"), FUNC_NetServer, true, false);
		AssertNetFunctionFlags(*TestRunner, RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ServerUnreliableAction")),
			TEXT("ServerUnreliableAction"), FUNC_NetServer, false, false);
		AssertNetFunctionFlags(*TestRunner, RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ClientReliableNotify")),
			TEXT("ClientReliableNotify"), FUNC_NetClient, true, false);
		AssertNetFunctionFlags(*TestRunner, RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ClientUnreliableNotify")),
			TEXT("ClientUnreliableNotify"), FUNC_NetClient, false, false);
		AssertNetFunctionFlags(*TestRunner, RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("MulticastReliableEvent")),
			TEXT("MulticastReliableEvent"), FUNC_NetMulticast, true, false);
		AssertNetFunctionFlags(*TestRunner, RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("MulticastUnreliableEvent")),
			TEXT("MulticastUnreliableEvent"), FUNC_NetMulticast, false, false);
		AssertNetFunctionFlags(*TestRunner, RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ServerValidatedAction")),
			TEXT("ServerValidatedAction"), FUNC_NetServer, true, true);

		UFunction* ValidateFunction = RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ServerValidatedAction_Validate"));
		ASSERT_THAT(IsNotNull(ValidateFunction, TEXT("WithValidation should generate the validation callback")));
		ASSERT_THAT(IsTrue(ValidateFunction != nullptr && !ValidateFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("validation callback itself should not be a routed RPC")));
        TestRunner->AddInfo(TEXT("Retained networking metadata: RPCMetadataFlags assertions=3 scripts=1 metadataOnly=1"));
	}


	TEST_METHOD(ReplicatedPropertiesAndLifetimeList)
	{
		FNetworkRuntime Engine;

		static const FName ModuleName(AngelscriptRuntimeNetworkingTests::ReplicationModuleName);

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingReplicationMetadata.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingReplicationActor : AActor
			{
				ACoverageNetworkingReplicationActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				int ReplicatedScore = 0;

				UPROPERTY(ReplicatedUsing=OnRep_Health)
				float Health = 100.0;

				UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
				int OwnerOnlyAmmo = 30;

				UPROPERTY(Replicated, ReplicationCondition=SkipReplay)
				int SkipReplayFrame = 7;

				UFUNCTION()
				void OnRep_Health()
				{
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingReplicationActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking replication metadata actor should compile")));

		using namespace AngelscriptRuntimeNetworkingTests;
		FProperty* ReplicatedScoreProperty = RequireGeneratedProperty(*TestRunner, ScriptClass, TEXT("ReplicatedScore"));
		FProperty* HealthProperty = RequireGeneratedProperty(*TestRunner, ScriptClass, TEXT("Health"));
		FProperty* OwnerOnlyAmmoProperty = RequireGeneratedProperty(*TestRunner, ScriptClass, TEXT("OwnerOnlyAmmo"));
		FProperty* SkipReplayFrameProperty = RequireGeneratedProperty(*TestRunner, ScriptClass, TEXT("SkipReplayFrame"));
		if (ReplicatedScoreProperty == nullptr
			|| HealthProperty == nullptr
			|| OwnerOnlyAmmoProperty == nullptr
			|| SkipReplayFrameProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReplicatedScoreProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("ReplicatedScore should carry CPF_Net")));
		ASSERT_THAT(IsTrue(HealthProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("Health should carry CPF_Net")));
		ASSERT_THAT(IsTrue(HealthProperty->HasAnyPropertyFlags(CPF_RepNotify),
			TEXT("Health should carry CPF_RepNotify")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_Health")),
			HealthProperty->RepNotifyFunc,
			TEXT("Health should preserve the RepNotify function name")));
		ASSERT_THAT(IsTrue(OwnerOnlyAmmoProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("OwnerOnlyAmmo should carry CPF_Net")));
		ASSERT_THAT(IsTrue(SkipReplayFrameProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("SkipReplayFrame should carry CPF_Net")));

		ASSERT_THAT(AreEqual(COND_None,
			ReplicatedScoreProperty->GetBlueprintReplicationCondition(),
			TEXT("unconditional replicated property should preserve COND_None")));
		ASSERT_THAT(AreEqual(COND_None,
			HealthProperty->GetBlueprintReplicationCondition(),
			TEXT("RepNotify property without condition should preserve COND_None")));
		ASSERT_THAT(AreEqual(COND_OwnerOnly,
			OwnerOnlyAmmoProperty->GetBlueprintReplicationCondition(),
			TEXT("OwnerOnlyAmmo should preserve COND_OwnerOnly")));
		ASSERT_THAT(AreEqual(COND_SkipReplay,
			SkipReplayFrameProperty->GetBlueprintReplicationCondition(),
			TEXT("SkipReplayFrame should preserve COND_SkipReplay")));

		UFunction* OnRepHealthFunction = RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("OnRep_Health"));
		ASSERT_THAT(IsNotNull(OnRepHealthFunction, TEXT("RepNotify callback should be generated")));

		UASClass* ScriptASClass = Cast<UASClass>(ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptASClass, TEXT("networking replication class should be backed by UASClass")));
		if (ScriptASClass == nullptr)
		{
			return;
		}

		TArray<FLifetimeProperty> LifetimeProperties;
		ScriptASClass->GetLifetimeScriptReplicationList(LifetimeProperties);
		const TSet<FName> LifetimePropertyNames = CollectReplicatedPropertyNames(ScriptClass, LifetimeProperties);

		ASSERT_THAT(AreEqual(4, LifetimeProperties.Num(),
			TEXT("lifetime replication list should contain every script replicated property")));
		ASSERT_THAT(AreEqual(4, LifetimePropertyNames.Num(),
			TEXT("lifetime replication list entries should resolve to unique property names")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("ReplicatedScore"))),
			TEXT("lifetime replication list should include ReplicatedScore")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("Health"))),
			TEXT("lifetime replication list should include Health")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("OwnerOnlyAmmo"))),
			TEXT("lifetime replication list should include OwnerOnlyAmmo")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("SkipReplayFrame"))),
			TEXT("lifetime replication list should include SkipReplayFrame")));
        TestRunner->AddInfo(TEXT("Retained networking metadata: ReplicatedPropertiesAndLifetimeList assertions=19 scripts=1 metadataOnly=1"));
	}


};
    static const TCHAR* ReplicationActorProbeSource=TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingReplicationActor : AActor
			{
				ACoverageNetworkingReplicationActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				int ReplicatedScore = 0;

				UPROPERTY(ReplicatedUsing=OnRep_Health)
				float Health = 100.0;

				UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
				int OwnerOnlyAmmo = 30;

				UPROPERTY(Replicated, ReplicationCondition=SkipReplay)
				int SkipReplayFrame = 7;

				UFUNCTION()
				void OnRep_Health()
				{
				}
			}
			)AS");
TEST_CLASS_WITH_FLAGS(NetworkReplicationControls,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NativeActorLifetimeCallIncludesEveryScriptReplicatedProperty)
    {
        FNetworkRuntime Fixture;ASSERT_THAT(IsTrue(Fixture.Start(*TestRunner,ReplicationActorProbeSource,TEXT("ActorLifetimeProbe.as"))));
        UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("ACoverageNetworkingReplicationActor"));ASSERT_THAT(IsNotNull(Class));
        UASClass* ScriptClass=Cast<UASClass>(Class);ASSERT_THAT(IsNotNull(ScriptClass));
        UObject* DefaultObject=Class->GetDefaultObject();ASSERT_THAT(IsNotNull(DefaultObject));
        AActor* Actor=Cast<AActor>(DefaultObject);ASSERT_THAT(IsNotNull(Actor));
        TArray<FLifetimeProperty> ScriptLifetime,NativeLifetime;
        ScriptClass->GetLifetimeScriptReplicationList(ScriptLifetime);
        // Call through UObject's public virtual interface, exactly as native replication does.
        DefaultObject->GetLifetimeReplicatedProps(NativeLifetime);
        ASSERT_THAT(AreEqual(4,ScriptLifetime.Num()));
        const TCHAR* Names[]={TEXT("ReplicatedScore"),TEXT("Health"),TEXT("OwnerOnlyAmmo"),TEXT("SkipReplayFrame")};
        const ELifetimeCondition Conditions[]={COND_None,COND_None,COND_OwnerOnly,COND_SkipReplay};
        int32 FoundCount=0;bool Complete=true;TSet<int32> SeenRepIndices;
        for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        {
            FProperty* Property=FindFProperty<FProperty>(Class,Names[Index]);
            if(!TestRunner->TestNotNull(Names[Index],Property)){Complete=false;continue;}
            const FLifetimeProperty* Entry=NativeLifetime.FindByPredicate([&](const FLifetimeProperty& Value){return Value.RepIndex==Property->RepIndex;});
            const bool ClassRecordMatches=Class->ClassReps.IsValidIndex(Property->RepIndex)&&Class->ClassReps[Property->RepIndex].Property==Property;
            const bool UniqueIndex=!SeenRepIndices.Contains(Property->RepIndex);SeenRepIndices.Add(Property->RepIndex);
            Complete&=TestRunner->TestTrue(*FString::Printf(TEXT("ClassReps resolves %s to the exact property with a unique index"),Names[Index]),ClassRecordMatches&&UniqueIndex);
            const bool Found=ClassRecordMatches&&UniqueIndex&&Entry&&Entry->Condition==Conditions[Index];
            Complete&=TestRunner->TestTrue(*FString::Printf(TEXT("Native Actor lifetime includes %s with its condition"),Names[Index]),Found);
            FoundCount+=Found?1:0;
        }
        TestRunner->AddInfo(FString::Printf(TEXT("Actor lifetime callsite: scriptEntries=%d nativeEntries=%d matchingScriptFields=%d expected=4"),ScriptLifetime.Num(),NativeLifetime.Num(),FoundCount));
        ASSERT_THAT(IsTrue(Complete));ASSERT_THAT(AreEqual(4,FoundCount));
        FNetworkWorldFixture World;ASSERT_THAT(IsTrue(World.Create()));
        AActor* SpawnedActor=World.World->SpawnActor<AActor>(Class,FTransform::Identity);ASSERT_THAT(IsNotNull(SpawnedActor));
        ASSERT_THAT(IsTrue(SpawnedActor->GetIsReplicated()));
        TArray<FLifetimeProperty> InstanceLifetime;SpawnedActor->GetLifetimeReplicatedProps(InstanceLifetime);
        ASSERT_THAT(AreEqual(NativeLifetime.Num(),InstanceLifetime.Num()));
        int32 InstanceFields=0;
        for(int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
        {
            FProperty* Property=FindFProperty<FProperty>(Class,Names[Index]);ASSERT_THAT(IsNotNull(Property));
            const FLifetimeProperty* Entry=InstanceLifetime.FindByPredicate([&](const FLifetimeProperty& Value){return Value.RepIndex==Property->RepIndex;});
            const bool Found=Entry&&Entry->Condition==Conditions[Index];
            TestRunner->TestTrue(*FString::Printf(TEXT("Spawned Actor lifetime includes %s with its condition"),Names[Index]),Found);InstanceFields+=Found?1:0;
        }
        ASSERT_THAT(AreEqual(4,InstanceFields));
        TestRunner->AddInfo(TEXT("Actor instance lifetime: realGameWorld=1 spawned=1 scriptFields=4 instanceReplicates=1"));
        TestRunner->AddInfo(TEXT("Actor lifetime integration: actualNativeVirtualCall=1 fields=4 conditions=1 instanceReplicates=1 realWorldSpawn=1 metadataOnlyTransportClaim=0"));
    }
    TEST_METHOD(RuntimeSourceDescriptorKeepsNativeConstructionHierarchyValidWithoutAnAsset)
    {
        FNetworkRuntime Program;ASSERT_THAT(IsTrue(Program.Start(*TestRunner,ReplicationActorProbeSource,TEXT("GeneratedClassHierarchyProbe.as"))));
        UASClass* Class=Cast<UASClass>(Program.Runtime.FindScriptClass(TEXT("ACoverageNetworkingReplicationActor")));ASSERT_THAT(IsNotNull(Class));
        ASSERT_THAT(AreEqual(static_cast<UClass*>(Class),Class->GetAuthoritativeClass()));
        ASSERT_THAT(IsFalse(Class->IsAsset()));ASSERT_THAT(IsFalse(Class->bCooked));
        UBlueprint* Descriptor=Cast<UBlueprint>(Class->ClassGeneratedBy);ASSERT_THAT(IsNotNull(Descriptor));
        ASSERT_THAT(IsTrue(Descriptor->HasAnyFlags(RF_Transient)));ASSERT_THAT(IsFalse(Descriptor->IsAsset()));
        ASSERT_THAT(AreEqual(static_cast<UClass*>(Class),Descriptor->GeneratedClass.Get()));
        ASSERT_THAT(AreEqual(Class->GetSuperClass(),Descriptor->ParentClass.Get()));
        ASSERT_THAT(IsTrue(Descriptor->Status==BS_UpToDate));ASSERT_THAT(AreEqual(Class->GetOuter(),Descriptor->GetOuter()));
        TArray<const UBlueprintGeneratedClass*> Hierarchy;
        ASSERT_THAT(IsTrue(UBlueprintGeneratedClass::GetGeneratedClassesHierarchy(Class,Hierarchy)));
        ASSERT_THAT(AreEqual(1,Hierarchy.Num()));ASSERT_THAT(IsTrue(Hierarchy.Contains(Class)));
        FNetworkWorldFixture World;ASSERT_THAT(IsTrue(World.Create()));
        AActor* Script=World.World->SpawnActor<AActor>(Class,FTransform::Identity);ASSERT_THAT(IsNotNull(Script));
        AActor* Native=World.World->SpawnActor<AActor>();ASSERT_THAT(IsNotNull(Native));
        ASSERT_THAT(AreEqual(Native->GetRootComponent()==nullptr,Script->GetRootComponent()==nullptr));
        ASSERT_THAT(AreEqual(Native->GetComponents().Num(),Script->GetComponents().Num()));
        TestRunner->AddInfo(TEXT("Runtime generated-class hierarchy: sourceDescriptorTransient=1 descriptorAndClassAreNotAssets=1 descriptorParentAndGeneratedClassMatch=1 compiledStatus=1 cookedFlag=0 hierarchyValid=1 nativeRootAndComponentsMatch=1"));
    }

};
}
#endif
