#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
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

#include "RuntimeNetworkWorldTestUtils.h"
#include "UObject/StructOnScope.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeNetworkSurfaceTests
{
    struct FNativeAsserter
    {
        FAutomationTestBase& Test;
        explicit FNativeAsserter(FAutomationTestBase& InTest):Test(InTest){}
        template<typename T> bool IsNotNull(T* Value,const TCHAR* Message){return Test.TestNotNull(Message,Value);}
        bool IsTrue(bool Value,const TCHAR* Message){return Test.TestTrue(Message,Value);}
        template<typename T> bool AreEqual(T Expected,T Actual,const TCHAR* Message){return Test.TestEqual(Message,Actual,Expected);}
    };
	struct FNetworkSurfaceWorldFixture
	{
		AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup InactiveWorldCleanup;
		TStrongObjectPtr<UGameInstance> Instance;
		UWorld* World = nullptr;
		bool Create()
		{
			if (!GEngine) return false;
			InactiveWorldCleanup.Begin();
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
		~FNetworkSurfaceWorldFixture() { Destroy(); }
	};
    struct FNetworkSurfaceRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source,const TCHAR* Filename)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-network-surfaces")/Id);
            if(!Test.TestTrue(TEXT("Write retained networking source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNetworkSurfaces_")+Id;
            Runtime.Start(Request);return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FNetworkSurfaceRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {
        return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;
    }
    UFunction* FindGeneratedFunction(UClass* OwnerClass,FName FuncName)
    {
        if(UASClass* ScriptClass=Cast<UASClass>(OwnerClass)){OwnerClass=ScriptClass->GetMostUpToDateClass();}
        return OwnerClass!=nullptr?OwnerClass->FindFunctionByName(FuncName):nullptr;
    }

    UClass* FindGeneratedClass(FNetworkSurfaceRuntime* Program,const TCHAR* Name)
    {
        return Program!=nullptr?Program->Runtime.FindScriptClass(Name):nullptr;
    }
    struct FNetworkActorSpawner
    {
        FNetworkSurfaceWorldFixture Fixture;
        bool Initialized=false;
        void InitializeGameSubsystems(){Initialized=Fixture.Create();}
        template<typename T> T& SpawnActor(){T* Actor=Fixture.World->SpawnActor<T>();check(Actor);return *Actor;}
    };
    AActor* SpawnScriptActor(FAutomationTestBase& Test,FNetworkActorSpawner& Spawner,UClass* Class)
    {
        if(!Test.TestTrue(TEXT("Real Game World initialized for retained Actor defaults"),Spawner.Initialized))return nullptr;
        return Class&&Class->IsChildOf(AActor::StaticClass())?Spawner.Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity):nullptr;
    }
}

namespace AngelscriptRuntimeNetworkSurfaceTests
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


namespace AngelscriptRuntimeNetworkSurfaceTests
{
    struct FFunctionInvoker
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FObjectPropertyBase*> Inputs;
        int32 Next=0;
        bool Valid=false;
        FFunctionInvoker(FAutomationTestBase& InTest,UObject* InTarget,const TCHAR* Name):Test(InTest),Target(InTarget)
        {
            Function=::IsValid(Target)?Target->FindFunction(FName(Name)):nullptr;
            if(!Test.TestNotNull(TEXT("Retained network UFUNCTION"),Function))return;
            Parameters=MakeUnique<FStructOnScope>(Function);
            for(TFieldIterator<FProperty> It(Function);It&&It->HasAnyPropertyFlags(CPF_Parm);++It)
            {
                if(It->HasAnyPropertyFlags(CPF_ReturnParm))return;
                auto* Property=CastField<FObjectPropertyBase>(*It);
                if(!Test.TestNotNull(TEXT("Retained network object argument"),Property))return;
                Inputs.Add(Property);
            }
            Valid=true;
        }
        bool IsValid()const{return Valid;}
        template<typename T> FFunctionInvoker& AddParam(T Value)
        {
            if(!Valid)return *this;
            if(!Test.TestTrue(TEXT("Retained network parameter index and native class"),Inputs.IsValidIndex(Next)
                && (!Value||Value->IsA(Inputs[Next]->PropertyClass)))){Valid=false;return *this;}
            Inputs[Next++]->SetObjectPropertyValue_InContainer(Parameters->GetStructMemory(),Value);
            return *this;
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Retained network complete parameter count"),Next,Inputs.Num()))return false;
            Target->ProcessEvent(Function,Parameters->GetStructMemory());return true;
        }
    };
    template<typename P,typename V>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,const V& Expected,const TCHAR* Label)
    {
        const P* Property=Object?FindFProperty<P>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Label,Property))return false;
        return Test.TestEqual(Label,V(Property->GetPropertyValue_InContainer(Object)),Expected);
    }
}

namespace AngelscriptRuntimeNetworkSurfaceTests
{
static void CollectNonReturnParameters(const UFunction* Function, TArray<FProperty*>& OutParameters)
	{
		if (Function == nullptr)
		{
			return;
		}

		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (!It->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				OutParameters.Add(*It);
			}
		}
	}

static FProperty* FindReturnProperty(const UFunction* Function)
	{
		if (Function == nullptr)
		{
			return nullptr;
		}

		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				return *It;
			}
		}

		return nullptr;
	}
struct FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaces_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NetworkSurfaces = FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaces_0;

	void RPCReliabilityVariations()
	{
		FNetworkSurfaceRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_RPCReliability"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingRPCReliability.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingRPCReliabilityActor : AActor
			{
				ACoverageNetworkingRPCReliabilityActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server)
				void ServerReliableExplicit()
				{
				}

				UFUNCTION(Server, Unreliable)
				void ServerUnreliable()
				{
				}

				UFUNCTION(Client)
				void ClientReliableExplicit()
				{
				}

				UFUNCTION(Client, Unreliable)
				void ClientUnreliable()
				{
				}

				UFUNCTION(NetMulticast)
				void MulticastReliableExplicit()
				{
				}

				UFUNCTION(NetMulticast, Unreliable)
				void MulticastUnreliable()
				{
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingRPCReliabilityActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking RPC reliability actor should compile")));

		using namespace AngelscriptRuntimeNetworkSurfaceTests;

		struct FReliabilityTestCase
		{
			FName FunctionName;
			EFunctionFlags ExpectedEndpoint;
			bool bExpectedReliable;
			const TCHAR* Description;
		};

		const FReliabilityTestCase TestCases[] = {
			{ TEXT("ServerReliableExplicit"), FUNC_NetServer, true, TEXT("Server+Reliable should be reliable") },
			{ TEXT("ServerUnreliable"), FUNC_NetServer, false, TEXT("Server+Unreliable should be unreliable") },
			{ TEXT("ClientReliableExplicit"), FUNC_NetClient, true, TEXT("Client+Reliable should be reliable") },
			{ TEXT("ClientUnreliable"), FUNC_NetClient, false, TEXT("Client+Unreliable should be unreliable") },
			{ TEXT("MulticastReliableExplicit"), FUNC_NetMulticast, true, TEXT("NetMulticast+Reliable should be reliable") },
			{ TEXT("MulticastUnreliable"), FUNC_NetMulticast, false, TEXT("NetMulticast+Unreliable should be unreliable") },
		};

		for (const FReliabilityTestCase& TestCase : TestCases)
		{
			UFunction* Function = RequireGeneratedFunction(*TestRunner, ScriptClass, TestCase.FunctionName);
			if (Function != nullptr)
			{
				AssertNetFunctionFlags(*TestRunner, Function, TestCase.Description,
					TestCase.ExpectedEndpoint, TestCase.bExpectedReliable, false);
			}
		}
        TestRunner->AddInfo(TEXT("Retained network surface: RPCReliabilityVariations originalAssertions=1 originalScripts=1"));
	}

	void MultipleRPCsInSingleClass()
	{
		FNetworkSurfaceRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_MultipleRPCs"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingMultipleRPCs.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingMultiRPCActor : AActor
			{
				ACoverageNetworkingMultiRPCActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server)
				void ServerAction1()
				{
				}

				UFUNCTION(Server)
				void ServerAction2()
				{
				}

				UFUNCTION(Client)
				void ClientNotify1()
				{
				}

				UFUNCTION(Client)
				void ClientNotify2()
				{
				}

				UFUNCTION(NetMulticast, Unreliable)
				void MulticastEvent1()
				{
				}

				UFUNCTION(NetMulticast, Unreliable)
				void MulticastEvent2()
				{
				}

				UFUNCTION(Server, WithValidation)
				void ServerValidated1()
				{
				}

				UFUNCTION()
				bool ServerValidated1_Validate()
				{
					return true;
				}

				UFUNCTION(Server, WithValidation)
				void ServerValidated2()
				{
				}

				UFUNCTION()
				bool ServerValidated2_Validate()
				{
					return true;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingMultiRPCActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking multiple RPCs actor should compile")));

		using namespace AngelscriptRuntimeNetworkSurfaceTests;

		const FName ServerFunctions[] = { TEXT("ServerAction1"), TEXT("ServerAction2"), TEXT("ServerValidated1"), TEXT("ServerValidated2") };
		const FName ClientFunctions[] = { TEXT("ClientNotify1"), TEXT("ClientNotify2") };
		const FName MulticastFunctions[] = { TEXT("MulticastEvent1"), TEXT("MulticastEvent2") };
		const FName ValidationFunctions[] = { TEXT("ServerValidated1_Validate"), TEXT("ServerValidated2_Validate") };

		for (const FName& FuncName : ServerFunctions)
		{
			UFunction* Function = RequireGeneratedFunction(*TestRunner, ScriptClass, FuncName);
			if (Function != nullptr)
			{
				ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(FUNC_NetServer),
					*FString::Printf(TEXT("%s should be a Server RPC"), *FuncName.ToString())));
			}
		}

		for (const FName& FuncName : ClientFunctions)
		{
			UFunction* Function = RequireGeneratedFunction(*TestRunner, ScriptClass, FuncName);
			if (Function != nullptr)
			{
				ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(FUNC_NetClient),
					*FString::Printf(TEXT("%s should be a Client RPC"), *FuncName.ToString())));
			}
		}

		for (const FName& FuncName : MulticastFunctions)
		{
			UFunction* Function = RequireGeneratedFunction(*TestRunner, ScriptClass, FuncName);
			if (Function != nullptr)
			{
				ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(FUNC_NetMulticast),
					*FString::Printf(TEXT("%s should be a NetMulticast RPC"), *FuncName.ToString())));
			}
		}

		for (const FName& FuncName : ValidationFunctions)
		{
			UFunction* Function = RequireGeneratedFunction(*TestRunner, ScriptClass, FuncName);
			if (Function != nullptr)
			{
				ASSERT_THAT(IsFalse(Function->HasAnyFunctionFlags(FUNC_Net),
					*FString::Printf(TEXT("%s should not be a network RPC itself"), *FuncName.ToString())));
			}
		}
        TestRunner->AddInfo(TEXT("Retained network surface: MultipleRPCsInSingleClass originalAssertions=5 originalScripts=1"));
	}

	void RPCValidationSignatureMetadata()
	{
		FNetworkSurfaceRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_RPCValidationSignature"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingRPCValidationSignature.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingRPCValidationSignatureActor : AActor
			{
				ACoverageNetworkingRPCValidationSignatureActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server, WithValidation)
				void ServerValidatedPayload(int Damage, float Scale, FVector HitLocation, AActor Target)
				{
				}

				UFUNCTION()
				bool ServerValidatedPayload_Validate(int Damage, float Scale, FVector HitLocation, AActor Target)
				{
					return Damage >= 0 && Scale >= 0.0f && Target != nullptr;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingRPCValidationSignatureActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("RPC validation signature actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		using namespace AngelscriptRuntimeNetworkSurfaceTests;
		UFunction* ServerFunction = RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ServerValidatedPayload"));
		UFunction* ValidateFunction = RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ServerValidatedPayload_Validate"));
		ASSERT_THAT(IsNotNull(ServerFunction, TEXT("validated server RPC should be generated")));
		ASSERT_THAT(IsNotNull(ValidateFunction, TEXT("validated server RPC companion should be generated")));
		if (ServerFunction == nullptr || ValidateFunction == nullptr)
		{
			return;
		}

		AssertNetFunctionFlags(*TestRunner, ServerFunction, TEXT("ServerValidatedPayload"),
			FUNC_NetServer, true, true);
		ASSERT_THAT(IsFalse(ValidateFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("validation companion should not be generated as a routed RPC")));

		UASFunction* ServerASFunction = Cast<UASFunction>(ServerFunction);
		ASSERT_THAT(IsNotNull(ServerASFunction, TEXT("validated server RPC should be a UASFunction")));
		if (ServerASFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(ValidateFunction, ServerASFunction->GetRuntimeValidateFunction(),
			TEXT("validated server RPC should cache its _Validate companion")));

		TArray<FProperty*> ServerParameters;
		TArray<FProperty*> ValidateParameters;
		CollectNonReturnParameters(ServerFunction, ServerParameters);
		CollectNonReturnParameters(ValidateFunction, ValidateParameters);
		ASSERT_THAT(AreEqual(4, ServerParameters.Num(),
			TEXT("validated server RPC should expose all payload parameters")));
		ASSERT_THAT(AreEqual(ServerParameters.Num(), ValidateParameters.Num(),
			TEXT("validation companion should mirror server RPC parameter count")));
		if (ServerParameters.Num() != ValidateParameters.Num())
		{
			return;
		}

		for (int32 Index = 0; Index < ServerParameters.Num(); ++Index)
		{
			FProperty* ServerParameter = ServerParameters[Index];
			FProperty* ValidateParameter = ValidateParameters[Index];
			ASSERT_THAT(IsNotNull(ServerParameter,
				*FString::Printf(TEXT("server RPC parameter %d should be reflected"), Index)));
			ASSERT_THAT(IsNotNull(ValidateParameter,
				*FString::Printf(TEXT("validate RPC parameter %d should be reflected"), Index)));
			if (ServerParameter == nullptr || ValidateParameter == nullptr)
			{
				return;
			}

			ASSERT_THAT(AreEqual(ServerParameter->GetFName(), ValidateParameter->GetFName(),
				*FString::Printf(TEXT("validation parameter %d should preserve the RPC parameter name"), Index)));
			ASSERT_THAT(AreEqual(ServerParameter->GetClass(), ValidateParameter->GetClass(),
				*FString::Printf(TEXT("validation parameter %d should preserve the RPC property class"), Index)));
			ASSERT_THAT(AreEqual(ServerParameter->GetCPPType(), ValidateParameter->GetCPPType(),
				*FString::Printf(TEXT("validation parameter %d should preserve the RPC cpp type"), Index)));
		}

		FProperty* ValidateReturnProperty = FindReturnProperty(ValidateFunction);
		ASSERT_THAT(IsNotNull(ValidateReturnProperty,
			TEXT("validation companion should expose a return property")));
		if (ValidateReturnProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ValidateReturnProperty->IsA<FBoolProperty>(),
			TEXT("validation companion should return bool")));
        TestRunner->AddInfo(TEXT("Retained network surface: RPCValidationSignatureMetadata originalAssertions=15 originalScripts=1"));
	}

	void ReplicationConditionsMetadata()
	{
		FNetworkSurfaceRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_ReplicationConditions"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingReplicationConditions.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingConditionsActor : AActor
			{
				ACoverageNetworkingConditionsActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated, ReplicationCondition=InitialOnly)
				int InitialOnlyValue = 1;

				UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
				int OwnerOnlyValue = 2;

				UPROPERTY(Replicated, ReplicationCondition=SkipOwner)
				int SkipOwnerValue = 3;

				UPROPERTY(Replicated, ReplicationCondition=SimulatedOnly)
				int SimulatedOnlyValue = 4;

				UPROPERTY(Replicated, ReplicationCondition=AutonomousOnly)
				int AutonomousOnlyValue = 5;

				UPROPERTY(Replicated, ReplicationCondition=SimulatedOrPhysics)
				int SimulatedOrPhysicsValue = 6;

				UPROPERTY(Replicated, ReplicationCondition=InitialOrOwner)
				int InitialOrOwnerValue = 7;

				UPROPERTY(Replicated, ReplicationCondition=Custom)
				int CustomValue = 8;

				UPROPERTY(Replicated, ReplicationCondition=ReplayOrOwner)
				int ReplayOrOwnerValue = 9;

				UPROPERTY(Replicated, ReplicationCondition=ReplayOnly)
				int ReplayOnlyValue = 10;

				UPROPERTY(Replicated, ReplicationCondition=SimulatedOnlyNoReplay)
				int SimulatedOnlyNoReplayValue = 11;

				UPROPERTY(Replicated, ReplicationCondition=SimulatedOrPhysicsNoReplay)
				int SimulatedOrPhysicsNoReplayValue = 12;

				UPROPERTY(Replicated, ReplicationCondition=SkipReplay)
				int SkipReplayValue = 13;
				// NOTE: ReplicationCondition=Never is intentionally omitted. COND_Never is an
				// internal sentinel meaning "never replicate" and is rejected by the AngelScript
				// UPROPERTY parser ("Unknown ReplicationCondition Never"); it is contradictory with
				// the Replicated specifier, so it is not part of the AS-facing condition surface.
			}
			)AS"),
			TEXT("ACoverageNetworkingConditionsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking replication conditions actor should compile")));

		using namespace AngelscriptRuntimeNetworkSurfaceTests;

		struct FConditionTestCase
		{
			FName PropertyName;
			ELifetimeCondition ExpectedCondition;
			const TCHAR* ConditionName;
		};

		const FConditionTestCase TestCases[] = {
			{ TEXT("InitialOnlyValue"), COND_InitialOnly, TEXT("InitialOnly") },
			{ TEXT("OwnerOnlyValue"), COND_OwnerOnly, TEXT("OwnerOnly") },
			{ TEXT("SkipOwnerValue"), COND_SkipOwner, TEXT("SkipOwner") },
			{ TEXT("SimulatedOnlyValue"), COND_SimulatedOnly, TEXT("SimulatedOnly") },
			{ TEXT("AutonomousOnlyValue"), COND_AutonomousOnly, TEXT("AutonomousOnly") },
			{ TEXT("SimulatedOrPhysicsValue"), COND_SimulatedOrPhysics, TEXT("SimulatedOrPhysics") },
			{ TEXT("InitialOrOwnerValue"), COND_InitialOrOwner, TEXT("InitialOrOwner") },
			{ TEXT("CustomValue"), COND_Custom, TEXT("Custom") },
			{ TEXT("ReplayOrOwnerValue"), COND_ReplayOrOwner, TEXT("ReplayOrOwner") },
			{ TEXT("ReplayOnlyValue"), COND_ReplayOnly, TEXT("ReplayOnly") },
			{ TEXT("SimulatedOnlyNoReplayValue"), COND_SimulatedOnlyNoReplay, TEXT("SimulatedOnlyNoReplay") },
			{ TEXT("SimulatedOrPhysicsNoReplayValue"), COND_SimulatedOrPhysicsNoReplay, TEXT("SimulatedOrPhysicsNoReplay") },
			{ TEXT("SkipReplayValue"), COND_SkipReplay, TEXT("SkipReplay") },
			// COND_Never omitted: not an AS-facing ReplicationCondition (see UPROPERTY note above).
		};

		for (const FConditionTestCase& TestCase : TestCases)
		{
			FProperty* Property = RequireGeneratedProperty(*TestRunner, ScriptClass, TestCase.PropertyName);
			if (Property != nullptr)
			{
				ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_Net),
					*FString::Printf(TEXT("%s should carry CPF_Net"), *TestCase.PropertyName.ToString())));
				ASSERT_THAT(AreEqual(TestCase.ExpectedCondition,
					Property->GetBlueprintReplicationCondition(),
					*FString::Printf(TEXT("%s should preserve %s replication condition"),
						*TestCase.PropertyName.ToString(), TestCase.ConditionName)));
			}
		}
        TestRunner->AddInfo(TEXT("Retained network surface: ReplicationConditionsMetadata originalAssertions=3 originalScripts=1"));
	}

	// The retained AS comments describe the historical CDO boundary. The user selected
	// script CDO defaults after UE initialization; the original instance assertions remain valid.
	void ActorOwnerAndRelevancySettings()
	{
		FNetworkSurfaceRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_OwnerRelevancy"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingOwnerRelevancy.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingOwnerRelevancyActor : AActor
			{
				ACoverageNetworkingOwnerRelevancyActor()
				{
					SetReplicates(true);
					// NOTE: AActor replication bitfields (bOnlyRelevantToOwner, bAlwaysRelevant,
					// bNetUseOwnerRelevancy) are uint8 bitfield UPROPERTYs that the AngelScript binding
					// does not expose as settable members ("'bOnlyRelevantToOwner' is not
					// declared"). Only float/typed replication members such as NetPriority are reachable
					// from AS class constructors, so this surface is limited to NetPriority + SetReplicates.
					// SetReplicates/SetNetUpdateFrequency* are method-call defaults on spawned instances,
					// not on the CDO (see UClassDefaultValueAndCDOMatrix).
					NetPriority = 3.5f;
					SetNetUpdateFrequency(24.0f);
					SetMinNetUpdateFrequency(6.0f);
					SetNetCullDistanceSquared(4096.0f);
				}

				UPROPERTY()
				bool bOwnerRoundTrip = false;

				UPROPERTY()
				bool bFrequencyRoundTrip = false;

				UFUNCTION()
				void ExerciseOwnerAndRelevancy(AActor NewOwner)
				{
					SetOwner(NewOwner);
					bOwnerRoundTrip = GetOwner() == NewOwner;
					SetNetUpdateFrequency(12.0f);
					SetMinNetUpdateFrequency(4.0f);
					SetNetCullDistanceSquared(1024.0f);
					bFrequencyRoundTrip =
						GetNetUpdateFrequency() == 12.0f
						&& GetMinNetUpdateFrequency() == 4.0f
						&& GetNetCullDistanceSquared() == 1024.0f;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingOwnerRelevancyActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking owner/relevancy actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* DefaultActor = Cast<AActor>(ScriptClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(DefaultActor, TEXT("networking owner/relevancy CDO should be an actor")));
		if (DefaultActor == nullptr)
		{
			return;
		}

		FNetworkActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
        if(!TestRunner->TestTrue(TEXT("Real World initialized before retained owner spawn"),Spawner.Initialized))return;
		AActor& OwnerActor = Spawner.SpawnActor<AActor>();

		AActor* ScriptActor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptActor, TEXT("owner/relevancy script actor should spawn")));
		if (ScriptActor == nullptr)
		{
			return;
		}

		// Retained instance assertion: current Runtime also applies these defaults to the script CDO.
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScriptActor->NetPriority, 3.5f),
			TEXT("NetPriority should be settable from AS defaults on spawned actors")));

		// Retained scenario verifies method defaults on real spawned instances.
		ASSERT_THAT(IsTrue(ScriptActor->GetIsReplicated(),
			TEXT("default SetReplicates(true) should configure owner/relevancy spawned actors")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScriptActor->GetNetUpdateFrequency(), 24.0f),
			TEXT("SetNetUpdateFrequency default should configure spawned actor before exercise")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScriptActor->GetMinNetUpdateFrequency(), 6.0f),
			TEXT("SetMinNetUpdateFrequency default should configure spawned actor before exercise")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScriptActor->GetNetCullDistanceSquared(), 4096.0f),
			TEXT("SetNetCullDistanceSquared default should configure spawned actor before exercise")));

		FFunctionInvoker ExerciseInvoker(*TestRunner, ScriptActor, TEXT("ExerciseOwnerAndRelevancy"));
		ASSERT_THAT(IsTrue(ExerciseInvoker.IsValid(), TEXT("owner/relevancy exercise function should be invokable")));
		if (!ExerciseInvoker.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExerciseInvoker.AddParam<AActor*>(&OwnerActor).Call(),
			TEXT("owner/relevancy exercise function should execute")));

		ASSERT_THAT(AreEqual(&OwnerActor, ScriptActor->GetOwner(),
			TEXT("SetOwner/GetOwner should round-trip the network owner through AS")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScriptActor->GetNetUpdateFrequency(), 12.0f),
			TEXT("SetNetUpdateFrequency should round-trip at runtime through AS")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScriptActor->GetMinNetUpdateFrequency(), 4.0f),
			TEXT("SetMinNetUpdateFrequency should round-trip at runtime through AS")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScriptActor->GetNetCullDistanceSquared(), 1024.0f),
			TEXT("SetNetCullDistanceSquared should round-trip at runtime through AS")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, ScriptActor, TEXT("bOwnerRoundTrip"), true,
			TEXT("AS should observe SetOwner/GetOwner network-owner state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, ScriptActor, TEXT("bFrequencyRoundTrip"), true,
			TEXT("AS should observe net relevancy tuning getter/setter state"))));
        TestRunner->AddInfo(TEXT("Retained network surface: ActorOwnerAndRelevancySettings originalAssertions=16 originalScripts=1"));
	}

	void ReplicatedPropertiesWithDefaults()
	{
		FNetworkSurfaceRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_ReplicatedDefaults"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingReplicatedDefaults.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingDefaultsActor : AActor
			{
				ACoverageNetworkingDefaultsActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				int Health = 100;

				UPROPERTY(Replicated)
				float Speed = 600.0f;

				UPROPERTY(Replicated)
				bool bIsAlive = true;

				UPROPERTY(Replicated)
				FString PlayerName = "DefaultPlayer";

				UPROPERTY(ReplicatedUsing=OnRep_Score)
				int Score = 0;

				UFUNCTION()
				void OnRep_Score()
				{
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking replicated defaults actor should compile")));

		AActor* DefaultActor = ScriptClass != nullptr ? Cast<AActor>(ScriptClass->GetDefaultObject()) : nullptr;
		ASSERT_THAT(IsNotNull(DefaultActor, TEXT("networking defaults actor CDO should exist")));

		using namespace AngelscriptRuntimeNetworkSurfaceTests;

		const FName PropertyNames[] = {
			TEXT("Health"),
			TEXT("Speed"),
			TEXT("bIsAlive"),
			TEXT("PlayerName"),
			TEXT("Score"),
		};

		for (const FName& PropertyName : PropertyNames)
		{
			FProperty* Property = RequireGeneratedProperty(*TestRunner, ScriptClass, PropertyName);
			if (Property != nullptr)
			{
				ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_Net),
					*FString::Printf(TEXT("%s should be replicated"), *PropertyName.ToString())));
			}
		}
        TestRunner->AddInfo(TEXT("Retained network surface: ReplicatedPropertiesWithDefaults originalAssertions=3 originalScripts=1"));
	}

};

TEST_CASE("AngelscriptBind.Game.NetworkSurfaces.RPCReliabilityVariations", "[Game][NetworkSurfaces]")
{
	FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaces_0 FixtureInstance;
	FixtureInstance.RPCReliabilityVariations();
}
TEST_CASE("AngelscriptBind.Game.NetworkSurfaces.MultipleRPCsInSingleClass", "[Game][NetworkSurfaces]")
{
	FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaces_0 FixtureInstance;
	FixtureInstance.MultipleRPCsInSingleClass();
}
TEST_CASE("AngelscriptBind.Game.NetworkSurfaces.RPCValidationSignatureMetadata", "[Game][NetworkSurfaces]")
{
	FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaces_0 FixtureInstance;
	FixtureInstance.RPCValidationSignatureMetadata();
}
TEST_CASE("AngelscriptBind.Game.NetworkSurfaces.ReplicationConditionsMetadata", "[Game][NetworkSurfaces]")
{
	FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaces_0 FixtureInstance;
	FixtureInstance.ReplicationConditionsMetadata();
}
TEST_CASE("AngelscriptBind.Game.NetworkSurfaces.ActorOwnerAndRelevancySettings", "[Game][NetworkSurfaces]")
{
	FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaces_0 FixtureInstance;
	FixtureInstance.ActorOwnerAndRelevancySettings();
}
TEST_CASE("AngelscriptBind.Game.NetworkSurfaces.ReplicatedPropertiesWithDefaults", "[Game][NetworkSurfaces]")
{
	FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaces_0 FixtureInstance;
	FixtureInstance.ReplicatedPropertiesWithDefaults();
}

}

namespace AngelscriptRuntimeNetworkSurfaceTests
{
struct FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaceControls_1 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NetworkSurfaceControls = FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaceControls_1;

    void DeclaredReplicatedDefaultsReachCdoAndSpawnedInstance()
    {
        FNetworkSurfaceRuntime Engine;
        UClass* Class=CompileScriptModule(*TestRunner,Engine,FName(TEXT("ASNetworkDefaultsControl")),TEXT("ReplicatedDefaultsControl.as"),TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingDefaultsActor : AActor
			{
				ACoverageNetworkingDefaultsActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				int Health = 100;

				UPROPERTY(Replicated)
				float Speed = 600.0f;

				UPROPERTY(Replicated)
				bool bIsAlive = true;

				UPROPERTY(Replicated)
				FString PlayerName = "DefaultPlayer";

				UPROPERTY(ReplicatedUsing=OnRep_Score)
				int Score = 0;

				UFUNCTION()
				void OnRep_Score()
				{
				}
			}
			)AS"),TEXT("ACoverageNetworkingDefaultsActor"));
        if(!TestRunner->TestNotNull(TEXT("Native defaults control class"),Class))return;
        const auto Check=[&](AActor* Actor,const TCHAR* Context)
        {
            if(!TestRunner->TestNotNull(Context,Actor))return false;
            auto* Health=FindFProperty<FIntProperty>(Class,TEXT("Health"));
            auto* Speed=FindFProperty<FNumericProperty>(Class,TEXT("Speed"));
            auto* Alive=FindFProperty<FBoolProperty>(Class,TEXT("bIsAlive"));
            auto* Name=FindFProperty<FStrProperty>(Class,TEXT("PlayerName"));
            auto* Score=FindFProperty<FIntProperty>(Class,TEXT("Score"));
            bool Good=TestRunner->TestNotNull(TEXT("Native Health field"),Health);
            Good&=TestRunner->TestNotNull(TEXT("Native Speed field"),Speed);
            Good&=TestRunner->TestNotNull(TEXT("Native alive field"),Alive);
            Good&=TestRunner->TestNotNull(TEXT("Native player name field"),Name);
            Good&=TestRunner->TestNotNull(TEXT("Native score field"),Score);
            if(!Good)return false;
            Good&=TestRunner->TestTrue(TEXT("Speed uses floating-point native storage"),Speed->IsFloatingPoint());
            Good&=TestRunner->TestEqual(Context,Health->GetPropertyValue_InContainer(Actor),100);
            if(Speed->IsFloatingPoint())Good&=TestRunner->TestEqual(Context,Speed->GetFloatingPointPropertyValue(Speed->ContainerPtrToValuePtr<void>(Actor)),600.0);
            Good&=TestRunner->TestTrue(Context,Alive->GetPropertyValue_InContainer(Actor));
            Good&=TestRunner->TestEqual(Context,Name->GetPropertyValue_InContainer(Actor),FString(TEXT("DefaultPlayer")));
            Good&=TestRunner->TestEqual(Context,Score->GetPropertyValue_InContainer(Actor),0);
            return Good;
        };
        const bool CdoPassed=Check(Cast<AActor>(Class->GetDefaultObject()),TEXT("CDO declaration defaults"));
        const bool CdoReplicated=TestRunner->TestTrue(TEXT("Current Runtime method default configures CDO replication"),CastChecked<AActor>(Class->GetDefaultObject())->GetIsReplicated());
        FNetworkActorSpawner Spawner;Spawner.InitializeGameSubsystems();
        if(!TestRunner->TestTrue(TEXT("Real Game World for native defaults control"),Spawner.Initialized))return;
        AActor* Actor=SpawnScriptActor(*TestRunner,Spawner,Class);
        const bool InstancePassed=Check(Actor,TEXT("Spawned declaration defaults"));
        const bool Replicated=TestRunner->TestTrue(TEXT("Method default configures spawned replication"),Actor&&Actor->GetIsReplicated());
        if(CdoPassed&&CdoReplicated&&InstancePassed&&Replicated)TestRunner->AddInfo(TEXT("Retained network defaults control: cdoFields=5 instanceFields=5 replicatedCdo=1 replicatedInstance=1 methodDefaultsOnCdo=1 networkDeliveryClaimed=0"));
    }
};

TEST_CASE("AngelscriptBind.Game.NetworkSurfaceControls.DeclaredReplicatedDefaultsReachCdoAndSpawnedInstance", "[Game][NetworkSurfaceControls]")
{
	FBindFixture_RuntimeNetworkSurfaceTests_NetworkSurfaceControls_1 FixtureInstance;
	FixtureInstance.DeclaredReplicatedDefaultsReachCdoAndSpawnedInstance();
}

}
#endif
