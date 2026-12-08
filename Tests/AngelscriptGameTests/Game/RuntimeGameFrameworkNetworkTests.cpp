#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Core/AngelscriptEngine.h"
#include "Misc/ScopeExit.h"
#include <type_traits>
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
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

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeGameFrameworkNetworkTests
{
    struct FNativeAsserter
    {
        FAutomationTestBase& Test;
        explicit FNativeAsserter(FAutomationTestBase& InTest):Test(InTest){}
        template<typename T> bool IsNotNull(T* Value,const TCHAR* Message){return Test.TestNotNull(Message,Value);}
        bool IsTrue(bool Value,const TCHAR* Message){return Test.TestTrue(Message,Value);}
        template<typename T> bool AreEqual(T Expected,T Actual,const TCHAR* Message){return Test.TestEqual(Message,Actual,Expected);}
    };
	struct FGameFrameworkNetworkWorldFixture
	{
		AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup InactiveWorldCleanup;
		TStrongObjectPtr<UGameInstance> Instance;
		UWorld* World = nullptr;
		bool Create(UClass* GameModeClass = nullptr)
		{
			if (!GEngine) return false;
			InactiveWorldCleanup.Begin();
			Instance.Reset(NewObject<UGameInstance>(GEngine));
			AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASRuntimeWorld_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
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
			if (Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
			GEngine->ShutdownWorldNetDriver(World);
			World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
			World = nullptr; Instance.Reset();
		}
		~FGameFrameworkNetworkWorldFixture() { Destroy(); }
	};
    struct FGameFrameworkNetworkRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source,const TCHAR* Filename)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-game-framework-network")/Id);
            if(!Test.TestTrue(TEXT("Write retained networking source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASGameFrameworkNetwork_")+Id;
            Runtime.Start(Request);return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FGameFrameworkNetworkRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {
        return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;
    }
    UFunction* FindGeneratedFunction(UClass* OwnerClass,FName FuncName)
    {
        if(UASClass* ScriptClass=Cast<UASClass>(OwnerClass)){OwnerClass=ScriptClass->GetMostUpToDateClass();}
        return OwnerClass!=nullptr?OwnerClass->FindFunctionByName(FuncName):nullptr;
    }

    UClass* FindGeneratedClass(FGameFrameworkNetworkRuntime* Program,const TCHAR* Name)
    {
        return Program!=nullptr?Program->Runtime.FindScriptClass(Name):nullptr;
    }
    struct FNetworkActorSpawner
    {
        FGameFrameworkNetworkWorldFixture Fixture;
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

namespace AngelscriptRuntimeGameFrameworkNetworkTests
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


namespace AngelscriptRuntimeGameFrameworkNetworkTests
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

namespace AngelscriptRuntimeGameFrameworkNetworkTests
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


static bool ExecuteConsoleTravelPrerequisite(FAutomationTestBase& Test,FGameFrameworkNetworkRuntime& Program)
{
    if(!Program.Runtime.IsReady()&&!Program.Start(Test,TEXT("bool ConsoleTravelPrerequisite(APlayerController Controller, ETravelType Travel) { return Controller == null && Travel == ETravelType::TRAVEL_Absolute; }"),TEXT("ConsoleTravelPrerequisite.as")))return false;
    auto* Engine=Program.Runtime.GetScriptEngine();
    if(!Test.TestNotNull(TEXT("Actual console/travel prerequisite SDK engine"),Engine))return false;
    if(!Test.TestEqual(TEXT("One prerequisite source publishes one module"),Engine->GetModuleCount(),asUINT(1)))return false;
    auto* Module=Engine->GetModuleByIndex(0);
    if(!Test.TestNotNull(TEXT("Actual console/travel prerequisite module"),Module))return false;
    auto* Function=Module->GetFunctionByName("ConsoleTravelPrerequisite");
    if(!Test.TestNotNull(TEXT("Implemented SDK name lookup finds positive prerequisite"),Function))return false;
    if(!Test.TestEqual(TEXT("Actual Controller and travel-enum parameter count"),Function->GetParamCount(),asUINT(2)))return false;
    if(!Test.TestEqual(TEXT("Actual prerequisite returns bool"),Function->GetReturnTypeId(),int(asTYPEID_BOOL)))return false;
    auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Engine);
    if(!Test.TestNotNull(TEXT("Exact positive prerequisite Runtime owner"),Owner))return false;
    FAngelscriptEngineScope Scope(*Owner);
    auto* Context=Engine->CreateContext();
    if(!Test.TestNotNull(TEXT("Owned prerequisite execution context"),Context))return false;
    ON_SCOPE_EXIT{Context->Release();};
    const auto Invoke=[&](ETravelType Travel,bool Expected)
    {
        if(!Test.TestEqual(TEXT("Prepare positive console/travel prerequisite"),Context->Prepare(Function),0))return false;
        if(!Test.TestEqual(TEXT("Pass real null Controller argument"),Context->SetArgObject(0,nullptr),0))return false;
        if(!Test.TestEqual(TEXT("Pass native travel-enum argument"),Context->SetArgDWord(1,asDWORD(Travel)),0))return false;
        if(!Test.TestEqual(TEXT("Execute positive console/travel prerequisite"),Context->Execute(),int(asEXECUTION_FINISHED)))return false;
        return Test.TestEqual(TEXT("Script prerequisite distinguishes actual travel values"),Context->GetReturnByte()!=0,Expected);
    };
    bool Good=Invoke(TRAVEL_Absolute,true);Good&=Invoke(TRAVEL_Relative,false);
    return Good;
}

static bool CompileAndExpectFailure(FAutomationTestBase& Test,FGameFrameworkNetworkRuntime& Prerequisite,const TCHAR*,const FString& Source,const TCHAR* Label,TConstArrayView<FString> Diagnostics)
{
    if(!ExecuteConsoleTravelPrerequisite(Test,Prerequisite))return false;
    auto* PrerequisiteEngine=Prerequisite.Runtime.GetScriptEngine();
    const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/game-framework-network-boundaries")/Id);
    if(!Test.TestTrue(TEXT("Write actual console/travel boundary source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/TEXT("ConsoleTravelBoundary.as")))))return false;
    FAngelscriptEngine Candidate;FAngelscriptEngineStartupRequest Request{true,true};
    Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASConsoleTravelBoundary_")+Id;
    Candidate.Start(Request);
    bool Good=Test.TestFalse(Label,Candidate.IsReady());
    Good&=Test.TestEqual(TEXT("Rejected boundary candidate state"),Candidate.GetState(),EAngelscriptEngineState::Failed);
    Good&=Test.TestEqual(TEXT("Rejected boundary source discovered"),Candidate.GetDiscoveredSourceCount(),1);
    Good&=Test.TestEqual(TEXT("Rejected boundary publishes no module"),Candidate.GetPublishedModuleCount(),0);
    Good&=Test.TestNull(TEXT("Rejected boundary releases its SDK engine"),Candidate.GetScriptEngine());
    const bool MemberCall=Source.Contains(TEXT("Controller."));
    for(const FString& Diagnostic:Diagnostics)Good&=Test.TestTrue(*Diagnostic,Candidate.GetDiagnostic().Contains((MemberCall?TEXT("unresolved-member-call:"):TEXT("unresolved-call:"))+Diagnostic));
    Good&=Test.TestTrue(TEXT("Rejected candidate preserves positive prerequisite"),Prerequisite.Runtime.IsReady());
    Good&=Test.TestTrue(TEXT("Rejected candidate preserves the exact prerequisite SDK engine"),Prerequisite.Runtime.GetScriptEngine()==PrerequisiteEngine);
    Good&=ExecuteConsoleTravelPrerequisite(Test,Prerequisite);
    if(Good)Test.AddInfo(FString::Printf(TEXT("Console/travel boundary control: positivePrerequisiteExecuted=1 wrongTravelRejected=1 exactMissingCall=1 failedCandidateReleased=1 prerequisiteStillExecutable=1 memberCall=%d Diagnostic=%s"),int32(MemberCall),*Candidate.GetDiagnostic()));
    return Good;
}

struct FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkBoundaries_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using GameFrameworkNetworkBoundaries = FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkBoundaries_0;

	void GameModeGameStateAndPlayerStateStaticSurface()
	{
		FGameFrameworkNetworkRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_GameFrameworkStaticSurface"));

		UClass* GameModeClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingGameFrameworkStaticSurface.as"),
			ASTEST_AS(R"AS(
			UCLASS(Blueprintable)
			class ACoverageNetworkingStaticGameMode : AGameModeBase
			{
				UPROPERTY()
				int LoginCount = 0;

				UFUNCTION()
				void RecordPostLogin(APlayerController NewPlayer)
				{
					if (NewPlayer != nullptr)
						LoginCount += 1;
				}

				UFUNCTION()
				void RecordLogout(AController Exiting)
				{
					if (Exiting != nullptr)
						LoginCount -= 1;
				}
			}

			UCLASS(Blueprintable)
			class ACoverageNetworkingStaticGameState : AGameStateBase
			{
				UPROPERTY(Replicated)
				int MatchSeconds = 0;

				UPROPERTY(ReplicatedUsing=OnRep_TeamScore)
				int TeamScore = 0;

				UFUNCTION()
				void OnRep_TeamScore()
				{
				}
			}

			UCLASS(Blueprintable)
			class ACoverageNetworkingStaticPlayerState : APlayerState
			{
				UPROPERTY(Replicated)
				int ScoreBucket = 0;

				UPROPERTY(ReplicatedUsing=OnRep_DisplayName)
				FString DisplayName = "Player";

				UFUNCTION()
				void OnRep_DisplayName()
				{
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingStaticGameMode"));
		ASSERT_THAT(IsNotNull(GameModeClass, TEXT("networking static GameMode class should compile")));
		if (GameModeClass == nullptr)
		{
			return;
		}

		UClass* GameStateClass = FindGeneratedClass(&Engine, TEXT("ACoverageNetworkingStaticGameState"));
		UClass* PlayerStateClass = FindGeneratedClass(&Engine, TEXT("ACoverageNetworkingStaticPlayerState"));
		ASSERT_THAT(IsNotNull(GameStateClass, TEXT("networking static GameState class should compile")));
		ASSERT_THAT(IsNotNull(PlayerStateClass, TEXT("networking static PlayerState class should compile")));
		if (GameStateClass == nullptr || PlayerStateClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(GameModeClass->IsChildOf(AGameModeBase::StaticClass()),
			TEXT("AS GameMode should derive from AGameModeBase")));
		ASSERT_THAT(IsTrue(GameStateClass->IsChildOf(AGameStateBase::StaticClass()),
			TEXT("AS GameState should derive from AGameStateBase")));
		ASSERT_THAT(IsTrue(PlayerStateClass->IsChildOf(APlayerState::StaticClass()),
			TEXT("AS PlayerState should derive from APlayerState")));

		using namespace AngelscriptRuntimeGameFrameworkNetworkTests;
		UFunction* RecordPostLoginFunction = RequireGeneratedFunction(*TestRunner, GameModeClass, TEXT("RecordPostLogin"));
		UFunction* RecordLogoutFunction = RequireGeneratedFunction(*TestRunner, GameModeClass, TEXT("RecordLogout"));
		ASSERT_THAT(IsNotNull(RecordPostLoginFunction,
			TEXT("GameMode login-style function should be generated with PlayerController parameter")));
		ASSERT_THAT(IsNotNull(RecordLogoutFunction,
			TEXT("GameMode logout-style function should be generated with Controller parameter")));
		if (RecordPostLoginFunction == nullptr || RecordLogoutFunction == nullptr)
		{
			return;
		}

		TArray<FProperty*> LoginParameters;
		TArray<FProperty*> LogoutParameters;
		CollectNonReturnParameters(RecordPostLoginFunction, LoginParameters);
		CollectNonReturnParameters(RecordLogoutFunction, LogoutParameters);
		ASSERT_THAT(AreEqual(1, LoginParameters.Num(),
			TEXT("GameMode login-style function should expose one PlayerController parameter")));
		ASSERT_THAT(AreEqual(1, LogoutParameters.Num(),
			TEXT("GameMode logout-style function should expose one Controller parameter")));
		if (LoginParameters.Num() != 1 || LogoutParameters.Num() != 1)
		{
			return;
		}

		FObjectProperty* LoginPlayerProperty = CastField<FObjectProperty>(LoginParameters[0]);
		FObjectProperty* LogoutControllerProperty = CastField<FObjectProperty>(LogoutParameters[0]);
		ASSERT_THAT(IsNotNull(LoginPlayerProperty,
			TEXT("GameMode login-style parameter should be an object property")));
		ASSERT_THAT(IsNotNull(LogoutControllerProperty,
			TEXT("GameMode logout-style parameter should be an object property")));
		if (LoginPlayerProperty == nullptr || LogoutControllerProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(APlayerController::StaticClass(), LoginPlayerProperty->PropertyClass,
			TEXT("GameMode login-style parameter should preserve APlayerController type")));
		ASSERT_THAT(AreEqual(AController::StaticClass(), LogoutControllerProperty->PropertyClass,
			TEXT("GameMode logout-style parameter should preserve AController type")));

		const struct FReplicatedClassCase
		{
			UClass* ScriptClass;
			FName ReplicatedName;
			FName RepNotifyName;
			FName RepNotifyFunctionName;
			const TCHAR* Context;
		} ReplicatedClasses[] = {
			{ GameStateClass, TEXT("MatchSeconds"), TEXT("TeamScore"), TEXT("OnRep_TeamScore"), TEXT("GameState") },
			{ PlayerStateClass, TEXT("ScoreBucket"), TEXT("DisplayName"), TEXT("OnRep_DisplayName"), TEXT("PlayerState") },
		};

		for (const FReplicatedClassCase& TestCase : ReplicatedClasses)
		{
			FProperty* ReplicatedProperty = RequireGeneratedProperty(*TestRunner, TestCase.ScriptClass, TestCase.ReplicatedName);
			FProperty* RepNotifyProperty = RequireGeneratedProperty(*TestRunner, TestCase.ScriptClass, TestCase.RepNotifyName);
			UFunction* RepNotifyFunction = RequireGeneratedFunction(*TestRunner, TestCase.ScriptClass, TestCase.RepNotifyFunctionName);
			ASSERT_THAT(IsNotNull(ReplicatedProperty,
				*FString::Printf(TEXT("%s replicated property should be generated"), TestCase.Context)));
			ASSERT_THAT(IsNotNull(RepNotifyProperty,
				*FString::Printf(TEXT("%s RepNotify property should be generated"), TestCase.Context)));
			ASSERT_THAT(IsNotNull(RepNotifyFunction,
				*FString::Printf(TEXT("%s RepNotify function should be generated"), TestCase.Context)));
			if (ReplicatedProperty == nullptr || RepNotifyProperty == nullptr || RepNotifyFunction == nullptr)
			{
				continue;
			}

			ASSERT_THAT(IsTrue(ReplicatedProperty->HasAnyPropertyFlags(CPF_Net),
				*FString::Printf(TEXT("%s replicated property should carry CPF_Net"), TestCase.Context)));
			ASSERT_THAT(IsTrue(RepNotifyProperty->HasAnyPropertyFlags(CPF_Net),
				*FString::Printf(TEXT("%s RepNotify property should carry CPF_Net"), TestCase.Context)));
			ASSERT_THAT(IsTrue(RepNotifyProperty->HasAnyPropertyFlags(CPF_RepNotify),
				*FString::Printf(TEXT("%s RepNotify property should carry CPF_RepNotify"), TestCase.Context)));
			ASSERT_THAT(AreEqual(TestCase.RepNotifyFunctionName,
				RepNotifyProperty->RepNotifyFunc,
				*FString::Printf(TEXT("%s RepNotify property should preserve callback name"), TestCase.Context)));
			ASSERT_THAT(IsFalse(RepNotifyFunction->HasAnyFunctionFlags(FUNC_Net),
				*FString::Printf(TEXT("%s RepNotify function should not be a routed RPC"), TestCase.Context)));

			UASClass* ScriptASClass = Cast<UASClass>(TestCase.ScriptClass);
			ASSERT_THAT(IsNotNull(ScriptASClass,
				*FString::Printf(TEXT("%s class should be backed by UASClass"), TestCase.Context)));
			if (ScriptASClass == nullptr)
			{
				continue;
			}

			TArray<FLifetimeProperty> LifetimeProperties;
			ScriptASClass->GetLifetimeScriptReplicationList(LifetimeProperties);
			const TSet<FName> LifetimePropertyNames = CollectReplicatedPropertyNames(TestCase.ScriptClass, LifetimeProperties);
			ASSERT_THAT(AreEqual(2, LifetimeProperties.Num(),
				*FString::Printf(TEXT("%s lifetime list should include both replicated properties"), TestCase.Context)));
			ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(TestCase.ReplicatedName),
				*FString::Printf(TEXT("%s lifetime list should include the plain replicated property"), TestCase.Context)));
			ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(TestCase.RepNotifyName),
				*FString::Printf(TEXT("%s lifetime list should include the RepNotify property"), TestCase.Context)));
		}
        TestRunner->AddInfo(TEXT("Retained GameFramework network boundary: GameModeGameStateAndPlayerStateStaticSurface originalAssertions=26 originalScripts=1"));
	}
	void ReplicationMetadataStaticSurface()
	{
		FGameFrameworkNetworkRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_StaticReplicationSurface"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingStaticReplicationSurface.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingStaticReplicationActor : AActor
			{
				ACoverageNetworkingStaticReplicationActor()
				{
					SetReplicates(true);
					SetReplicateMovement(true);
				}

				UPROPERTY(Replicated)
				int UnconditionalValue = 1;

				UPROPERTY(ReplicatedUsing=OnRep_TrackedValue)
				int TrackedValue = 2;

				UPROPERTY(Replicated, ReplicationCondition=InitialOnly)
				int InitialOnlyValue = 3;

				UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
				int OwnerOnlyValue = 4;

				UPROPERTY(Replicated, ReplicationCondition=SkipOwner)
				int SkipOwnerValue = 5;

				UPROPERTY(Replicated, ReplicationCondition=AutonomousOnly)
				int AutonomousOnlyValue = 6;

				UPROPERTY(Replicated, ReplicationCondition=ReplayOrOwner)
				int ReplayOrOwnerValue = 7;

				UPROPERTY(Replicated, ReplicationCondition=Custom)
				int CustomValue = 8;

				UFUNCTION()
				void OnRep_TrackedValue()
				{
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingStaticReplicationActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("static replication surface actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* DefaultActor = Cast<AActor>(ScriptClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(DefaultActor, TEXT("static replication surface CDO should be an actor")));
		if (DefaultActor == nullptr)
		{
			return;
		}

		// NOTE: This case validates replicated-property metadata and lifetime lists only.
		// Historical source described a native-CDO boundary; the user-selected Runtime now
		// also applies script method defaults to the CDO. This original case remains metadata-only.

		using namespace AngelscriptRuntimeGameFrameworkNetworkTests;

		struct FReplicationStaticCase
		{
			FName PropertyName;
			ELifetimeCondition ExpectedCondition;
			bool bExpectedRepNotify;
		};

		const FReplicationStaticCase TestCases[] = {
			{ TEXT("UnconditionalValue"), COND_None, false },
			{ TEXT("TrackedValue"), COND_None, true },
			{ TEXT("InitialOnlyValue"), COND_InitialOnly, false },
			{ TEXT("OwnerOnlyValue"), COND_OwnerOnly, false },
			{ TEXT("SkipOwnerValue"), COND_SkipOwner, false },
			{ TEXT("AutonomousOnlyValue"), COND_AutonomousOnly, false },
			{ TEXT("ReplayOrOwnerValue"), COND_ReplayOrOwner, false },
			{ TEXT("CustomValue"), COND_Custom, false },
		};

		for (const FReplicationStaticCase& TestCase : TestCases)
		{
			FProperty* Property = RequireGeneratedProperty(*TestRunner, ScriptClass, TestCase.PropertyName);
			ASSERT_THAT(IsNotNull(Property,
				*FString::Printf(TEXT("%s should be generated"), *TestCase.PropertyName.ToString())));
			if (Property == nullptr)
			{
				continue;
			}

			ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_Net),
				*FString::Printf(TEXT("%s should carry CPF_Net"), *TestCase.PropertyName.ToString())));
			ASSERT_THAT(AreEqual(TestCase.ExpectedCondition,
				Property->GetBlueprintReplicationCondition(),
				*FString::Printf(TEXT("%s should preserve its replication condition"), *TestCase.PropertyName.ToString())));
			ASSERT_THAT(AreEqual(TestCase.bExpectedRepNotify,
				Property->HasAnyPropertyFlags(CPF_RepNotify),
				*FString::Printf(TEXT("%s RepNotify flag should match its specifier"), *TestCase.PropertyName.ToString())));
		}

		FProperty* TrackedValueProperty = RequireGeneratedProperty(*TestRunner, ScriptClass, TEXT("TrackedValue"));
		ASSERT_THAT(IsNotNull(TrackedValueProperty, TEXT("TrackedValue property should be available for RepNotify assertions")));
		if (TrackedValueProperty != nullptr)
		{
			ASSERT_THAT(AreEqual(FName(TEXT("OnRep_TrackedValue")),
				TrackedValueProperty->RepNotifyFunc,
				TEXT("ReplicatedUsing should preserve the RepNotify callback name")));
		}

		UFunction* RepNotifyFunction = RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("OnRep_TrackedValue"));
		ASSERT_THAT(IsNotNull(RepNotifyFunction, TEXT("RepNotify callback should be generated")));
		if (RepNotifyFunction != nullptr)
		{
			ASSERT_THAT(IsFalse(RepNotifyFunction->HasAnyFunctionFlags(FUNC_Net),
				TEXT("RepNotify callback should not be generated as a routed RPC")));
		}

		UASClass* ScriptASClass = Cast<UASClass>(ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptASClass, TEXT("static replication surface class should be backed by UASClass")));
		if (ScriptASClass == nullptr)
		{
			return;
		}

		TArray<FLifetimeProperty> LifetimeProperties;
		ScriptASClass->GetLifetimeScriptReplicationList(LifetimeProperties);
		const TSet<FName> LifetimePropertyNames = CollectReplicatedPropertyNames(ScriptClass, LifetimeProperties);

		ASSERT_THAT(AreEqual(static_cast<int32>(UE_ARRAY_COUNT(TestCases)), LifetimeProperties.Num(),
			TEXT("lifetime replication list should include every static replicated property")));
		for (const FReplicationStaticCase& TestCase : TestCases)
		{
			ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(TestCase.PropertyName),
				*FString::Printf(TEXT("lifetime replication list should include %s"), *TestCase.PropertyName.ToString())));
		}
        TestRunner->AddInfo(TEXT("Retained GameFramework network boundary: ReplicationMetadataStaticSurface originalAssertions=13 originalScripts=1"));
	}

	void NetworkConsoleAndClientTravelBoundaries()
	{
		FGameFrameworkNetworkRuntime Engine;

		const TArray<FString> GlobalConsoleDiagnostics = { TEXT("ConsoleCommand") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageNetworking_GlobalNetConsoleUnsupported"),
			ASTEST_AS(R"AS(
				void TryNetworkConsoleCommands()
				{
					ConsoleCommand("Net PktLag=100");
					ConsoleCommand("Net PktLoss=10");
					ConsoleCommand("stat net");
					ConsoleCommand("stat netgraph");
					ConsoleCommand("Log LogNet Verbose");
					ConsoleCommand("Log LogNetTraffic Verbose");
					ConsoleCommand("Log LogRep Verbose");
				}
				)AS"),
			TEXT("network console execution helpers should remain outside direct AS exposure"),
			MakeArrayView(GlobalConsoleDiagnostics)),
			TEXT("global network console command execution should compile-fail at the documented AS boundary")));

		const TArray<FString> PlayerControllerConsoleDiagnostics = { TEXT("ConsoleCommand") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageNetworking_PlayerControllerNetConsoleUnsupported"),
			ASTEST_AS(R"AS(
				void TryPlayerControllerNetworkConsoleCommands(APlayerController Controller)
				{
					Controller.ConsoleCommand("Net PktLag=100");
					Controller.ConsoleCommand("Net PktLoss=10");
					Controller.ConsoleCommand("stat net");
					Controller.ConsoleCommand("stat netgraph");
				}
				)AS"),
			TEXT("APlayerController ConsoleCommand should remain outside direct AS exposure"),
			MakeArrayView(PlayerControllerConsoleDiagnostics)),
			TEXT("player-controller network console command execution should compile-fail at the documented AS boundary")));

		const TArray<FString> ClientTravelDiagnostics = { TEXT("ClientTravel") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageNetworking_ClientTravelUnsupported"),
			ASTEST_AS(R"AS(
				void TryClientTravel(APlayerController Controller)
				{
					Controller.ClientTravel("/Game/Maps/NetworkingCoverage", ETravelType::TRAVEL_Absolute);
				}
				)AS"),
			TEXT("APlayerController.ClientTravel wrapper is a native UFUNCTION boundary, not direct AS surface"),
			MakeArrayView(ClientTravelDiagnostics)),
			TEXT("ClientTravel wrapper should compile-fail as a documented AS boundary")));

		UFunction* ClientTravelFunction = APlayerController::StaticClass()->FindFunctionByName(TEXT("ClientTravel"));
		UFunction* ClientTravelInternalFunction = APlayerController::StaticClass()->FindFunctionByName(TEXT("ClientTravelInternal"));
		UFunction* ConsoleCommandFunction = APlayerController::StaticClass()->FindFunctionByName(TEXT("ConsoleCommand"));
		ASSERT_THAT(IsNotNull(ClientTravelFunction,
			TEXT("native APlayerController.ClientTravel wrapper should exist for the client-travel boundary")));
		ASSERT_THAT(IsNotNull(ClientTravelInternalFunction,
			TEXT("native APlayerController.ClientTravelInternal RPC should exist for client-travel metadata")));
		ASSERT_THAT(IsNull(ConsoleCommandFunction,
			TEXT("native APlayerController.ConsoleCommand should remain outside UFUNCTION reflection")));
		if (ClientTravelFunction == nullptr || ClientTravelInternalFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(ClientTravelFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("ClientTravel wrapper should not be bound through BlueprintCallable AS fallback")));
		ASSERT_THAT(IsTrue(ClientTravelInternalFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("ClientTravelInternal should remain a routed network function")));
		ASSERT_THAT(IsTrue(ClientTravelInternalFunction->HasAnyFunctionFlags(FUNC_NetClient),
			TEXT("ClientTravelInternal should remain a client RPC")));
		ASSERT_THAT(IsTrue(ClientTravelInternalFunction->HasAnyFunctionFlags(FUNC_NetReliable),
			TEXT("ClientTravelInternal should remain reliable")));
        TestRunner->AddInfo(TEXT("Retained GameFramework network boundary: NetworkConsoleAndClientTravelBoundaries originalAssertions=10 originalScripts=3"));
	}

	void GameStatePlayerArrayAndPlayerStateIdentitySurface()
	{
		FGameFrameworkNetworkRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_GameStatePlayerSurface"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingGameStatePlayerSurface.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingGameStatePlayerSurface : AActor
			{
				UFUNCTION()
				int QueryGameStateAndPlayerState(AGameStateBase GameState, APlayerState PlayerState)
				{
					int Mask = 0;

					if (GameState != nullptr && GameState.PlayerArray.Num() >= 0)
						Mask |= 1;
					if (PlayerState != nullptr)
					{
						if (PlayerState.GetPlayerName().Len() >= 0)
							Mask |= 2;
						if (PlayerState.GetScore() >= 0.0f)
							Mask |= 4;
					}

					return Mask;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingGameStatePlayerSurface"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GameState/PlayerState networking surface actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FArrayProperty* PlayerArrayProperty = FindFProperty<FArrayProperty>(AGameStateBase::StaticClass(), TEXT("PlayerArray"));
		ASSERT_THAT(IsNotNull(PlayerArrayProperty,
			TEXT("AGameStateBase.PlayerArray should be reflected for static networking coverage")));
		if (PlayerArrayProperty == nullptr)
		{
			return;
		}

		FObjectPropertyBase* PlayerArrayInnerProperty = CastField<FObjectPropertyBase>(PlayerArrayProperty->Inner);
		ASSERT_THAT(IsNotNull(PlayerArrayInnerProperty,
			TEXT("AGameStateBase.PlayerArray should contain object references")));
		if (PlayerArrayInnerProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(APlayerState::StaticClass(), PlayerArrayInnerProperty->PropertyClass,
			TEXT("AGameStateBase.PlayerArray should contain APlayerState entries")));

		FProperty* ScoreProperty = FindFProperty<FProperty>(APlayerState::StaticClass(), TEXT("Score"));
		FProperty* PlayerNameProperty = FindFProperty<FProperty>(APlayerState::StaticClass(), TEXT("PlayerNamePrivate"));
		UFunction* GetPlayerNameFunction = APlayerState::StaticClass()->FindFunctionByName(TEXT("GetPlayerName"));
		UFunction* GetScoreFunction = APlayerState::StaticClass()->FindFunctionByName(TEXT("GetScore"));
		ASSERT_THAT(IsNotNull(ScoreProperty, TEXT("APlayerState.Score should exist as a replicated native property")));
		ASSERT_THAT(IsNotNull(PlayerNameProperty, TEXT("APlayerState.PlayerNamePrivate should exist as a replicated native property")));
		ASSERT_THAT(IsNotNull(GetPlayerNameFunction, TEXT("APlayerState.GetPlayerName should be reflected")));
		ASSERT_THAT(IsNotNull(GetScoreFunction, TEXT("APlayerState.GetScore should be reflected")));
		if (ScoreProperty == nullptr
			|| PlayerNameProperty == nullptr
			|| GetPlayerNameFunction == nullptr
			|| GetScoreFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ScoreProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("APlayerState.Score should be replicated")));
		ASSERT_THAT(IsTrue(ScoreProperty->HasAnyPropertyFlags(CPF_RepNotify),
			TEXT("APlayerState.Score should use RepNotify")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_Score")),
			ScoreProperty->RepNotifyFunc,
			TEXT("APlayerState.Score should preserve OnRep_Score metadata")));
		ASSERT_THAT(IsTrue(PlayerNameProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("APlayerState.PlayerNamePrivate should be replicated")));
		ASSERT_THAT(IsTrue(PlayerNameProperty->HasAnyPropertyFlags(CPF_RepNotify),
			TEXT("APlayerState.PlayerNamePrivate should use RepNotify")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_PlayerName")),
			PlayerNameProperty->RepNotifyFunc,
			TEXT("APlayerState.PlayerNamePrivate should preserve OnRep_PlayerName metadata")));
		ASSERT_THAT(IsTrue(GetPlayerNameFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable | FUNC_BlueprintPure),
			TEXT("APlayerState.GetPlayerName should be AS-bindable through BlueprintCallable or BlueprintPure")));
		ASSERT_THAT(IsTrue(GetScoreFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable | FUNC_BlueprintPure),
			TEXT("APlayerState.GetScore BlueprintGetter should be AS-bindable through BlueprintCallable or BlueprintPure")));
        TestRunner->AddInfo(TEXT("Retained GameFramework network boundary: GameStatePlayerArrayAndPlayerStateIdentitySurface originalAssertions=16 originalScripts=1"));
	}

};

TEST_CASE("AngelscriptBind.Game.GameFrameworkNetworkBoundaries.GameModeGameStateAndPlayerStateStaticSurface", "[Game][GameFrameworkNetworkBoundaries]")
{
	FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkBoundaries_0 FixtureInstance;
	FixtureInstance.GameModeGameStateAndPlayerStateStaticSurface();
}
TEST_CASE("AngelscriptBind.Game.GameFrameworkNetworkBoundaries.ReplicationMetadataStaticSurface", "[Game][GameFrameworkNetworkBoundaries]")
{
	FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkBoundaries_0 FixtureInstance;
	FixtureInstance.ReplicationMetadataStaticSurface();
}
TEST_CASE("AngelscriptBind.Game.GameFrameworkNetworkBoundaries.NetworkConsoleAndClientTravelBoundaries", "[Game][GameFrameworkNetworkBoundaries]")
{
	FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkBoundaries_0 FixtureInstance;
	FixtureInstance.NetworkConsoleAndClientTravelBoundaries();
}
TEST_CASE("AngelscriptBind.Game.GameFrameworkNetworkBoundaries.GameStatePlayerArrayAndPlayerStateIdentitySurface", "[Game][GameFrameworkNetworkBoundaries]")
{
	FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkBoundaries_0 FixtureInstance;
	FixtureInstance.GameStatePlayerArrayAndPlayerStateIdentitySurface();
}

}
namespace AngelscriptRuntimeGameFrameworkNetworkTests
{
struct FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkControls_1 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using GameFrameworkNetworkControls = FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkControls_1;

    void PlayerStateValuesAndPlayerArrayReadsFollowNativeChanges()
    {
        FGameFrameworkNetworkRuntime Program;
        FString Source=ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingGameStatePlayerSurface : AActor
			{
				UFUNCTION()
				int QueryGameStateAndPlayerState(AGameStateBase GameState, APlayerState PlayerState)
				{
					int Mask = 0;

					if (GameState != nullptr && GameState.PlayerArray.Num() >= 0)
						Mask |= 1;
					if (PlayerState != nullptr)
					{
						if (PlayerState.GetPlayerName().Len() >= 0)
							Mask |= 2;
						if (PlayerState.GetScore() >= 0.0f)
							Mask |= 4;
					}

					return Mask;
				}
			}
			)AS");
        Source+=TEXT(R"AS(
UCLASS()
class UGameFrameworkNetworkValueReaders : UObject
{
    UFUNCTION()
    FString ReadPlayerName(APlayerState Player) { return Player.GetPlayerName(); }

    UFUNCTION()
    float64 ReadPlayerScore(APlayerState Player) { return Player.GetScore(); }

    UFUNCTION()
    int ReadPlayerCount(AGameStateBase State) { return State.PlayerArray.Num(); }

    UFUNCTION()
    APlayerState ReadPlayerAt(AGameStateBase State, int Index)
    {
        if (State == nullptr || Index < 0 || Index >= State.PlayerArray.Num()) return nullptr;
        return State.PlayerArray[Index];
    }
}
)AS");
        UClass* ActorClass=CompileScriptModule(*TestRunner,Program,FName(TEXT("ASPlayerValuesControl")),TEXT("PlayerValues.as"),Source,TEXT("ACoverageNetworkingGameStatePlayerSurface"));
        if(!TestRunner->TestNotNull(TEXT("Retained actual player-surface class"),ActorClass))return;
        UClass* ReaderClass=FindGeneratedClass(&Program,TEXT("UGameFrameworkNetworkValueReaders"));
        if(!TestRunner->TestNotNull(TEXT("Actual scalar/array reader class"),ReaderClass))return;
        FNetworkActorSpawner Spawner;Spawner.InitializeGameSubsystems();
        if(!TestRunner->TestTrue(TEXT("Real Game World for PlayerState values"),Spawner.Initialized))return;
        AActor* Actor=SpawnScriptActor(*TestRunner,Spawner,ActorClass);
        AGameStateBase* State=Spawner.Fixture.World->GetGameState();
        APlayerState* Player=Spawner.Fixture.World->SpawnActor<APlayerState>();
        if(!TestRunner->TestNotNull(TEXT("Real script surface Actor"),Actor)||!TestRunner->TestNotNull(TEXT("Real native GameState"),State)
            ||!TestRunner->TestNotNull(TEXT("Real native PlayerState"),Player))return;
        State->AddPlayerState(Player);
        if(!TestRunner->TestTrue(TEXT("Native player array contains the actual PlayerState"),State->PlayerArray.Contains(Player)))return;
        Player->SetPlayerName(TEXT("NativeNetworkPlayer"));
        Player->SetScore(27.5f);
        TStrongObjectPtr<UObject> Reader(NewObject<UObject>(GetTransientPackage(),ReaderClass));
        if(!TestRunner->TestNotNull(TEXT("Real new Runtime reader object"),Reader.Get()))return;
        const auto InvokeReader=[&](const TCHAR* Name,UObject* Argument,const TCHAR* ArgumentName,TFunctionRef<bool(FProperty*,const void*)> Verify)
        {
            UFunction* Function=ReaderClass->FindFunctionByName(Name);
            if(!TestRunner->TestNotNull(TEXT("Actual reflected player reader"),Function))return false;
            auto* Input=FindFProperty<FObjectPropertyBase>(Function,ArgumentName);
            FProperty* Return=FindReturnProperty(Function);
            if(!TestRunner->TestNotNull(TEXT("Actual native object argument"),Input)||!TestRunner->TestNotNull(TEXT("Actual reflected return value"),Return))return false;
            if(Argument&&!TestRunner->TestTrue(TEXT("Reader native argument type"),Argument->IsA(Input->PropertyClass)))return false;
            FStructOnScope Parameters(Function);
            Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),Argument);
            Reader->ProcessEvent(Function,Parameters.GetStructMemory());
            return Verify(Return,Parameters.GetStructMemory());
        };
        const auto ReadName=[&]()
        {
            return InvokeReader(TEXT("ReadPlayerName"),Player,TEXT("Player"),[&](FProperty* Return,const void* Parameters)
            {
                auto* String=CastField<FStrProperty>(Return);
                return TestRunner->TestNotNull(TEXT("Actual FString return storage"),String)
                    &&TestRunner->TestEqual(TEXT("AS name matches current native name"),String->GetPropertyValue_InContainer(Parameters),Player->GetPlayerName());
            });
        };
        const auto ReadScore=[&]()
        {
            return InvokeReader(TEXT("ReadPlayerScore"),Player,TEXT("Player"),[&](FProperty* Return,const void* Parameters)
            {
                auto* Number=CastField<FDoubleProperty>(Return);
                return TestRunner->TestNotNull(TEXT("Explicit float64 return storage"),Number)
                    &&TestRunner->TestEqual(TEXT("AS score matches current native score"),Number->GetPropertyValue_InContainer(Parameters),double(Player->GetScore()));
            });
        };
        const auto ReadCount=[&]()
        {
            return InvokeReader(TEXT("ReadPlayerCount"),State,TEXT("State"),[&](FProperty* Return,const void* Parameters)
            {
                auto* Count=CastField<FIntProperty>(Return);
                return TestRunner->TestNotNull(TEXT("Actual player count return storage"),Count)
                    &&TestRunner->TestEqual(TEXT("AS array count matches current native count"),Count->GetPropertyValue_InContainer(Parameters),State->PlayerArray.Num());
            });
        };
        const auto ReadPlayerAt=[&](AGameStateBase* StateArgument,int32 Index)
        {
            UFunction* Function=ReaderClass->FindFunctionByName(TEXT("ReadPlayerAt"));
            if(!TestRunner->TestNotNull(TEXT("Actual reflected native-array element reader"),Function))return false;
            auto* StateInput=FindFProperty<FObjectPropertyBase>(Function,TEXT("State"));
            auto* IndexInput=FindFProperty<FIntProperty>(Function,TEXT("Index"));
            auto* Return=CastField<FObjectPropertyBase>(FindReturnProperty(Function));
            if(!TestRunner->TestNotNull(TEXT("Actual array owner argument"),StateInput)
                ||!TestRunner->TestNotNull(TEXT("Actual element index argument"),IndexInput)
                ||!TestRunner->TestNotNull(TEXT("Actual native object return storage"),Return))return false;
            FStructOnScope Parameters(Function);
            StateInput->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),StateArgument);
            IndexInput->SetPropertyValue_InContainer(Parameters.GetStructMemory(),Index);
            Reader->ProcessEvent(Function,Parameters.GetStructMemory());
            APlayerState* Expected=StateArgument&&StateArgument->PlayerArray.IsValidIndex(Index)
                ?StateArgument->PlayerArray[Index].Get():nullptr;
            return TestRunner->TestEqual(TEXT("AS array element identity matches native TObjectPtr storage"),
                Return->GetObjectPropertyValue_InContainer(Parameters.GetStructMemory()),static_cast<UObject*>(Expected));
        };
        const auto QueryRetained=[&](AGameStateBase* StateArgument,APlayerState* PlayerArgument,int32 Expected)
        {
            UFunction* Function=ActorClass->FindFunctionByName(TEXT("QueryGameStateAndPlayerState"));
            if(!TestRunner->TestNotNull(TEXT("Actual retained native surface query"),Function))return false;
            auto* StateInput=FindFProperty<FObjectPropertyBase>(Function,TEXT("GameState"));
            auto* PlayerInput=FindFProperty<FObjectPropertyBase>(Function,TEXT("PlayerState"));
            auto* Return=CastField<FIntProperty>(FindReturnProperty(Function));
            if(!TestRunner->TestNotNull(TEXT("Retained State input"),StateInput)||!TestRunner->TestNotNull(TEXT("Retained Player input"),PlayerInput)
                ||!TestRunner->TestNotNull(TEXT("Retained query return"),Return))return false;
            FStructOnScope Parameters(Function);
            StateInput->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),StateArgument);
            PlayerInput->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),PlayerArgument);
            Actor->ProcessEvent(Function,Parameters.GetStructMemory());
            return TestRunner->TestEqual(TEXT("Retained AS query executes against actual native objects"),Return->GetPropertyValue_InContainer(Parameters.GetStructMemory()),Expected);
        };
        int32 Expected=State->PlayerArray.Num()>=0?1:0;
        if(Player->GetPlayerName().Len()>=0)Expected|=2;
        if(Player->GetScore()>=0.0f)Expected|=4;
        bool Good=ReadName();Good&=ReadScore();Good&=ReadCount();
        const int32 PlayerIndex=State->PlayerArray.IndexOfByKey(Player);
        if(!TestRunner->TestTrue(TEXT("Native player index is valid before element read"),PlayerIndex!=INDEX_NONE))return;
        Good&=ReadPlayerAt(State,PlayerIndex);Good&=ReadPlayerAt(nullptr,0);
        Good&=ReadPlayerAt(State,-1);Good&=ReadPlayerAt(State,State->PlayerArray.Num());
        Good&=QueryRetained(State,Player,Expected);Good&=QueryRetained(nullptr,nullptr,0);
        Player->SetPlayerName(TEXT("ChangedNetworkPlayer"));Player->SetScore(71.25f);
        State->RemovePlayerState(Player);
        if(!TestRunner->TestFalse(TEXT("Native removal is observable before repeated AS query"),State->PlayerArray.Contains(Player)))return;
        Good&=ReadName();Good&=ReadScore();Good&=ReadCount();
        Good&=ReadPlayerAt(State,PlayerIndex);
        State->AddPlayerState(Player);
        const int32 ReaddedIndex=State->PlayerArray.IndexOfByKey(Player);
        if(!TestRunner->TestTrue(TEXT("Native player readdition has a valid index"),ReaddedIndex!=INDEX_NONE))return;
        Good&=ReadCount();Good&=ReadPlayerAt(State,ReaddedIndex);
        if(Good)TestRunner->AddInfo(TEXT("GameFramework native PlayerArray control: nativeTObjectPtrElements=1 actualObjectIdentity=1 nullAndBoundsHandled=1 removalAndReaddObserved=1 networkDeliveryClaimed=0"));
        if(Good)TestRunner->AddInfo(TEXT("GameFramework native values control: realWorld=1 playerStatePresent=1 retainedQueryExecuted=1 nullArgumentsHandled=1 namesMatchNative=1 scoresMatchNative=1 arrayCountMatchesNative=1 nativeChangesObserved=1 networkDeliveryClaimed=0"));
    }
};

TEST_CASE("AngelscriptBind.Game.GameFrameworkNetworkControls.PlayerStateValuesAndPlayerArrayReadsFollowNativeChanges", "[Game][GameFrameworkNetworkControls]")
{
	FBindFixture_RuntimeGameFrameworkNetworkTests_GameFrameworkNetworkControls_1 FixtureInstance;
	FixtureInstance.PlayerStateValuesAndPlayerArrayReadsFollowNativeChanges();
}

}

#endif
