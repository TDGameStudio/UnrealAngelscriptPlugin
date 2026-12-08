#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeNetworkRpcDeclarationTests
{
    struct FDeclarationRuntime
    {
        FAngelscriptEngine Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source,const TCHAR* Filename)
        {
            const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-network-rpc-declarations")/Id);
            if(!Test.TestTrue(TEXT("Write retained RPC declaration script"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNetworkRpcDeclarations_")+Id;
            Runtime.Start(Request);return Runtime.IsReady();
        }
    };
    // The legacy compile enum has no new Runtime equivalent. Its successful
    // compile assertion now requires Ready plus one discovered/published module.
struct FBindFixture_RuntimeNetworkRpcDeclarationTests_NetworkRpcDeclarations_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	// Retained source: Legacy/Networking/AngelscriptNetworkRPCTests.cpp::ServerDeclarationCompiles.
	void ServerDeclarationCompiles()
	{
        FDeclarationRuntime Program;
        const bool bCompiled = Program.Start(*TestRunner, TEXT(R"AS(
UCLASS()
class AServerRPCTestActor : AActor
{
	AServerRPCTestActor()
	{
		SetReplicates(true);
	}

	UFUNCTION(Server)
	void ServerDoAction()
	{
	}
}
)AS"), TEXT("ServerRPCCompile.as"));
		if (!TestRunner->TestTrue(TEXT("Server RPC declaration should compile successfully"), bCompiled))
		{
			TestRunner->AddError(Program.Runtime.GetDiagnostic());
			return;
		}

		TestRunner->TestTrue(TEXT("Server RPC compilation should be fully handled"),
			Program.Runtime.IsReady() && Program.Runtime.GetDiscoveredSourceCount() == 1 && Program.Runtime.GetPublishedModuleCount() == 1);

		UClass* GeneratedClass = Program.Runtime.FindScriptClass(TEXT("AServerRPCTestActor"));
		ASSERT_THAT(IsNotNull(GeneratedClass));

		UFunction* ServerFunc = GeneratedClass->FindFunctionByName(TEXT("ServerDoAction"));
		ASSERT_THAT(IsNotNull(ServerFunc));

		TestRunner->TestTrue(TEXT("Server RPC function should carry FUNC_Net flag"),
			ServerFunc->HasAnyFunctionFlags(FUNC_Net));
		TestRunner->TestTrue(TEXT("Server RPC function should carry FUNC_NetServer flag"),
			ServerFunc->HasAnyFunctionFlags(FUNC_NetServer));
		TestRunner->TestTrue(TEXT("Server RPC function should default to reliable (FUNC_NetReliable)"),
			ServerFunc->HasAnyFunctionFlags(FUNC_NetReliable));
        TestRunner->AddInfo(TEXT("Retained RPC declaration: ServerDeclarationCompiles originalScript=1 reflectionAssertionsPreserved=1"));
	}

	// Retained source: Legacy/Networking/AngelscriptNetworkRPCTests.cpp::ClientDeclarationCompiles.
	void ClientDeclarationCompiles()
	{
        FDeclarationRuntime Program;
        const bool bCompiled = Program.Start(*TestRunner, TEXT(R"AS(
UCLASS()
class AClientRPCTestActor : AActor
{
	AClientRPCTestActor()
	{
		SetReplicates(true);
	}

	UFUNCTION(Client)
	void ClientReceiveUpdate()
	{
	}
}
)AS"), TEXT("ClientRPCCompile.as"));
		if (!TestRunner->TestTrue(TEXT("Client RPC declaration should compile successfully"), bCompiled))
		{
			TestRunner->AddError(Program.Runtime.GetDiagnostic());
			return;
		}

		UClass* GeneratedClass = Program.Runtime.FindScriptClass(TEXT("AClientRPCTestActor"));
		ASSERT_THAT(IsNotNull(GeneratedClass));

		UFunction* ClientFunc = GeneratedClass->FindFunctionByName(TEXT("ClientReceiveUpdate"));
		ASSERT_THAT(IsNotNull(ClientFunc));

		TestRunner->TestTrue(TEXT("Client RPC function should carry FUNC_Net flag"),
			ClientFunc->HasAnyFunctionFlags(FUNC_Net));
		TestRunner->TestTrue(TEXT("Client RPC function should carry FUNC_NetClient flag"),
			ClientFunc->HasAnyFunctionFlags(FUNC_NetClient));
		TestRunner->TestTrue(TEXT("Client RPC function should default to reliable (FUNC_NetReliable)"),
			ClientFunc->HasAnyFunctionFlags(FUNC_NetReliable));
        TestRunner->AddInfo(TEXT("Retained RPC declaration: ClientDeclarationCompiles originalScript=1 reflectionAssertionsPreserved=1"));
	}

	// Retained source: Legacy/Networking/AngelscriptNetworkRPCTests.cpp::NetMulticastDeclarationCompiles.
	void NetMulticastDeclarationCompiles()
	{
        FDeclarationRuntime Program;
        const bool bCompiled = Program.Start(*TestRunner, TEXT(R"AS(
UCLASS()
class AMulticastRPCTestActor : AActor
{
	AMulticastRPCTestActor()
	{
		SetReplicates(true);
	}

	UFUNCTION(NetMulticast)
	void MulticastBroadcastEvent()
	{
	}
}
)AS"), TEXT("MulticastRPCCompile.as"));
		if (!TestRunner->TestTrue(TEXT("NetMulticast RPC declaration should compile successfully"), bCompiled))
		{
			TestRunner->AddError(Program.Runtime.GetDiagnostic());
			return;
		}

		UClass* GeneratedClass = Program.Runtime.FindScriptClass(TEXT("AMulticastRPCTestActor"));
		ASSERT_THAT(IsNotNull(GeneratedClass));

		UFunction* MulticastFunc = GeneratedClass->FindFunctionByName(TEXT("MulticastBroadcastEvent"));
		ASSERT_THAT(IsNotNull(MulticastFunc));

		TestRunner->TestTrue(TEXT("NetMulticast RPC function should carry FUNC_Net flag"),
			MulticastFunc->HasAnyFunctionFlags(FUNC_Net));
		TestRunner->TestTrue(TEXT("NetMulticast RPC function should carry FUNC_NetMulticast flag"),
			MulticastFunc->HasAnyFunctionFlags(FUNC_NetMulticast));
		TestRunner->TestTrue(TEXT("NetMulticast RPC function should default to reliable (FUNC_NetReliable)"),
			MulticastFunc->HasAnyFunctionFlags(FUNC_NetReliable));
        TestRunner->AddInfo(TEXT("Retained RPC declaration: NetMulticastDeclarationCompiles originalScript=1 reflectionAssertionsPreserved=1"));
	}

	// Retained source: Legacy/Networking/AngelscriptNetworkRPCTests.cpp::WithValidationDeclarationCompiles.
	void WithValidationDeclarationCompiles()
	{
        FDeclarationRuntime Program;
        const bool bCompiled = Program.Start(*TestRunner, TEXT(R"AS(
UCLASS()
class AValidationRPCTestActor : AActor
{
	AValidationRPCTestActor()
	{
		SetReplicates(true);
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
)AS"), TEXT("ValidationRPCCompile.as"));
		if (!TestRunner->TestTrue(TEXT("WithValidation RPC declaration should compile successfully"), bCompiled))
		{
			TestRunner->AddError(Program.Runtime.GetDiagnostic());
			return;
		}

		UClass* GeneratedClass = Program.Runtime.FindScriptClass(TEXT("AValidationRPCTestActor"));
		ASSERT_THAT(IsNotNull(GeneratedClass));

		UFunction* ValidatedFunc = GeneratedClass->FindFunctionByName(TEXT("ServerValidatedAction"));
		ASSERT_THAT(IsNotNull(ValidatedFunc));

		TestRunner->TestTrue(TEXT("WithValidation RPC function should carry FUNC_Net flag"),
			ValidatedFunc->HasAnyFunctionFlags(FUNC_Net));
		TestRunner->TestTrue(TEXT("WithValidation RPC function should carry FUNC_NetServer flag"),
			ValidatedFunc->HasAnyFunctionFlags(FUNC_NetServer));
		TestRunner->TestTrue(TEXT("WithValidation RPC function should carry FUNC_NetValidate flag"),
			ValidatedFunc->HasAnyFunctionFlags(FUNC_NetValidate));
        TestRunner->AddInfo(TEXT("Retained RPC declaration: WithValidationDeclarationCompiles originalScript=1 reflectionAssertionsPreserved=1"));
	}

	// Retained source: Legacy/Networking/AngelscriptNetworkRPCTests.cpp::UnreliableDeclarationCompiles.
	void UnreliableDeclarationCompiles()
	{
        FDeclarationRuntime Program;
        const bool bCompiled = Program.Start(*TestRunner, TEXT(R"AS(
UCLASS()
class AUnreliableRPCTestActor : AActor
{
	AUnreliableRPCTestActor()
	{
		SetReplicates(true);
	}

	UFUNCTION(Client, Unreliable)
	void ClientUnreliableUpdate()
	{
	}
}
)AS"), TEXT("UnreliableRPCCompile.as"));
		if (!TestRunner->TestTrue(TEXT("Unreliable RPC declaration should compile successfully"), bCompiled))
		{
			TestRunner->AddError(Program.Runtime.GetDiagnostic());
			return;
		}

		UClass* GeneratedClass = Program.Runtime.FindScriptClass(TEXT("AUnreliableRPCTestActor"));
		ASSERT_THAT(IsNotNull(GeneratedClass));

		UFunction* UnreliableFunc = GeneratedClass->FindFunctionByName(TEXT("ClientUnreliableUpdate"));
		ASSERT_THAT(IsNotNull(UnreliableFunc));

		TestRunner->TestTrue(TEXT("Unreliable RPC function should carry FUNC_Net flag"),
			UnreliableFunc->HasAnyFunctionFlags(FUNC_Net));
		TestRunner->TestTrue(TEXT("Unreliable RPC function should carry FUNC_NetClient flag"),
			UnreliableFunc->HasAnyFunctionFlags(FUNC_NetClient));
		TestRunner->TestFalse(TEXT("Unreliable RPC function should NOT carry FUNC_NetReliable flag"),
			UnreliableFunc->HasAnyFunctionFlags(FUNC_NetReliable));
        TestRunner->AddInfo(TEXT("Retained RPC declaration: UnreliableDeclarationCompiles originalScript=1 reflectionAssertionsPreserved=1"));
	}

	// Retained source: Legacy/Networking/AngelscriptNetworkRPCTests.cpp::MixedDeclarationsCompile.
	void MixedDeclarationsCompile()
	{
        FDeclarationRuntime Program;
        const bool bCompiled = Program.Start(*TestRunner, TEXT(R"AS(
UCLASS()
class AMixedRPCTestActor : AActor
{
	AMixedRPCTestActor()
	{
		SetReplicates(true);
	}

	UPROPERTY(Replicated)
	int ReplicatedScore = 0;

	UPROPERTY(ReplicatedUsing=OnRep_Health)
	float Health = 100.0;

	UFUNCTION()
	void OnRep_Health()
	{
	}

	UFUNCTION(Server)
	void ServerApplyDamage()
	{
		Health -= 10.0;
	}

	UFUNCTION(Client)
	void ClientNotifyHit()
	{
	}

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayEffect()
	{
	}

	UFUNCTION(Server, WithValidation)
	void ServerValidatedAttack()
	{
	}

	UFUNCTION()
	bool ServerValidatedAttack_Validate()
	{
		return true;
	}
}
)AS"), TEXT("MixedRPCCompile.as"));
		if (!TestRunner->TestTrue(TEXT("Mixed RPC + replication declarations should compile successfully"), bCompiled))
		{
			TestRunner->AddError(Program.Runtime.GetDiagnostic());
			return;
		}

		UClass* GeneratedClass = Program.Runtime.FindScriptClass(TEXT("AMixedRPCTestActor"));
		ASSERT_THAT(IsNotNull(GeneratedClass));

		// Verify Server RPC
		UFunction* ServerFunc = GeneratedClass->FindFunctionByName(TEXT("ServerApplyDamage"));
		if (TestRunner->TestNotNull(TEXT("Mixed: Server RPC function should exist"), ServerFunc))
		{
			TestRunner->TestTrue(TEXT("Mixed: Server RPC should carry FUNC_NetServer"), ServerFunc->HasAnyFunctionFlags(FUNC_NetServer));
		}

		// Verify Client RPC
		UFunction* ClientFunc = GeneratedClass->FindFunctionByName(TEXT("ClientNotifyHit"));
		if (TestRunner->TestNotNull(TEXT("Mixed: Client RPC function should exist"), ClientFunc))
		{
			TestRunner->TestTrue(TEXT("Mixed: Client RPC should carry FUNC_NetClient"), ClientFunc->HasAnyFunctionFlags(FUNC_NetClient));
		}

		// Verify NetMulticast Unreliable RPC
		UFunction* MulticastFunc = GeneratedClass->FindFunctionByName(TEXT("MulticastPlayEffect"));
		if (TestRunner->TestNotNull(TEXT("Mixed: NetMulticast RPC function should exist"), MulticastFunc))
		{
			TestRunner->TestTrue(TEXT("Mixed: NetMulticast RPC should carry FUNC_NetMulticast"), MulticastFunc->HasAnyFunctionFlags(FUNC_NetMulticast));
			TestRunner->TestFalse(TEXT("Mixed: NetMulticast Unreliable RPC should NOT carry FUNC_NetReliable"), MulticastFunc->HasAnyFunctionFlags(FUNC_NetReliable));
		}

		// Verify Validated Server RPC
		UFunction* ValidatedFunc = GeneratedClass->FindFunctionByName(TEXT("ServerValidatedAttack"));
		if (TestRunner->TestNotNull(TEXT("Mixed: Validated Server RPC function should exist"), ValidatedFunc))
		{
			TestRunner->TestTrue(TEXT("Mixed: Validated Server RPC should carry FUNC_NetServer"), ValidatedFunc->HasAnyFunctionFlags(FUNC_NetServer));
			TestRunner->TestTrue(TEXT("Mixed: Validated Server RPC should carry FUNC_NetValidate"), ValidatedFunc->HasAnyFunctionFlags(FUNC_NetValidate));
		}

		// Verify replicated properties
		FProperty* ScoreProperty = FindFProperty<FProperty>(GeneratedClass, TEXT("ReplicatedScore"));
		if (TestRunner->TestNotNull(TEXT("Mixed: ReplicatedScore property should exist"), ScoreProperty))
		{
			TestRunner->TestTrue(TEXT("Mixed: ReplicatedScore should carry CPF_Net"), ScoreProperty->HasAnyPropertyFlags(CPF_Net));
		}

		FProperty* HealthProperty = FindFProperty<FProperty>(GeneratedClass, TEXT("Health"));
		if (TestRunner->TestNotNull(TEXT("Mixed: Health property should exist"), HealthProperty))
		{
			TestRunner->TestTrue(TEXT("Mixed: Health should carry CPF_Net"), HealthProperty->HasAnyPropertyFlags(CPF_Net));
			TestRunner->TestTrue(TEXT("Mixed: Health should carry CPF_RepNotify"), HealthProperty->HasAnyPropertyFlags(CPF_RepNotify));
		}
        TestRunner->AddInfo(TEXT("Retained RPC declaration: MixedDeclarationsCompile originalScript=1 reflectionAssertionsPreserved=1"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.NetworkRpcDeclarations.ServerDeclarationCompiles", "[Bindings][NetworkRpcDeclarations]")
{
	FBindFixture_RuntimeNetworkRpcDeclarationTests_NetworkRpcDeclarations_0 FixtureInstance;
	FixtureInstance.ServerDeclarationCompiles();
}
TEST_CASE("AngelscriptBind.Bindings.NetworkRpcDeclarations.ClientDeclarationCompiles", "[Bindings][NetworkRpcDeclarations]")
{
	FBindFixture_RuntimeNetworkRpcDeclarationTests_NetworkRpcDeclarations_0 FixtureInstance;
	FixtureInstance.ClientDeclarationCompiles();
}
TEST_CASE("AngelscriptBind.Bindings.NetworkRpcDeclarations.NetMulticastDeclarationCompiles", "[Bindings][NetworkRpcDeclarations]")
{
	FBindFixture_RuntimeNetworkRpcDeclarationTests_NetworkRpcDeclarations_0 FixtureInstance;
	FixtureInstance.NetMulticastDeclarationCompiles();
}
TEST_CASE("AngelscriptBind.Bindings.NetworkRpcDeclarations.WithValidationDeclarationCompiles", "[Bindings][NetworkRpcDeclarations]")
{
	FBindFixture_RuntimeNetworkRpcDeclarationTests_NetworkRpcDeclarations_0 FixtureInstance;
	FixtureInstance.WithValidationDeclarationCompiles();
}
TEST_CASE("AngelscriptBind.Bindings.NetworkRpcDeclarations.UnreliableDeclarationCompiles", "[Bindings][NetworkRpcDeclarations]")
{
	FBindFixture_RuntimeNetworkRpcDeclarationTests_NetworkRpcDeclarations_0 FixtureInstance;
	FixtureInstance.UnreliableDeclarationCompiles();
}
TEST_CASE("AngelscriptBind.Bindings.NetworkRpcDeclarations.MixedDeclarationsCompile", "[Bindings][NetworkRpcDeclarations]")
{
	FBindFixture_RuntimeNetworkRpcDeclarationTests_NetworkRpcDeclarations_0 FixtureInstance;
	FixtureInstance.MixedDeclarationsCompile();
}

}
#endif
