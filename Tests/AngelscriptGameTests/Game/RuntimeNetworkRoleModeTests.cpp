#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Core/AngelscriptEngine.h"
#include "Misc/ScopeExit.h"
#include <type_traits>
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
namespace AngelscriptRuntimeNetworkRoleModeTests
{
    struct FNativeAsserter
    {
        FAutomationTestBase& Test;
        explicit FNativeAsserter(FAutomationTestBase& InTest):Test(InTest){}
        template<typename T> bool IsNotNull(T* Value,const TCHAR* Message){return Test.TestNotNull(Message,Value);}
        bool IsTrue(bool Value,const TCHAR* Message){return Test.TestTrue(Message,Value);}
        template<typename T> bool AreEqual(T Expected,T Actual,const TCHAR* Message){return Test.TestEqual(Message,Actual,Expected);}
    };
	struct FNetworkRoleModeWorldFixture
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
		~FNetworkRoleModeWorldFixture() { Destroy(); }
	};
    struct FNetworkRoleModeRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source,const TCHAR* Filename)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-network-role-mode")/Id);
            if(!Test.TestTrue(TEXT("Write retained networking source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNetworkRoleMode_")+Id;
            Runtime.Start(Request);return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FNetworkRoleModeRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {
        return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;
    }
    UFunction* FindGeneratedFunction(UClass* OwnerClass,FName FuncName)
    {
        if(UASClass* ScriptClass=Cast<UASClass>(OwnerClass)){OwnerClass=ScriptClass->GetMostUpToDateClass();}
        return OwnerClass!=nullptr?OwnerClass->FindFunctionByName(FuncName):nullptr;
    }

    UClass* FindGeneratedClass(FNetworkRoleModeRuntime* Program,const TCHAR* Name)
    {
        return Program!=nullptr?Program->Runtime.FindScriptClass(Name):nullptr;
    }
    struct FNetworkActorSpawner
    {
        FNetworkRoleModeWorldFixture Fixture;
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

namespace AngelscriptRuntimeNetworkRoleModeTests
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


namespace AngelscriptRuntimeNetworkRoleModeTests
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

namespace AngelscriptRuntimeNetworkRoleModeTests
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

static asIScriptModule* BuildModule(FAutomationTestBase& Test,FNetworkRoleModeRuntime& Program,const char*,const FString& Source)
{
    if(!Program.Start(Test,Source,TEXT("RoleMode.as")))return nullptr;
    auto* Engine=Program.Runtime.GetScriptEngine();
    if(!Test.TestNotNull(TEXT("Exact new Runtime SDK engine"),Engine))return nullptr;
    if(!Test.TestEqual(TEXT("One retained disk source publishes one module"),Engine->GetModuleCount(),asUINT(1)))return nullptr;
    return Engine->GetModuleByIndex(0);
}

struct FRetainedRoleExecutor
{
    FAutomationTestBase& Test; FNetworkRoleModeRuntime& Program; asIScriptModule& Module; FString Declaration;
    FRetainedRoleExecutor(FAutomationTestBase& InTest,FNetworkRoleModeRuntime& InProgram,asIScriptModule& InModule,const TCHAR* InDeclaration)
        :Test(InTest),Program(InProgram),Module(InModule),Declaration(InDeclaration){}
    template<typename T> T ExecuteAndGet(T Fallback)
    {
        static_assert(std::is_same_v<T,int32>||std::is_same_v<T,bool>);
        auto* Engine=Program.Runtime.GetScriptEngine();
        const int32 NameBegin=Declaration.Find(TEXT(" "))+1;
        const int32 NameEnd=Declaration.Find(TEXT("("));
        if(!Test.TestTrue(TEXT("Retained no-argument signature shape"),NameBegin>0&&NameEnd>NameBegin&&Declaration.EndsWith(TEXT("()"))))return Fallback;
        const FString Name=Declaration.Mid(NameBegin,NameEnd-NameBegin);
        auto* Function=Module.GetFunctionByName(TCHAR_TO_UTF8(*Name));
        if(!Test.TestNotNull(TEXT("Retained actual global function"),Function)||!Engine)return Fallback;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if(!Test.TestNotNull(TEXT("Exact new Runtime execution owner"),Owner))return Fallback;
        FAngelscriptEngineScope Scope(*Owner);
        auto* Context=Engine->CreateContext();
        if(!Test.TestNotNull(TEXT("Owned SDK context"),Context))return Fallback;
        ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare retained global"),Context->Prepare(Function),0))return Fallback;
        if(!Test.TestEqual(TEXT("Original enum helper has no parameters"),Function->GetParamCount(),asUINT(0)))return Fallback;
        constexpr int ExpectedReturnType=std::is_same_v<T,bool>?asTYPEID_BOOL:asTYPEID_INT32;
        if(!Test.TestEqual(TEXT("Retained global return type"),Function->GetReturnTypeId(),ExpectedReturnType))return Fallback;
        if(!Test.TestEqual(TEXT("Execute retained global"),Context->Execute(),int(asEXECUTION_FINISHED)))return Fallback;
        if constexpr(std::is_same_v<T,bool>)return Context->GetReturnByte()!=0;
        else return static_cast<int32>(Context->GetReturnDWord());
    }
};

static bool CompileAndExpectFailure(FAutomationTestBase& Test,FNetworkRoleModeRuntime& Prerequisite,const TCHAR*,const FString& Source,const TCHAR* Label,TConstArrayView<FString> Diagnostics)
{
    // Prove actor/enum names and operations first; rejection must concern the member boundary.
    if(!Prerequisite.Runtime.IsReady()&&!Prerequisite.Start(Test,TEXT("bool RoleEnumPrerequisite(AActor Actor, ENetRole RoleValue) { return Actor == null && RoleValue == ENetRole::ROLE_Authority && int(ENetRole::ROLE_None) < int(ENetRole::ROLE_SimulatedProxy) && int(ENetRole::ROLE_AutonomousProxy) < int(ENetRole::ROLE_Authority); }"),TEXT("RolePrerequisite.as")))return false;
    const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/network-role-boundaries")/Id);
    if(!Test.TestTrue(TEXT("Write actual role boundary source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/TEXT("RoleBoundary.as")))))return false;
    FAngelscriptEngine Candidate; FAngelscriptEngineStartupRequest Request{true,true};
    Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASRoleBoundary_")+Id;
    Candidate.Start(Request);
    bool Good=Test.TestFalse(Label,Candidate.IsReady());
    Good&=Test.TestEqual(TEXT("Rejected candidate state"),Candidate.GetState(),EAngelscriptEngineState::Failed);
    Good&=Test.TestEqual(TEXT("Rejected disk source discovered"),Candidate.GetDiscoveredSourceCount(),1);
    Good&=Test.TestEqual(TEXT("Rejected role source publishes no module"),Candidate.GetPublishedModuleCount(),0);
    Good&=Test.TestNull(TEXT("Rejected role candidate releases SDK engine"),Candidate.GetScriptEngine());
    for(const FString& Diagnostic:Diagnostics)Good&=Test.TestTrue(*Diagnostic,Candidate.GetDiagnostic().Contains(TEXT("unresolved-member:")+Diagnostic));
    Good&=Test.TestTrue(TEXT("Rejected candidate preserves the positive role prerequisite"),Prerequisite.Runtime.IsReady());
    Test.AddInfo(FString::Printf(TEXT("Retained role boundary: %s Diagnostic=%s"),Label,*Candidate.GetDiagnostic()));
    return Good;
}

struct FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModes_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NetworkRoleModes = FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModes_0;

	void NetworkRoleAndModeEnums()
	{
		FNetworkRoleModeRuntime Engine;

		asIScriptModule* Module = BuildModule(*TestRunner, Engine, "ASCoverageNetworking_RoleAndModeEnums", ASTEST_AS(R"AS(
			int NetworkRoleEnumValues()
			{
				return int(ENetRole::ROLE_None)
					+ int(ENetRole::ROLE_SimulatedProxy)
					+ int(ENetRole::ROLE_AutonomousProxy)
					+ int(ENetRole::ROLE_Authority);
			}

			bool AuthorityRoleComparison()
			{
				return int(ENetRole::ROLE_Authority) > int(ENetRole::ROLE_AutonomousProxy)
					&& int(ENetRole::ROLE_AutonomousProxy) > int(ENetRole::ROLE_SimulatedProxy)
					&& int(ENetRole::ROLE_SimulatedProxy) > int(ENetRole::ROLE_None);
			}

			int NetworkModeEnumValues()
			{
				return int(ENetMode::NM_Standalone)
					+ int(ENetMode::NM_DedicatedServer)
					+ int(ENetMode::NM_ListenServer)
					+ int(ENetMode::NM_Client);
			}

			bool NetworkModeComparisons()
			{
				return ENetMode::NM_Client != ENetMode::NM_Standalone
					&& ENetMode::NM_DedicatedServer != ENetMode::NM_ListenServer;
			}
			)AS"));
		ASSERT_THAT(IsNotNull(Module, TEXT("networking role and mode enum module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		FRetainedRoleExecutor RoleSumExecutor(
			*TestRunner,
			Engine,
			*Module,
			TEXT("int NetworkRoleEnumValues()"));
		const int32 ExpectedRoleSum = static_cast<int32>(ROLE_None)
			+ static_cast<int32>(ROLE_SimulatedProxy)
			+ static_cast<int32>(ROLE_AutonomousProxy)
			+ static_cast<int32>(ROLE_Authority);
		ASSERT_THAT(AreEqual(ExpectedRoleSum, RoleSumExecutor.ExecuteAndGet<int32>(INDEX_NONE),
			TEXT("ENetRole should expose all four role enum values to AS")));

		FRetainedRoleExecutor RoleComparisonExecutor(
			*TestRunner,
			Engine,
			*Module,
			TEXT("bool AuthorityRoleComparison()"));
		ASSERT_THAT(IsTrue(RoleComparisonExecutor.ExecuteAndGet<bool>(false),
			TEXT("ENetRole should support authority/client-side ordering checks in AS")));

		FRetainedRoleExecutor ModeSumExecutor(
			*TestRunner,
			Engine,
			*Module,
			TEXT("int NetworkModeEnumValues()"));
		const int32 ExpectedModeSum = static_cast<int32>(NM_Standalone)
			+ static_cast<int32>(NM_DedicatedServer)
			+ static_cast<int32>(NM_ListenServer)
			+ static_cast<int32>(NM_Client);
		ASSERT_THAT(AreEqual(ExpectedModeSum, ModeSumExecutor.ExecuteAndGet<int32>(INDEX_NONE),
			TEXT("ENetMode should expose Standalone, DedicatedServer, ListenServer, and Client values to AS")));

		FRetainedRoleExecutor ModeComparisonExecutor(
			*TestRunner,
			Engine,
			*Module,
			TEXT("bool NetworkModeComparisons()"));
		ASSERT_THAT(IsTrue(ModeComparisonExecutor.ExecuteAndGet<bool>(false),
			TEXT("ENetMode should support mode comparisons in AS")));
        TestRunner->AddInfo(TEXT("Retained network role/mode: NetworkRoleAndModeEnums originalAssertions=5 originalScripts=1"));
	}

	void WorldNetModeQueryIsVisible()
	{
		FNetworkRoleModeRuntime Engine;

		asIScriptModule* Module = BuildModule(*TestRunner, Engine, "ASCoverageNetworking_WorldNetModeQuery", ASTEST_AS(R"AS(
			bool IsNetMode(UWorld World, ENetMode ExpectedMode)
			{
				return World != null && World.GetNetMode() == ExpectedMode;
			}
			)AS"));
		ASSERT_THAT(IsNotNull(Module, TEXT("world NetMode query module should compile when UWorld.GetNetMode is bound")));
		if (Module == nullptr)
		{
			return;
		}

		asIScriptFunction* IsNetModeFunction = Module->GetFunctionByName("IsNetMode");
		ASSERT_THAT(IsNotNull(IsNetModeFunction,
			TEXT("UWorld.GetNetMode visibility should compile into a callable AS helper")));
        TestRunner->AddInfo(TEXT("Retained network role/mode: WorldNetModeQueryIsVisible originalAssertions=2 originalScripts=1"));
	}

	void ActorNetworkRoleQueriesAreVisible()
	{
		FNetworkRoleModeRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_ActorRoleQueries"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingActorRoleQueries.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingRoleQueryActor : AActor
			{
				ACoverageNetworkingRoleQueryActor()
				{
					SetReplicates(true);
				}

				UFUNCTION()
				int QueryRemoteRoleAfterCheckingLocalAuthority()
				{
					ENetRole LocalRole = GetLocalRole();
					if (!HasAuthority()
						|| LocalRole != ENetRole::ROLE_Authority
						|| int(LocalRole) <= int(ENetRole::ROLE_AutonomousProxy))
					{
						return -1;
					}

					return int(GetRemoteRole());
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingRoleQueryActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking role query actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		using namespace AngelscriptRuntimeNetworkRoleModeTests;
		UFunction* CheckRoleQueriesFunction = RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("QueryRemoteRoleAfterCheckingLocalAuthority"));
		ASSERT_THAT(IsNotNull(CheckRoleQueriesFunction, TEXT("role query test function should be generated")));
		if (CheckRoleQueriesFunction == nullptr)
		{
			return;
		}

		UFunction* NativeGetLocalRoleFunction = AActor::StaticClass()->FindFunctionByName(TEXT("GetLocalRole"));
		UFunction* NativeGetRemoteRoleFunction = AActor::StaticClass()->FindFunctionByName(TEXT("GetRemoteRole"));
		UFunction* NativeHasAuthorityFunction = AActor::StaticClass()->FindFunctionByName(TEXT("HasAuthority"));
		ASSERT_THAT(IsNotNull(NativeGetLocalRoleFunction, TEXT("AActor.GetLocalRole should be reflected")));
		ASSERT_THAT(IsNotNull(NativeGetRemoteRoleFunction, TEXT("AActor.GetRemoteRole should be reflected")));
		ASSERT_THAT(IsNotNull(NativeHasAuthorityFunction, TEXT("AActor.HasAuthority should be reflected")));
		if (NativeGetLocalRoleFunction == nullptr
			|| NativeGetRemoteRoleFunction == nullptr
			|| NativeHasAuthorityFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(NativeGetLocalRoleFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("AActor.GetLocalRole should be BlueprintCallable and eligible for AS binding")));
		ASSERT_THAT(IsTrue(NativeGetRemoteRoleFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("AActor.GetRemoteRole should be BlueprintCallable and eligible for AS binding")));
		ASSERT_THAT(IsTrue(NativeHasAuthorityFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("AActor.HasAuthority should be BlueprintCallable and eligible for AS binding")));

		AActor* DefaultActor = Cast<AActor>(ScriptClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(DefaultActor, TEXT("networking role query CDO should be an actor")));
		if (DefaultActor == nullptr)
		{
			return;
		}

		FFunctionInvoker CheckRoleQueriesInvoker(*TestRunner, DefaultActor, TEXT("QueryRemoteRoleAfterCheckingLocalAuthority"));
		ASSERT_THAT(IsTrue(CheckRoleQueriesInvoker.IsValid(),
			TEXT("role query test function should be invokable through the reflected helper")));
		if (!CheckRoleQueriesInvoker.IsValid())
		{
			return;
		}

		const int32 ActualRemoteRole = CheckRoleQueriesInvoker.CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(static_cast<int32>(DefaultActor->GetRemoteRole()), ActualRemoteRole,
			TEXT("AS should call HasAuthority, GetLocalRole, and GetRemoteRole on a replicated actor CDO")));
        TestRunner->AddInfo(TEXT("Retained network role/mode: ActorNetworkRoleQueriesAreVisible originalAssertions=11 originalScripts=1"));
	}

	void ActorAuthorityQueryBranchesExecuteHeadless()
	{
		FNetworkRoleModeRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_AuthorityQueryBranches"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingAuthorityQueryBranches.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingAuthorityBranchActor : AActor
			{
				ACoverageNetworkingAuthorityBranchActor()
				{
					SetReplicates(true);
				}

				UPROPERTY()
				int LastRoleMask = 0;

				UFUNCTION()
				int QueryAuthorityRoleMask()
				{
					int Mask = 0;
					ENetRole LocalRole = GetLocalRole();

					if (HasAuthority())
						Mask |= 1;
					if (LocalRole == ENetRole::ROLE_Authority)
						Mask |= 2;
					if (int(LocalRole) < int(ENetRole::ROLE_Authority))
						Mask |= 4;
					if (GetRemoteRole() == ENetRole::ROLE_None)
						Mask |= 8;

					LastRoleMask = Mask;
					return Mask;
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingAuthorityBranchActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("authority branch actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FNetworkActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();

		AActor* ScriptActor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptActor, TEXT("authority branch actor should spawn in a headless test world")));
		if (ScriptActor == nullptr)
		{
			return;
		}

		FFunctionInvoker QueryInvoker(*TestRunner, ScriptActor, TEXT("QueryAuthorityRoleMask"));
		ASSERT_THAT(IsTrue(QueryInvoker.IsValid(),
			TEXT("authority role branch function should be invokable")));
		if (!QueryInvoker.IsValid())
		{
			return;
		}

		int32 ExpectedMask = 0;
		const ENetRole LocalRole = ScriptActor->GetLocalRole();
		if (ScriptActor->HasAuthority())
		{
			ExpectedMask |= 1;
		}
		if (LocalRole == ROLE_Authority)
		{
			ExpectedMask |= 2;
		}
		if (LocalRole < ROLE_Authority)
		{
			ExpectedMask |= 4;
		}
		if (ScriptActor->GetRemoteRole() == ROLE_None)
		{
			ExpectedMask |= 8;
		}

		const int32 ActualMask = QueryInvoker.CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(ExpectedMask, ActualMask,
			TEXT("AS authority and client-role branch checks should match native actor role state")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, ScriptActor, TEXT("LastRoleMask"), ExpectedMask,
			TEXT("AS should store the authority role mask through a reflected property"))));
        TestRunner->AddInfo(TEXT("Retained network role/mode: ActorAuthorityQueryBranchesExecuteHeadless originalAssertions=5 originalScripts=1"));
	}

	void ActorNetworkRolePropertiesUnsupported()
	{
		FNetworkRoleModeRuntime Engine;

		const TArray<FString> RoleDiagnostics = { TEXT("Role") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageNetworking_RolePropertyUnsupported"),
			ASTEST_AS(R"AS(
				bool ProbeRoleProperty(AActor Actor)
				{
					return Actor.Role == ENetRole::ROLE_Authority;
				}
				)AS"),
			TEXT("AActor.Role should remain an explicit AS binding boundary"),
			RoleDiagnostics),
			TEXT("unbound AActor.Role should fail to compile as a documented boundary")));

		const TArray<FString> RemoteRoleDiagnostics = { TEXT("RemoteRole") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageNetworking_RemoteRolePropertyUnsupported"),
			ASTEST_AS(R"AS(
				bool ProbeRemoteRoleProperty(AActor Actor)
				{
					return Actor.RemoteRole == ENetRole::ROLE_AutonomousProxy;
				}
				)AS"),
			TEXT("AActor.RemoteRole should remain an explicit AS binding boundary"),
			RemoteRoleDiagnostics),
			TEXT("unbound AActor.RemoteRole should fail to compile as a documented boundary")));
        TestRunner->AddInfo(TEXT("Retained network role/mode: ActorNetworkRolePropertiesUnsupported originalAssertions=2 originalScripts=2"));
	}

	void RPCSpecifierFlagsAreExclusiveStaticMetadata()
	{
		FNetworkRoleModeRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageNetworking_RPCSpecifierExclusivity"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageNetworkingRPCSpecifierExclusivity.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageNetworkingRPCSpecifierActor : AActor
			{
				ACoverageNetworkingRPCSpecifierActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server, WithValidation)
				void ServerValidatedReliable(int Payload)
				{
				}

				UFUNCTION()
				bool ServerValidatedReliable_Validate(int Payload)
				{
					return Payload >= 0;
				}

				UFUNCTION(Server, Unreliable)
				void ServerUnreliableAction()
				{
				}

				UFUNCTION(Client)
				void ClientReliableAction()
				{
				}

				UFUNCTION(NetMulticast, Unreliable)
				void MulticastUnreliableAction()
				{
				}
			}
			)AS"),
			TEXT("ACoverageNetworkingRPCSpecifierActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("RPC specifier exclusivity actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		using namespace AngelscriptRuntimeNetworkRoleModeTests;

		struct FRPCStaticCase
		{
			FName FunctionName;
			EFunctionFlags ExpectedEndpointFlag;
			EFunctionFlags ForbiddenEndpointFlagA;
			EFunctionFlags ForbiddenEndpointFlagB;
			bool bExpectedReliable;
			bool bExpectedValidate;
		};

		const FRPCStaticCase TestCases[] = {
			{ TEXT("ServerValidatedReliable"), FUNC_NetServer, FUNC_NetClient, FUNC_NetMulticast, true, true },
			{ TEXT("ServerUnreliableAction"), FUNC_NetServer, FUNC_NetClient, FUNC_NetMulticast, false, false },
			{ TEXT("ClientReliableAction"), FUNC_NetClient, FUNC_NetServer, FUNC_NetMulticast, true, false },
			{ TEXT("MulticastUnreliableAction"), FUNC_NetMulticast, FUNC_NetServer, FUNC_NetClient, false, false },
		};

		for (const FRPCStaticCase& TestCase : TestCases)
		{
			UFunction* Function = RequireGeneratedFunction(*TestRunner, ScriptClass, TestCase.FunctionName);
			ASSERT_THAT(IsNotNull(Function,
				*FString::Printf(TEXT("%s should be generated"), *TestCase.FunctionName.ToString())));
			if (Function == nullptr)
			{
				continue;
			}

			AssertNetFunctionFlags(*TestRunner, Function, *TestCase.FunctionName.ToString(),
				TestCase.ExpectedEndpointFlag, TestCase.bExpectedReliable, TestCase.bExpectedValidate);
			ASSERT_THAT(IsFalse(Function->HasAnyFunctionFlags(TestCase.ForbiddenEndpointFlagA),
				*FString::Printf(TEXT("%s should not carry another RPC endpoint flag"), *TestCase.FunctionName.ToString())));
			ASSERT_THAT(IsFalse(Function->HasAnyFunctionFlags(TestCase.ForbiddenEndpointFlagB),
				*FString::Printf(TEXT("%s should not carry another RPC endpoint flag"), *TestCase.FunctionName.ToString())));
		}

		UFunction* ValidateFunction = RequireGeneratedFunction(*TestRunner, ScriptClass, TEXT("ServerValidatedReliable_Validate"));
		ASSERT_THAT(IsNotNull(ValidateFunction, TEXT("WithValidation should generate a non-RPC validation callback")));
		if (ValidateFunction != nullptr)
		{
			ASSERT_THAT(IsFalse(ValidateFunction->HasAnyFunctionFlags(FUNC_Net),
				TEXT("validation callback should not carry FUNC_Net")));
			ASSERT_THAT(IsFalse(ValidateFunction->HasAnyFunctionFlags(FUNC_NetValidate),
				TEXT("validation callback should not itself carry FUNC_NetValidate")));
		}
        TestRunner->AddInfo(TEXT("Retained network role/mode: RPCSpecifierFlagsAreExclusiveStaticMetadata originalAssertions=7 originalScripts=1"));
	}

};

TEST_CASE("AngelscriptBind.Game.NetworkRoleModes.NetworkRoleAndModeEnums", "[Game][NetworkRoleModes]")
{
	FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModes_0 FixtureInstance;
	FixtureInstance.NetworkRoleAndModeEnums();
}
TEST_CASE("AngelscriptBind.Game.NetworkRoleModes.WorldNetModeQueryIsVisible", "[Game][NetworkRoleModes]")
{
	FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModes_0 FixtureInstance;
	FixtureInstance.WorldNetModeQueryIsVisible();
}
TEST_CASE("AngelscriptBind.Game.NetworkRoleModes.ActorNetworkRoleQueriesAreVisible", "[Game][NetworkRoleModes]")
{
	FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModes_0 FixtureInstance;
	FixtureInstance.ActorNetworkRoleQueriesAreVisible();
}
TEST_CASE("AngelscriptBind.Game.NetworkRoleModes.ActorAuthorityQueryBranchesExecuteHeadless", "[Game][NetworkRoleModes]")
{
	FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModes_0 FixtureInstance;
	FixtureInstance.ActorAuthorityQueryBranchesExecuteHeadless();
}
TEST_CASE("AngelscriptBind.Game.NetworkRoleModes.ActorNetworkRolePropertiesUnsupported", "[Game][NetworkRoleModes]")
{
	FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModes_0 FixtureInstance;
	FixtureInstance.ActorNetworkRolePropertiesUnsupported();
}
TEST_CASE("AngelscriptBind.Game.NetworkRoleModes.RPCSpecifierFlagsAreExclusiveStaticMetadata", "[Game][NetworkRoleModes]")
{
	FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModes_0 FixtureInstance;
	FixtureInstance.RPCSpecifierFlagsAreExclusiveStaticMetadata();
}

}
namespace AngelscriptRuntimeNetworkRoleModeTests
{
struct FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModeControls_1 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NetworkRoleModeControls = FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModeControls_1;

    void WorldModeQueryInvokesOwnedRuntimeOnRealWorldAndNull()
    {
        FNetworkRoleModeRuntime Program;
        auto* Module=BuildModule(*TestRunner,Program,"ASNetworkModeWorldControl",TEXT(R"AS(
			bool IsNetMode(UWorld World, ENetMode ExpectedMode)
			{
				return World != null && World.GetNetMode() == ExpectedMode;
			}
			)AS"));
        if(!TestRunner->TestNotNull(TEXT("Actual retained World query module"),Module))return;
        auto* Function=Module->GetFunctionByName("IsNetMode");
        if(!TestRunner->TestNotNull(TEXT("Actual retained World query function"),Function))return;
        if(!TestRunner->TestEqual(TEXT("World and enum parameters"),Function->GetParamCount(),asUINT(2)))return;
        FNetworkActorSpawner Spawner;Spawner.InitializeGameSubsystems();
        if(!TestRunner->TestTrue(TEXT("Real World for native NetMode oracle"),Spawner.Initialized))return;
        UWorld* World=Spawner.Fixture.World;
        const ENetMode Mode=World->GetNetMode();
        const ENetMode OtherMode=Mode==NM_Client?NM_Standalone:NM_Client;
        auto* Engine=Program.Runtime.GetScriptEngine();
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if(!TestRunner->TestNotNull(TEXT("Exact new Runtime owner for native World query"),Owner))return;
        FAngelscriptEngineScope Scope(*Owner,World);
        auto* Context=Engine->CreateContext();
        if(!TestRunner->TestNotNull(TEXT("Owned World query SDK context"),Context))return;
        ON_SCOPE_EXIT{Context->Release();};
        const auto Invoke=[&](UWorld* Argument,ENetMode ExpectedMode,bool Expected,const TCHAR* Label)
        {
            if(!TestRunner->TestEqual(TEXT("Prepare World query"),Context->Prepare(Function),0))return false;
            if(!TestRunner->TestEqual(TEXT("Pass actual World argument"),Context->SetArgObject(0,Argument),0))return false;
            if(!TestRunner->TestEqual(TEXT("Pass actual enum argument"),Context->SetArgDWord(1,asDWORD(ExpectedMode)),0))return false;
            if(!TestRunner->TestEqual(TEXT("Execute retained World query"),Context->Execute(),int(asEXECUTION_FINISHED)))return false;
            return TestRunner->TestEqual(Label,Context->GetReturnByte()!=0,Expected);
        };
        bool Good=Invoke(World,Mode,World->GetNetMode()==Mode,TEXT("AS matches native World mode"));
        Good&=Invoke(World,OtherMode,World->GetNetMode()==OtherMode,TEXT("AS rejects the wrong World mode"));
        Good&=Invoke(nullptr,Mode,false,TEXT("AS rejects a null World without native access"));
        if(Good)TestRunner->AddInfo(TEXT("Network role/mode World control: realWorld=1 matchesNativeMode=1 wrongModeRejected=1 nullWorldRejected=1 explicitRuntimeOwner=1 networkDeliveryClaimed=0"));
    }
};

TEST_CASE("AngelscriptBind.Game.NetworkRoleModeControls.WorldModeQueryInvokesOwnedRuntimeOnRealWorldAndNull", "[Game][NetworkRoleModeControls]")
{
	FBindFixture_RuntimeNetworkRoleModeTests_NetworkRoleModeControls_1 FixtureInstance;
	FixtureInstance.WorldModeQueryInvokesOwnedRuntimeOnRealWorldAndNull();
}

}
#endif
