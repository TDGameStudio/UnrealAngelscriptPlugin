#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionNetworkMetadataTests
{
    struct FNetworkMetadataFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-network-metadata")/Id);
        FAngelscriptEngine Runtime;
        bool Start(const FString& Source,const FString& Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))return false;
            FAngelscriptEngineStartupRequest Request{true,true};
            Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASUFunctionNetworkMetadata_")+Id;
            Runtime.Start(Request);return Runtime.IsReady();
        }
    };
    UFunction* FindFunctionForTest(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    bool HasAllFunctionFlags(const UFunction* Function,EFunctionFlags Flags){return Function&&Function->HasAllFunctionFlags(Flags);}
    TArray<FProperty*> GetOrderedParameters(UFunction* Function)
    {
        TArray<FProperty*> Parameters;
        for(TFieldIterator<FProperty> It(Function);It;++It)
            if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm))Parameters.Add(*It);
        Parameters.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});
        return Parameters;
    }
TEST_CLASS_WITH_FLAGS(UFunctionNetworkMetadata,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::NetworkSpecifierFlagMatrix.
    TEST_METHOD(NetworkSpecifierFlagMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionNetworkActor : AActor
			{
				ACoverageUFunctionNetworkActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server)
				void ServerReliableDefault()
				{
				}

				UFUNCTION(Server, Unreliable)
				void ServerUnreliableExplicit()
				{
				}

				UFUNCTION(Client)
				void ClientReliableDefault()
				{
				}

				UFUNCTION(Client, Unreliable)
				void ClientUnreliableExplicit()
				{
				}

				UFUNCTION(NetMulticast)
				void MulticastReliableExplicit()
				{
				}

				UFUNCTION(NetMulticast, Unreliable)
				void MulticastUnreliableExplicit()
				{
				}

				UFUNCTION(Server, WithValidation)
				void ServerValidatedReliable(int Value)
				{
				}

				UFUNCTION()
				bool ServerValidatedReliable_Validate(int Value)
				{
					return Value >= 0;
				}
			}
			)AS");
        FNetworkMetadataFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionNetworkSpecifierFlags.as"));
        if(!Started)TestRunner->AddError(Fixture.Runtime.GetDiagnostic());
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionNetworkActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("network UFUNCTION flag matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		struct FExpectedNetworkFunction
		{
			const TCHAR* Name;
			EFunctionFlags EndpointFlag;
			bool bReliable;
			bool bValidated;
		};

		const FExpectedNetworkFunction ExpectedFunctions[] = {
			{ TEXT("ServerReliableDefault"), FUNC_NetServer, true, false },
			{ TEXT("ServerUnreliableExplicit"), FUNC_NetServer, false, false },
			{ TEXT("ClientReliableDefault"), FUNC_NetClient, true, false },
			{ TEXT("ClientUnreliableExplicit"), FUNC_NetClient, false, false },
			{ TEXT("MulticastReliableExplicit"), FUNC_NetMulticast, true, false },
			{ TEXT("MulticastUnreliableExplicit"), FUNC_NetMulticast, false, false },
			{ TEXT("ServerValidatedReliable"), FUNC_NetServer, true, true },
		};

		for (const FExpectedNetworkFunction& Expected : ExpectedFunctions)
		{
			UFunction* Function = FindFunctionForTest(ScriptClass, Expected.Name);
			const FString GeneratedMessage = FString::Printf(TEXT("%s should be generated"), Expected.Name);
			ASSERT_THAT(IsNotNull(Function, *GeneratedMessage));
			if (Function == nullptr)
			{
				return;
			}

			const FString NetMessage = FString::Printf(TEXT("%s should carry FUNC_Net"), Expected.Name);
			ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(FUNC_Net),
				*NetMessage));
			const FString EndpointMessage = FString::Printf(TEXT("%s should carry the declared endpoint flag"), Expected.Name);
			ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(Expected.EndpointFlag),
				*EndpointMessage));
			const FString ReliabilityMessage = FString::Printf(TEXT("%s reliability flag should match declaration"), Expected.Name);
			ASSERT_THAT(AreEqual(Expected.bReliable, Function->HasAnyFunctionFlags(FUNC_NetReliable),
				*ReliabilityMessage));
			const FString ValidationMessage = FString::Printf(TEXT("%s validation flag should match declaration"), Expected.Name);
			ASSERT_THAT(AreEqual(Expected.bValidated, Function->HasAnyFunctionFlags(FUNC_NetValidate),
				*ValidationMessage));
		}

		UFunction* ValidateFunction = FindFunctionForTest(ScriptClass, TEXT("ServerValidatedReliable_Validate"));
		ASSERT_THAT(IsNotNull(ValidateFunction, TEXT("WithValidation companion should be generated")));
		if (ValidateFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(ValidateFunction->HasAnyFunctionFlags(FUNC_Net),
			TEXT("validation companion should not be routed as an RPC")));
		ASSERT_THAT(IsFalse(ValidateFunction->HasAnyFunctionFlags(FUNC_NetValidate),
			TEXT("validation companion should not itself carry FUNC_NetValidate")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(FindParameterForTest(FindFunctionForTest(ScriptClass, TEXT("ServerValidatedReliable")), TEXT("Value"))),
			TEXT("validated RPC should preserve its ordinary input parameter")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(FindParameterForTest(ValidateFunction, TEXT("Value"))),
			TEXT("validation companion should preserve the same input parameter")));
		ASSERT_THAT(IsNotNull(CastField<FBoolProperty>(FindParameterForTest(ValidateFunction, TEXT("ReturnValue"))),
			TEXT("validation companion should return bool")));
	}
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::NetworkSpecifierCallableAuthorityAndMetadataMatrix.
    TEST_METHOD(NetworkSpecifierCallableAuthorityAndMetadataMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionNetworkMetaActor : AActor
			{
				ACoverageUFunctionNetworkMetaActor()
				{
					SetReplicates(true);
				}

				UFUNCTION(Server, BlueprintAuthorityOnly, Category="Coverage|NetworkMeta", meta=(DisplayName="Authority Server Action", AdvancedDisplay="Reason"))
				void ServerAuthorityAction(int Value, FString Reason)
				{
				}

				UFUNCTION(Client, NotBlueprintCallable, CallInEditor, Category="Coverage|NetworkMeta")
				void ClientHiddenEditorNotify(int Value)
				{
				}

				UFUNCTION(NetMulticast, BlueprintCallable, Unreliable, Category="Coverage|NetworkMeta", meta=(Keywords="multicast unreliable"))
				void MulticastCallableUnreliable(int Value)
				{
				}

				UFUNCTION(Client, BlueprintCallable, WithValidation, Category="Coverage|NetworkMeta")
				void ClientValidatedNotify(int Value, FString Label)
				{
				}

				UFUNCTION()
				bool ClientValidatedNotify_Validate(int Value, FString Label)
				{
					return Value >= 0 && !Label.IsEmpty();
				}
			}
			)AS");
        FNetworkMetadataFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionNetworkCallableAuthorityMeta.as"));
        if(!Started)TestRunner->AddError(Fixture.Runtime.GetDiagnostic());
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionNetworkMetaActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("network callable/authority metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ServerAuthorityAction = FindFunctionForTest(ScriptClass, TEXT("ServerAuthorityAction"));
		UFunction* ClientHiddenEditorNotify = FindFunctionForTest(ScriptClass, TEXT("ClientHiddenEditorNotify"));
		UFunction* MulticastCallableUnreliable = FindFunctionForTest(ScriptClass, TEXT("MulticastCallableUnreliable"));
		UFunction* ClientValidatedNotify = FindFunctionForTest(ScriptClass, TEXT("ClientValidatedNotify"));
		UFunction* ClientValidatedNotifyValidate = FindFunctionForTest(ScriptClass, TEXT("ClientValidatedNotify_Validate"));
		ASSERT_THAT(IsNotNull(ServerAuthorityAction, TEXT("ServerAuthorityAction should be generated")));
		ASSERT_THAT(IsNotNull(ClientHiddenEditorNotify, TEXT("ClientHiddenEditorNotify should be generated")));
		ASSERT_THAT(IsNotNull(MulticastCallableUnreliable, TEXT("MulticastCallableUnreliable should be generated")));
		ASSERT_THAT(IsNotNull(ClientValidatedNotify, TEXT("ClientValidatedNotify should be generated")));
		ASSERT_THAT(IsNotNull(ClientValidatedNotifyValidate, TEXT("ClientValidatedNotify_Validate should be generated")));
		if (ServerAuthorityAction == nullptr || ClientHiddenEditorNotify == nullptr || MulticastCallableUnreliable == nullptr
			|| ClientValidatedNotify == nullptr || ClientValidatedNotifyValidate == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(ServerAuthorityAction,
			FUNC_Net | FUNC_NetServer | FUNC_NetReliable | FUNC_BlueprintCallable | FUNC_BlueprintAuthorityOnly),
			TEXT("server authority RPC should carry net, callable, reliable, and authority flags")));
		ASSERT_THAT(IsFalse(ServerAuthorityAction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("plain server RPC should use generated event wrapper without becoming BlueprintEvent-overridable")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|NetworkMeta")), ServerAuthorityAction->GetMetaData(TEXT("Category")),
			TEXT("server authority RPC Category should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Authority Server Action")), ServerAuthorityAction->GetMetaData(TEXT("DisplayName")),
			TEXT("server authority RPC DisplayName should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Reason")), ServerAuthorityAction->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("server authority RPC AdvancedDisplay should round-trip")));

		FIntProperty* ServerValue = CastField<FIntProperty>(FindParameterForTest(ServerAuthorityAction, TEXT("Value")));
		FStrProperty* ServerReason = CastField<FStrProperty>(FindParameterForTest(ServerAuthorityAction, TEXT("Reason")));
		ASSERT_THAT(IsNotNull(ServerValue, TEXT("server authority RPC int parameter should reflect")));
		ASSERT_THAT(IsNotNull(ServerReason, TEXT("server authority RPC FString parameter should reflect")));
		if (ServerValue == nullptr || ServerReason == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(ServerValue->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("AdvancedDisplay should not mark the required server RPC value")));
		ASSERT_THAT(IsTrue(ServerReason->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("AdvancedDisplay should mark the optional server RPC reason")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(ClientHiddenEditorNotify,
			FUNC_Net | FUNC_NetClient | FUNC_NetReliable),
			TEXT("hidden client RPC should carry net/client/reliable flags")));
		ASSERT_THAT(IsFalse(ClientHiddenEditorNotify->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("hidden client RPC should use generated event wrapper without becoming BlueprintEvent-overridable")));
		ASSERT_THAT(IsFalse(ClientHiddenEditorNotify->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("NotBlueprintCallable should suppress client RPC BlueprintCallable visibility")));
		ASSERT_THAT(IsTrue(ClientHiddenEditorNotify->HasMetaData(TEXT("CallInEditor")),
			TEXT("CallInEditor metadata should survive on hidden client RPC")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(MulticastCallableUnreliable,
			FUNC_Net | FUNC_NetMulticast | FUNC_BlueprintCallable),
			TEXT("unreliable multicast RPC should carry net/multicast/callable flags")));
		ASSERT_THAT(IsFalse(MulticastCallableUnreliable->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("unreliable multicast RPC should use generated event wrapper without becoming BlueprintEvent-overridable")));
		ASSERT_THAT(IsFalse(MulticastCallableUnreliable->HasAnyFunctionFlags(FUNC_NetReliable),
			TEXT("Unreliable multicast RPC should not carry FUNC_NetReliable")));
		ASSERT_THAT(AreEqual(FString(TEXT("multicast unreliable")), MulticastCallableUnreliable->GetMetaData(TEXT("Keywords")),
			TEXT("multicast RPC Keywords metadata should round-trip")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(ClientValidatedNotify,
			FUNC_Net | FUNC_NetClient | FUNC_NetReliable | FUNC_NetValidate | FUNC_BlueprintCallable),
			TEXT("client validated RPC should carry net/client/reliable/validate/callable flags")));
		ASSERT_THAT(IsFalse(ClientValidatedNotify->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("client validated RPC should use generated event wrapper without becoming BlueprintEvent-overridable")));
		ASSERT_THAT(IsFalse(ClientValidatedNotifyValidate->HasAnyFunctionFlags(FUNC_Net),
			TEXT("client validation companion should not be routed as RPC")));
		ASSERT_THAT(IsFalse(ClientValidatedNotifyValidate->HasAnyFunctionFlags(FUNC_NetValidate),
			TEXT("client validation companion should not carry FUNC_NetValidate")));

		FIntProperty* ClientValue = CastField<FIntProperty>(FindParameterForTest(ClientValidatedNotify, TEXT("Value")));
		FStrProperty* ClientLabel = CastField<FStrProperty>(FindParameterForTest(ClientValidatedNotify, TEXT("Label")));
		FIntProperty* ValidateValue = CastField<FIntProperty>(FindParameterForTest(ClientValidatedNotifyValidate, TEXT("Value")));
		FStrProperty* ValidateLabel = CastField<FStrProperty>(FindParameterForTest(ClientValidatedNotifyValidate, TEXT("Label")));
		FBoolProperty* ValidateReturn = CastField<FBoolProperty>(ClientValidatedNotifyValidate->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ClientValue, TEXT("client validated RPC Value parameter should reflect")));
		ASSERT_THAT(IsNotNull(ClientLabel, TEXT("client validated RPC Label parameter should reflect")));
		ASSERT_THAT(IsNotNull(ValidateValue, TEXT("client validate companion Value parameter should reflect")));
		ASSERT_THAT(IsNotNull(ValidateLabel, TEXT("client validate companion Label parameter should reflect")));
		ASSERT_THAT(IsNotNull(ValidateReturn, TEXT("client validate companion bool return should reflect")));
		if (ClientValue == nullptr || ClientLabel == nullptr || ValidateValue == nullptr || ValidateLabel == nullptr || ValidateReturn == nullptr)
		{
			return;
		}

		TArray<FProperty*> EndpointParams = GetOrderedParameters(ClientValidatedNotify);
		TArray<FProperty*> ValidateParams = GetOrderedParameters(ClientValidatedNotifyValidate);
		ASSERT_THAT(AreEqual(2, EndpointParams.Num(), TEXT("client validated RPC should expose two endpoint parameters")));
		ASSERT_THAT(AreEqual(2, ValidateParams.Num(), TEXT("client validate companion should expose two parameters")));
		if (EndpointParams.Num() != 2 || ValidateParams.Num() != 2)
		{
			return;
		}
		ASSERT_THAT(AreEqual(FName(TEXT("Value")), EndpointParams[0]->GetFName(),
			TEXT("client validated RPC should keep Value as first parameter")));
		ASSERT_THAT(AreEqual(FName(TEXT("Label")), EndpointParams[1]->GetFName(),
			TEXT("client validated RPC should keep Label as second parameter")));
		ASSERT_THAT(AreEqual(FName(TEXT("Value")), ValidateParams[0]->GetFName(),
			TEXT("client validate companion should keep Value as first parameter")));
		ASSERT_THAT(AreEqual(FName(TEXT("Label")), ValidateParams[1]->GetFName(),
			TEXT("client validate companion should keep Label as second parameter")));
		ASSERT_THAT(IsTrue(ValidateReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("client validate companion bool should be the return parameter")));
	}
};
}
#endif
