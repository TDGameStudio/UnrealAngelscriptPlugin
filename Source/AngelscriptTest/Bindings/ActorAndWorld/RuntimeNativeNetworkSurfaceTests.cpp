#include "CQTest.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Core/AngelscriptEngine.h"
#include "Misc/ScopeExit.h"
#include <type_traits>
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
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

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeNativeNetworkTests
{
    struct FNativeAsserter
    {
        FAutomationTestBase& Test;
        explicit FNativeAsserter(FAutomationTestBase& InTest):Test(InTest){}
        template<typename T> bool IsNotNull(T* Value,const TCHAR* Message){return Test.TestNotNull(Message,Value);}
        bool IsTrue(bool Value,const TCHAR* Message){return Test.TestTrue(Message,Value);}
        template<typename T> bool AreEqual(T Expected,T Actual,const TCHAR* Message){return Test.TestEqual(Message,Actual,Expected);}
    };
	struct FNativeNetworkWorldFixture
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
		~FNativeNetworkWorldFixture() { Destroy(); }
	};
    struct FNativeNetworkRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source,const TCHAR* Filename)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-native-network")/Id);
            if(!Test.TestTrue(TEXT("Write retained networking source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNativeNetwork_")+Id;
            Runtime.Start(Request);return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FNativeNetworkRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {
        return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;
    }
    UFunction* FindGeneratedFunction(UClass* OwnerClass,FName FuncName)
    {
        if(UASClass* ScriptClass=Cast<UASClass>(OwnerClass)){OwnerClass=ScriptClass->GetMostUpToDateClass();}
        return OwnerClass!=nullptr?OwnerClass->FindFunctionByName(FuncName):nullptr;
    }

    UClass* FindGeneratedClass(FNativeNetworkRuntime* Program,const TCHAR* Name)
    {
        return Program!=nullptr?Program->Runtime.FindScriptClass(Name):nullptr;
    }
    struct FNetworkActorSpawner
    {
        FNativeNetworkWorldFixture Fixture;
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

namespace AngelscriptRuntimeNativeNetworkTests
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


namespace AngelscriptRuntimeNativeNetworkTests
{
    struct FFunctionInvoker
    {
        FAutomationTestBase& Test; UObject* Target=nullptr; UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters; FIntProperty* Return=nullptr; bool Valid=false;
        FFunctionInvoker(FAutomationTestBase& InTest,UObject* InTarget,const TCHAR* Name):Test(InTest),Target(InTarget)
        {
            Function=::IsValid(Target)?Target->FindFunction(FName(Name)):nullptr;
            if(!Test.TestNotNull(TEXT("Retained role query UFUNCTION"),Function))return;
            Parameters=MakeUnique<FStructOnScope>(Function);
            for(TFieldIterator<FProperty> It(Function);It&&It->HasAnyPropertyFlags(CPF_Parm);++It)
            {
                if(!It->HasAnyPropertyFlags(CPF_ReturnParm)){Test.AddError(TEXT("Role query must have no input parameters"));return;}
                Return=CastField<FIntProperty>(*It);
            }
            Valid=Test.TestNotNull(TEXT("Retained native int return field"),Return);
        }
        bool IsValid()const{return Valid;}
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T,int32>);
            if(!Valid)return Fallback;
            Target->ProcessEvent(Function,Parameters->GetStructMemory());
            return Return->GetPropertyValue_InContainer(Parameters->GetStructMemory());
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

namespace AngelscriptRuntimeNativeNetworkTests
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
// Keep the original script-wrapper token as a local UTF-8 conversion function.
// It has no dependency on the dormant legacy test framework or runtime.
#ifdef ASTEST_AS
#undef ASTEST_AS
#endif
static FString ASTEST_AS(const char* Source){return FString(UTF8_TO_TCHAR(Source));}

static asIScriptModule* BuildModule(FAutomationTestBase& Test,FNativeNetworkRuntime& Program,const char*,const FString& Source)
{
    if(!Program.Start(Test,Source,TEXT("NativeNetwork.as")))return nullptr;
    auto* Engine=Program.Runtime.GetScriptEngine();
    if(!Test.TestNotNull(TEXT("Exact new Runtime SDK engine"),Engine))return nullptr;
    if(!Test.TestEqual(TEXT("One retained disk source publishes one module"),Engine->GetModuleCount(),asUINT(1)))return nullptr;
    return Engine->GetModuleByIndex(0);
}

template<typename T>
static T* SpawnScriptActor(FAutomationTestBase& Test,FNetworkActorSpawner& Spawner,UClass* Class)
{return Cast<T>(SpawnScriptActor(Test,Spawner,Class));}

	static UEnum* FindEnumForProperty(const FProperty* Property)
	{
		if (const FByteProperty* ByteProperty = CastField<FByteProperty>(Property))
		{
			return ByteProperty->Enum;
		}

		if (const FEnumProperty* EnumProperty = CastField<FEnumProperty>(Property))
		{
			return EnumProperty->GetEnum();
		}

		return nullptr;
	}

TEST_CLASS_WITH_FLAGS(NativeNetworkSurfaces,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(RPCWithParameters)
	{
		FNativeNetworkRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_RPCParams"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingRPCParams.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingRPCParamsActor : AActor
			{
				ACoverageNetworkingRPCParamsActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server)
				void ServerActionWithInt(int Value)
				{
				}

				UFUNCTION(Server)
				void ServerActionWithMultipleParams(int Value, float Rate, FVector Location)
				{
				}

				UFUNCTION(Client)
				void ClientNotifyWithString(FString Message)
				{
				}

				UFUNCTION(NetMulticast, Unreliable)
				void MulticastEventWithLocation(FVector Location, FRotator Rotation)
				{
				}

				UFUNCTION(Server, WithValidation)
				void ServerValidatedWithParams(int Damage, AActor Target)
				{
				}

				UFUNCTION()
				bool ServerValidatedWithParams_Validate(int Damage, AActor Target)
				{
					return Damage >= 0 && Target != nullptr;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingRPCParamsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking RPC params actor should compile")));

		using namespace AngelscriptRuntimeNativeNetworkTests;

		struct FRPCParamTestCase
		{
			FName FunctionName;
			int32 ExpectedParamCount;
			EFunctionFlags ExpectedEndpoint;
		};

		const FRPCParamTestCase TestCases[] = {
			{ TEXT("ServerActionWithInt"), 1, FUNC_NetServer },
			{ TEXT("ServerActionWithMultipleParams"), 3, FUNC_NetServer },
			{ TEXT("ClientNotifyWithString"), 1, FUNC_NetClient },
			{ TEXT("MulticastEventWithLocation"), 2, FUNC_NetMulticast },
			{ TEXT("ServerValidatedWithParams"), 2, FUNC_NetServer },
		};

		for (const FRPCParamTestCase& TestCase : TestCases)
		{
			UFunction* Function = RequireGeneratedFunction(*TestRunner, ScriptClass, TestCase.FunctionName);
			if (Function != nullptr)
			{
				ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(FUNC_Net),
					*FString::Printf(TEXT("%s should be a network function"), *TestCase.FunctionName.ToString())));
				ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(TestCase.ExpectedEndpoint),
					*FString::Printf(TEXT("%s should have correct endpoint flag"), *TestCase.FunctionName.ToString())));

				int32 ParamCount = 0;
				for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
				{
					if (!(It->PropertyFlags & CPF_ReturnParm))
					{
						ParamCount++;
					}
				}

				ASSERT_THAT(AreEqual(TestCase.ExpectedParamCount, ParamCount,
					*FString::Printf(TEXT("%s should have %d parameters"),
						*TestCase.FunctionName.ToString(), TestCase.ExpectedParamCount)));
			}
		}
        TestRunner->AddInfo(TEXT("Retained native networking: RPCWithParameters originalAssertions=4 originalScripts=1"));
	}

	TEST_METHOD(PawnControllerAndLocalControlQueries)
	{
		FNativeNetworkRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_PawnControllerQueries"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingPawnControllerQueries.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingPawnControllerQueries : APawn
			{
				UFUNCTION()
				int QueryUnpossessedPawnControllerState()
				{
					int Mask = 0;

					if (GetController() == null)
						Mask |= 1;
					if (GetPlayerController() == null)
						Mask |= 2;
					if (!IsLocallyControlled())
						Mask |= 4;
					if (!IsPlayerControlled())
						Mask |= 8;
					if (!IsBotControlled())
						Mask |= 16;
					if (GetPlayerState() == null)
						Mask |= 32;

					return Mask;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingPawnControllerQueries"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("pawn controller query actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FNetworkActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();

		APawn* ScriptPawn = SpawnScriptActor<APawn>(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptPawn, TEXT("pawn controller query actor should spawn as APawn")));
		if (ScriptPawn == nullptr)
		{
			return;
		}

		FFunctionInvoker QueryInvoker(*TestRunner, ScriptPawn, TEXT("QueryUnpossessedPawnControllerState"));
		ASSERT_THAT(IsTrue(QueryInvoker.IsValid(),
			TEXT("pawn controller query function should be invokable through the reflected helper")));
		if (!QueryInvoker.IsValid())
		{
			return;
		}

		int32 ExpectedMask = 0;
		if (ScriptPawn->GetController() == nullptr)
		{
			ExpectedMask |= 1;
		}
		if (Cast<APlayerController>(ScriptPawn->GetController()) == nullptr)
		{
			ExpectedMask |= 2;
		}
		if (!ScriptPawn->IsLocallyControlled())
		{
			ExpectedMask |= 4;
		}
		if (!ScriptPawn->IsPlayerControlled())
		{
			ExpectedMask |= 8;
		}
		if (!ScriptPawn->IsBotControlled())
		{
			ExpectedMask |= 16;
		}
		if (ScriptPawn->GetPlayerState() == nullptr)
		{
			ExpectedMask |= 32;
		}

		ASSERT_THAT(AreEqual(ExpectedMask, QueryInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("AS should expose APawn controller, PlayerController, PlayerState, and local-control queries")));
        TestRunner->AddInfo(TEXT("Retained native networking: PawnControllerAndLocalControlQueries originalAssertions=4 originalScripts=1"));
	}

	TEST_METHOD(WorldGameStateAndServerTravelSurface)
	{
		FNativeNetworkRuntime Engine;

		asIScriptModule* Module = BuildModule(*TestRunner, Engine, "ASCoverageNetworking_WorldGameStateSurface", ASTEST_AS(R"AS(
			bool QueryWorldGameState(UWorld World)
			{
				if (World == null)
					return false;

				AGameStateBase GameState = World.GetGameState();
				return GameState == World.GetGameState();
			}

			bool QueryServerTravelSurface(UWorld World)
			{
				if (World == null)
					return false;

				return World.ServerTravel("/Game/Maps/NetworkingCoverage", false, true);
			}
			)AS"));
		ASSERT_THAT(IsNotNull(Module, TEXT("world GameState and ServerTravel surface module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(Module->GetFunctionByName("QueryWorldGameState"),
			TEXT("UWorld.GetGameState should be visible to AS for GameState access coverage")));
		ASSERT_THAT(IsNotNull(Module->GetFunctionByName("QueryServerTravelSurface"),
			TEXT("UWorld.ServerTravel should be visible to AS for server travel coverage")));
        TestRunner->AddInfo(TEXT("Retained native networking: WorldGameStateAndServerTravelSurface originalAssertions=3 originalScripts=1"));
	}

	TEST_METHOD(PlayerControllerConnectionSurfaceCompiles)
	{
		FNativeNetworkRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_PlayerControllerConnectionSurface"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingPlayerControllerConnectionSurface.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingPlayerControllerConnectionSurface : AActor
			{
				UFUNCTION()
				int QueryControllerConnection(AController Controller, APlayerController PlayerController)
				{
					int Mask = 0;

					if (Controller != nullptr)
					{
						if (Controller.IsLocalController())
							Mask |= 1;
						if (Controller.IsPlayerController())
							Mask |= 2;
						if (Controller.IsLocalPlayerController())
							Mask |= 4;
					}

					if (PlayerController != nullptr)
					{
						if (PlayerController.GetPlayerState() == nullptr)
							Mask |= 8;
						if (PlayerController.GetLocalPlayer() == nullptr)
							Mask |= 16;
					}

					return Mask;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingPlayerControllerConnectionSurface"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("PlayerController connection surface actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		using namespace AngelscriptRuntimeNativeNetworkTests;
		UFunction* QueryFunction = RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("QueryControllerConnection"));
		ASSERT_THAT(IsNotNull(QueryFunction, TEXT("PlayerController connection query should be generated")));
		if (QueryFunction == nullptr)
		{
			return;
		}

		TArray<FProperty*> Parameters;
		CollectNonReturnParameters(QueryFunction, Parameters);
		ASSERT_THAT(AreEqual(2, Parameters.Num(),
			TEXT("PlayerController connection query should expose controller and player-controller parameters")));
		if (Parameters.Num() != 2)
		{
			return;
		}

		FObjectProperty* ControllerParameter = CastField<FObjectProperty>(Parameters[0]);
		FObjectProperty* PlayerControllerParameter = CastField<FObjectProperty>(Parameters[1]);
		ASSERT_THAT(IsNotNull(ControllerParameter,
			TEXT("connection query controller parameter should be an object property")));
		ASSERT_THAT(IsNotNull(PlayerControllerParameter,
			TEXT("connection query player-controller parameter should be an object property")));
		if (ControllerParameter == nullptr || PlayerControllerParameter == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(AController::StaticClass(), ControllerParameter->PropertyClass,
			TEXT("connection query should preserve AController parameter type")));
		ASSERT_THAT(AreEqual(APlayerController::StaticClass(), PlayerControllerParameter->PropertyClass,
			TEXT("connection query should preserve APlayerController parameter type")));

		FProperty* ReturnProperty = FindReturnProperty(QueryFunction);
		ASSERT_THAT(IsNotNull(ReturnProperty,
			TEXT("PlayerController connection query should expose an int return property")));
		if (ReturnProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReturnProperty->IsA<FIntProperty>(),
			TEXT("PlayerController connection query should return int")));
        TestRunner->AddInfo(TEXT("Retained native networking: PlayerControllerConnectionSurfaceCompiles originalAssertions=9 originalScripts=1"));
	}

	TEST_METHOD(GameModeLoginLogoutNativeSurface)
	{
		UClass* GameModeClass = AGameModeBase::StaticClass();

		// Boundary: native virtual lifecycle hooks are not UFunction-reflected in UE 5.6+.
		UFunction* NativePostLoginFunction = GameModeClass->FindFunctionByName(TEXT("PostLogin"));
		UFunction* NativeLogoutFunction = GameModeClass->FindFunctionByName(TEXT("Logout"));
		ASSERT_THAT(IsNull(NativePostLoginFunction,
			TEXT("AGameModeBase.PostLogin should remain a native-only hook (not UFunction-reflected)")));
		ASSERT_THAT(IsNull(NativeLogoutFunction,
			TEXT("AGameModeBase.Logout should remain a native-only hook (not UFunction-reflected)")));

		// AS-bindable surface: BlueprintImplementableEvent companions.
		UFunction* PostLoginFunction = GameModeClass->FindFunctionByName(TEXT("K2_PostLogin"));
		UFunction* LogoutFunction = GameModeClass->FindFunctionByName(TEXT("K2_OnLogout"));
		ASSERT_THAT(IsNotNull(PostLoginFunction,
			TEXT("AGameModeBase.K2_PostLogin should be reflected for AS BlueprintOverride coverage")));
		ASSERT_THAT(IsNotNull(LogoutFunction,
			TEXT("AGameModeBase.K2_OnLogout should be reflected for AS BlueprintOverride coverage")));
		if (PostLoginFunction == nullptr || LogoutFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FName(TEXT("K2_PostLogin")),
			PostLoginFunction->GetFName(),
			TEXT("K2_PostLogin should bind via K2_ prefix stripping as PostLogin without reading ScriptName")));
		ASSERT_THAT(AreEqual(FName(TEXT("K2_OnLogout")),
			LogoutFunction->GetFName(),
			TEXT("K2_OnLogout should bind via K2_ prefix stripping as OnLogout without reading ScriptName")));
		ASSERT_THAT(IsTrue(PostLoginFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("OnPostLogin surface should be a BlueprintImplementableEvent")));
		ASSERT_THAT(IsTrue(LogoutFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("OnLogout surface should be a BlueprintImplementableEvent")));

		TArray<FProperty*> PostLoginParameters;
		TArray<FProperty*> LogoutParameters;
		CollectNonReturnParameters(PostLoginFunction, PostLoginParameters);
		CollectNonReturnParameters(LogoutFunction, LogoutParameters);
		ASSERT_THAT(AreEqual(1, PostLoginParameters.Num(),
			TEXT("AGameModeBase.K2_PostLogin should expose one PlayerController parameter")));
		ASSERT_THAT(AreEqual(1, LogoutParameters.Num(),
			TEXT("AGameModeBase.K2_OnLogout should expose one Controller parameter")));
		if (PostLoginParameters.Num() != 1 || LogoutParameters.Num() != 1)
		{
			return;
		}

		FObjectProperty* PostLoginPlayerParameter = CastField<FObjectProperty>(PostLoginParameters[0]);
		FObjectProperty* LogoutControllerParameter = CastField<FObjectProperty>(LogoutParameters[0]);
		ASSERT_THAT(IsNotNull(PostLoginPlayerParameter,
			TEXT("AGameModeBase.K2_PostLogin parameter should be an object property")));
		ASSERT_THAT(IsNotNull(LogoutControllerParameter,
			TEXT("AGameModeBase.K2_OnLogout parameter should be an object property")));
		if (PostLoginPlayerParameter == nullptr || LogoutControllerParameter == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(APlayerController::StaticClass(), PostLoginPlayerParameter->PropertyClass,
			TEXT("AGameModeBase.K2_PostLogin should preserve APlayerController parameter type")));
		ASSERT_THAT(AreEqual(AController::StaticClass(), LogoutControllerParameter->PropertyClass,
			TEXT("AGameModeBase.K2_OnLogout should preserve AController parameter type")));
		ASSERT_THAT(IsFalse(PostLoginFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("K2_PostLogin should not be routed as an RPC")));
		ASSERT_THAT(IsFalse(LogoutFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("K2_OnLogout should not be routed as an RPC")));
        TestRunner->AddInfo(TEXT("Retained native networking: GameModeLoginLogoutNativeSurface originalAssertions=16 originalScripts=0"));
	}

	TEST_METHOD(ActorDormancyAndUpdateNativeSurface)
	{
		UFunction* SetNetDormancyFunction = AActor::StaticClass()->FindFunctionByName(TEXT("SetNetDormancy"));
		UFunction* FlushNetDormancyFunction = AActor::StaticClass()->FindFunctionByName(TEXT("FlushNetDormancy"));
		UFunction* ForceNetUpdateFunction = AActor::StaticClass()->FindFunctionByName(TEXT("ForceNetUpdate"));
		ASSERT_THAT(IsNotNull(SetNetDormancyFunction,
			TEXT("AActor.SetNetDormancy should be reflected for dormancy coverage")));
		ASSERT_THAT(IsNotNull(FlushNetDormancyFunction,
			TEXT("AActor.FlushNetDormancy should be reflected for dormancy wake coverage")));
		ASSERT_THAT(IsNotNull(ForceNetUpdateFunction,
			TEXT("AActor.ForceNetUpdate should be reflected for network update coverage")));
		if (SetNetDormancyFunction == nullptr
			|| FlushNetDormancyFunction == nullptr
			|| ForceNetUpdateFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(SetNetDormancyFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("AActor.SetNetDormancy should be BlueprintCallable and eligible for AS binding")));
		ASSERT_THAT(IsTrue(FlushNetDormancyFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("AActor.FlushNetDormancy should be BlueprintCallable and eligible for AS binding")));
		ASSERT_THAT(IsTrue(ForceNetUpdateFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("AActor.ForceNetUpdate should be BlueprintCallable and eligible for AS binding")));

		TArray<FProperty*> SetNetDormancyParameters;
		CollectNonReturnParameters(SetNetDormancyFunction, SetNetDormancyParameters);
		ASSERT_THAT(AreEqual(1, SetNetDormancyParameters.Num(),
			TEXT("AActor.SetNetDormancy should expose one dormancy parameter")));
		if (SetNetDormancyParameters.Num() != 1)
		{
			return;
		}

		UEnum* DormancyEnum = FindEnumForProperty(SetNetDormancyParameters[0]);
		ASSERT_THAT(IsNotNull(DormancyEnum,
			TEXT("AActor.SetNetDormancy parameter should preserve ENetDormancy enum metadata")));
		if (DormancyEnum == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FName(TEXT("ENetDormancy")), DormancyEnum->GetFName(),
			TEXT("AActor.SetNetDormancy should use ENetDormancy")));
		ASSERT_THAT(IsFalse(SetNetDormancyFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("AActor.SetNetDormancy should configure dormancy locally rather than route as an RPC")));
		ASSERT_THAT(IsFalse(FlushNetDormancyFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("AActor.FlushNetDormancy should configure dormancy locally rather than route as an RPC")));
		ASSERT_THAT(IsFalse(ForceNetUpdateFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("AActor.ForceNetUpdate should request an update locally rather than route as an RPC")));
        TestRunner->AddInfo(TEXT("Retained native networking: ActorDormancyAndUpdateNativeSurface originalAssertions=12 originalScripts=0"));
	}
};
}
namespace AngelscriptRuntimeNativeNetworkTests
{
TEST_CLASS_WITH_FLAGS(NativeNetworkControls,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(WorldGameStateQueryExecutesOnRealAndNullWorld)
    {
        FNativeNetworkRuntime Program;
        auto* Module=BuildModule(*TestRunner,Program,"ASNativeGameStateControl",FString(TEXT(R"AS(
			bool QueryWorldGameState(UWorld World)
			{
				if (World == null)
					return false;

				AGameStateBase GameState = World.GetGameState();
				return GameState == World.GetGameState();
			}

			bool QueryServerTravelSurface(UWorld World)
			{
				if (World == null)
					return false;

				return World.ServerTravel("/Game/Maps/NetworkingCoverage", false, true);
			}
			)AS"))+TEXT(R"AS(
AGameStateBase ReadWorldGameStateIdentity(UWorld World)
{
    if (World == nullptr)
        return nullptr;
    return World.GetGameState();
}
)AS"));
        if(!TestRunner->TestNotNull(TEXT("Retained GameState module"),Module))return;
        auto* Function=Module->GetFunctionByName("QueryWorldGameState");
        if(!TestRunner->TestNotNull(TEXT("Actual retained GameState query"),Function))return;
        auto* IdentityFunction=Module->GetFunctionByName("ReadWorldGameStateIdentity");
        if(!TestRunner->TestNotNull(TEXT("Actual pointer-returning GameState query"),IdentityFunction))return;
        if(!TestRunner->TestEqual(TEXT("GameState identity query has one World argument"),IdentityFunction->GetParamCount(),asUINT(1)))return;
        FNativeNetworkWorldFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("Real Game World for native GameState oracle"),Fixture.Create()))return;
        if(!TestRunner->TestNotNull(TEXT("Real native GameState"),Fixture.World->GetGameState()))return;
        auto* Engine=Program.Runtime.GetScriptEngine();
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if(!TestRunner->TestNotNull(TEXT("Exact Runtime owner for World query"),Owner))return;
        FAngelscriptEngineScope Scope(*Owner,Fixture.World);
        auto* Context=Engine->CreateContext();
        if(!TestRunner->TestNotNull(TEXT("Owned native World query context"),Context))return;
        ON_SCOPE_EXIT{Context->Release();};
        const auto Invoke=[&](UWorld* World,bool Expected)
        {
            if(!TestRunner->TestEqual(TEXT("Prepare retained GameState query"),Context->Prepare(Function),0))return false;
            if(!TestRunner->TestEqual(TEXT("Pass actual World"),Context->SetArgObject(0,World),0))return false;
            if(!TestRunner->TestEqual(TEXT("Execute retained GameState query"),Context->Execute(),int(asEXECUTION_FINISHED)))return false;
            return TestRunner->TestEqual(TEXT("AS GameState identity query agrees with native"),Context->GetReturnByte()!=0,Expected);
        };
        bool Good=Invoke(Fixture.World,Fixture.World->GetGameState()==Fixture.World->GetGameState());
        Good&=Invoke(nullptr,false);
        const auto ReadIdentity=[&](UWorld* World,AGameStateBase* Expected)
        {
            if(!TestRunner->TestEqual(TEXT("Prepare actual GameState pointer return"),Context->Prepare(IdentityFunction),0))return false;
            if(!TestRunner->TestEqual(TEXT("Pass World for actual GameState pointer"),Context->SetArgObject(0,World),0))return false;
            if(!TestRunner->TestEqual(TEXT("Execute actual GameState pointer query"),Context->Execute(),int(asEXECUTION_FINISHED)))return false;
            return TestRunner->TestEqual(TEXT("AS returns the exact native GameState object"),static_cast<AGameStateBase*>(Context->GetReturnObject()),Expected);
        };
        Good&=ReadIdentity(Fixture.World,Fixture.World->GetGameState());
        Good&=ReadIdentity(nullptr,nullptr);
        if(Good)TestRunner->AddInfo(TEXT("Native network World control: realWorld=1 nativeGameStatePresent=1 scriptQueryExecuted=1 identityMatchesNative=1 nullWorldRejected=1 serverTravelExecuted=0 networkDeliveryClaimed=0"));
    }

    TEST_METHOD(NativeGameModeBlueprintEventsReachScriptAliasesAndPlayerFields)
    {
        FNativeNetworkRuntime Program;
        UClass* Class=CompileScriptModule(*TestRunner,Program,FName(TEXT("ASNativeGameModeCallbacks")),TEXT("GameModeCallbacks.as"),TEXT(R"AS(
UCLASS()
class ANativeNetworkGameModeCallbacks : AGameModeBase
{
    UPROPERTY() int LoginCalls = 0;
    UPROPERTY() int LogoutCalls = 0;
    UPROPERTY() APlayerController LastPlayer = nullptr;
    UPROPERTY() AController LastController = nullptr;

    UFUNCTION(BlueprintOverride)
    void PostLogin(APlayerController NewPlayer)
    {
        LoginCalls += 1;
        LastPlayer = NewPlayer;
    }

    UFUNCTION(BlueprintOverride)
    void OnLogout(AController ExitingController)
    {
        LogoutCalls += 1;
        LastController = ExitingController;
    }
}
)AS"),TEXT("ANativeNetworkGameModeCallbacks"));
        if(!TestRunner->TestNotNull(TEXT("Published script GameMode callback class"),Class))return;
        FNativeNetworkWorldFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("Real World selects script GameMode class"),Fixture.Create(Class)))return;
        auto* Mode=Fixture.World->GetAuthGameMode();
        if(!TestRunner->TestNotNull(TEXT("Actual authority GameMode"),Mode))return;
        if(!TestRunner->TestTrue(TEXT("World authority GameMode has the script class"),Mode->GetClass()==Class))return;
        auto* Player=Fixture.World->SpawnActor<APlayerController>();
        if(!TestRunner->TestNotNull(TEXT("Real World-owned player controller"),Player))return;
        auto* Login=FindFProperty<FIntProperty>(Class,TEXT("LoginCalls"));
        auto* Logout=FindFProperty<FIntProperty>(Class,TEXT("LogoutCalls"));
        auto* LastPlayer=FindFProperty<FObjectPropertyBase>(Class,TEXT("LastPlayer"));
        auto* LastController=FindFProperty<FObjectPropertyBase>(Class,TEXT("LastController"));
        if(!TestRunner->TestNotNull(TEXT("Script login counter"),Login)||!TestRunner->TestNotNull(TEXT("Script logout counter"),Logout)
            ||!TestRunner->TestNotNull(TEXT("Script player reference"),LastPlayer)||!TestRunner->TestNotNull(TEXT("Script controller reference"),LastController))return;
        const int32 BeforeLogin=Login->GetPropertyValue_InContainer(Mode);
        const int32 BeforeLogout=Logout->GetPropertyValue_InContainer(Mode);
        Mode->K2_PostLogin(Player);
        Mode->K2_OnLogout(Player);
        bool Good=TestRunner->TestEqual(TEXT("Native K2_PostLogin reaches script PostLogin once"),Login->GetPropertyValue_InContainer(Mode),BeforeLogin+1);
        Good&=TestRunner->TestEqual(TEXT("Native K2_OnLogout reaches script OnLogout once"),Logout->GetPropertyValue_InContainer(Mode),BeforeLogout+1);
        Good&=TestRunner->TestEqual(TEXT("Script receives actual PlayerController object"),LastPlayer->GetObjectPropertyValue_InContainer(Mode),static_cast<UObject*>(Player));
        Good&=TestRunner->TestEqual(TEXT("Script receives actual Controller object"),LastController->GetObjectPropertyValue_InContainer(Mode),static_cast<UObject*>(Player));
        Good&=TestRunner->TestNull(TEXT("Native Blueprint event dispatch leaves no ambient Engine"),FAngelscriptEngine::TryGetCurrentEngine());
        if(Good)TestRunner->AddInfo(TEXT("Native GameMode callback control: realWorld=1 scriptAuthorityGameModeSelected=1 nativeBlueprintEvents=2 scriptAliases=2 playerObjectIdentity=1 ambientEngine=0 networkLoginProtocolClaimed=0"));
    }

    TEST_METHOD(ScriptDormancyAndUpdateMethodsChangeNativeActorState)
    {
        FNativeNetworkRuntime Program;
        UClass* Class=CompileScriptModule(*TestRunner,Program,FName(TEXT("ASNativeDormancyControl")),TEXT("DormancyControl.as"),TEXT(R"AS(
UCLASS()
class ANativeNetworkDormancyControl : AActor
{
    ANativeNetworkDormancyControl()
    {
        SetReplicates(true);
    }

    UFUNCTION()
    void MakeDormant()
    {
        SetNetDormancy(ENetDormancy::DORM_DormantAll);
        FlushNetDormancy();
        ForceNetUpdate();
    }

    UFUNCTION()
    void MakeAwake()
    {
        SetNetDormancy(ENetDormancy::DORM_Awake);
        ForceNetUpdate();
    }
}
)AS"),TEXT("ANativeNetworkDormancyControl"));
        if(!TestRunner->TestNotNull(TEXT("Published script dormancy class"),Class))return;
        FNetworkActorSpawner Spawner;Spawner.InitializeGameSubsystems();
        AActor* Actor=SpawnScriptActor(*TestRunner,Spawner,Class);
        if(!TestRunner->TestNotNull(TEXT("Actual World-owned dormancy Actor"),Actor))return;
        FProperty* Property=FindFProperty<FProperty>(AActor::StaticClass(),TEXT("NetDormancy"));
        if(!TestRunner->TestNotNull(TEXT("Native dormancy storage"),Property))return;
        auto* Enum=FindEnumForProperty(Property);
        if(!TestRunner->TestNotNull(TEXT("Actual native ENetDormancy"),Enum))return;
        if(!TestRunner->TestEqual(TEXT("Native enum identity"),Enum->GetFName(),FName(TEXT("ENetDormancy"))))return;
        FNumericProperty* Numeric=CastField<FNumericProperty>(Property);
        if(auto* EnumProperty=CastField<FEnumProperty>(Property))Numeric=EnumProperty->GetUnderlyingProperty();
        if(!TestRunner->TestNotNull(TEXT("Native numeric enum storage"),Numeric))return;
        const auto Invoke=[&](const TCHAR* Name,ENetDormancy Expected)
        {
            UFunction* Function=Class->FindFunctionByName(Name);
            if(!TestRunner->TestNotNull(TEXT("Actual script dormancy UFUNCTION"),Function))return false;
            if(!TestRunner->TestEqual(TEXT("Script dormancy call has no parameters"),int32(Function->NumParms),0))return false;
            Actor->ProcessEvent(Function,nullptr);
            const uint64 Actual=Numeric->GetUnsignedIntPropertyValue(Property->ContainerPtrToValuePtr<void>(Actor));
            return TestRunner->TestEqual(TEXT("AS method calls change native dormancy state"),Actual,uint64(Expected));
        };
        bool Good=Invoke(TEXT("MakeDormant"),DORM_DormantAll);
        Good&=Invoke(TEXT("MakeAwake"),DORM_Awake);
        if(Good)TestRunner->AddInfo(TEXT("Native dormancy control: realWorld=1 scriptNativeSetter=1 scriptFlushAndForceUpdate=1 nativeDormancyEnumMatched=1 dormantThenAwake=1 networkDeliveryClaimed=0"));
    }
};
}

#endif
