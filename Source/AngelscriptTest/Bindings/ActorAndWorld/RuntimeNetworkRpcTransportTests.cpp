#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "CoreGlobals.h"
#include "Editor.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Tests/NetTestHelpers.h"
#include "RuntimeNetworkWorldTestUtils.h"
#include "UObject/CoreNet.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/GarbageCollection.h"
#include "UObject/ObjectKey.h"

namespace AngelscriptRuntimeNetworkRpcTransportTests
{
    // Packet-level counterparts to the dormant NetMulticast/WithValidation
    // declaration cases in Legacy/Networking/AngelscriptNetworkRPCTests.cpp.
    struct FRpcNetworkSession
    {
        FAngelscriptRuntime Runtime;
        AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup WorldCleanup;
        TStrongObjectPtr<AActor> ServerHold;
        TUniquePtr<UE::Net::FTestWorlds> Worlds;
        AActor* Server=nullptr;
        AActor* Clients[2]={nullptr,nullptr};
        APlayerController* ServerControllers[2]={nullptr,nullptr};
        FAutomationTestBase* Runner=nullptr;
        UWorld* SavedWorld=nullptr;
        int32 SavedPieId=0,SavedContexts=0;
        bool SavedPieFlag=false;

        ~FRpcNetworkSession()
        {
            Worlds.Reset();WorldCleanup.Cleanup();ServerHold.Reset();RPC_ResetLastFailedReason();
            if(Runner)
            {
                const bool Clean=Runner->TestEqual(TEXT("RPC world restored"),static_cast<UWorld*>(GWorld),SavedWorld)
                    &Runner->TestEqual(TEXT("RPC PIE id restored"),UE::GetPlayInEditorID(),SavedPieId)
                    &Runner->TestEqual(TEXT("RPC PIE flag restored"),GIsPlayInEditorWorld,SavedPieFlag)
                    &Runner->TestEqual(TEXT("RPC world contexts restored"),GEngine->GetWorldContexts().Num(),SavedContexts);
                if(Clean)Runner->AddInfo(TEXT("RPC network cleanup: worldContextsRestored=1 globalWorldRestored=1 pieIdAndFlagRestored=1"));
            }
        }

        static int32 Read(AActor* Actor,const TCHAR* Name)
        {
            const FIntProperty* Property=Actor?FindFProperty<FIntProperty>(Actor->GetClass(),Name):nullptr;
            return Property?Property->GetPropertyValue_InContainer(Actor):MIN_int32;
        }

        bool Start(FAutomationTestBase& Test)
        {
            if(!Test.TestNotNull(TEXT("RPC engine"),GEngine)||!Test.TestNotNull(TEXT("RPC editor"),GEditor))return false;
            const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/network-rpc-transport")/Id);
            const FString Source=TEXT(R"AS(
class ARpcTransportActor : AActor
{
    default SetReplicates(true);
    UPROPERTY() int MulticastCount;
    UPROPERTY() int MulticastValue;
    UPROPERTY() int ValidationCount;
    UPROPERTY() int ValidatedValue;
    UPROPERTY() int ValidationOrder;
    UPROPERTY() int BodyCount;
    UPROPERTY() int BodyValue;
    UFUNCTION(NetMulticast) void ReceiveMulticast(int Value) { MulticastCount+=1; MulticastValue=Value; }
    UFUNCTION() void SendMulticast(int Value) { ReceiveMulticast(Value); }
    UFUNCTION(Server, WithValidation) void ServerValidated(int Value) { BodyCount+=1; BodyValue=Value; ValidationOrder=ValidationOrder*10+2; }
    UFUNCTION() bool ServerValidated_Validate(int Value) { ValidationCount+=1; ValidatedValue=Value; ValidationOrder=ValidationOrder*10+1; return Value>=0; }
    UFUNCTION() void SendValidated(int Value) { ServerValidated(Value); }
    UPROPERTY() bool AllowNoArg;
    UPROPERTY() int NoArgValidationCount;
    UPROPERTY() int NoArgBodyCount;
    UPROPERTY() int NoArgOrder;
    UFUNCTION(Server, WithValidation) void ServerNoArg() { NoArgBodyCount+=1; NoArgOrder=NoArgOrder*10+2; }
    UFUNCTION() bool ServerNoArg_Validate() { NoArgValidationCount+=1; NoArgOrder=NoArgOrder*10+1; return AllowNoArg; }
    UFUNCTION() void SendNoArg() { ServerNoArg(); }
    UPROPERTY() int ServerUnreliableCount;
    UPROPERTY() int ServerUnreliableValue;
    UPROPERTY() int ClientUnreliableCount;
    UPROPERTY() int ClientUnreliableValue;
    UPROPERTY() int MulticastUnreliableCount;
    UPROPERTY() int MulticastUnreliableValue;
    UFUNCTION(Server, Unreliable) void ServerUnreliable(int Value) { ServerUnreliableCount+=1; ServerUnreliableValue=Value; }
    UFUNCTION() void SendServerUnreliable(int Value) { ServerUnreliable(Value); }
    UFUNCTION(Client, Unreliable) void ClientUnreliable(int Value) { ClientUnreliableCount+=1; ClientUnreliableValue=Value; }
    UFUNCTION() void SendClientUnreliable(int Value) { ClientUnreliable(Value); }
    UFUNCTION(NetMulticast, Unreliable) void MulticastUnreliable(int Value) { MulticastUnreliableCount+=1; MulticastUnreliableValue=Value; }
    UFUNCTION() void SendMulticastUnreliable(int Value) { MulticastUnreliable(Value); }
}
)AS");
            if(!Test.TestTrue(TEXT("Write real RPC transport script"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/TEXT("RpcTransport.as")))))return false;
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASRpcTransport_")+Id;
            Runtime.Start(Request);if(!Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady()))return false;
            UClass* Class=Runtime.FindScriptClass(TEXT("ARpcTransportActor"));if(!Test.TestNotNull(TEXT("RPC script Actor class"),Class))return false;
            Runner=&Test;SavedWorld=GWorld;SavedPieId=UE::GetPlayInEditorID();SavedPieFlag=GIsPlayInEditorWorld;SavedContexts=GEngine->GetWorldContexts().Num();
            WorldCleanup.Begin();
            Worlds=MakeUnique<UE::Net::FTestWorlds>();Worlds->SetDescription(TEXT("Angelscript multicast and validation RPC transport"));
            if(!Test.TestTrue(TEXT("RPC server loaded"),Worlds->Server.IsLoaded()))return false;
            for(int32 Index=0;Index<2;++Index)
            {
                if(!Test.TestTrue(TEXT("RPC client connected"),Worlds->CreateAndConnectClient()))return false;
                ServerControllers[Index]=Worlds->GetServerPlayerControllerOfClient(Index);
                if(!Test.TestNotNull(TEXT("RPC owning controller"),ServerControllers[Index])||!Test.TestNotNull(TEXT("RPC native connection"),ServerControllers[Index]->GetNetConnection()))return false;
            }
            Server=Worlds->Server.GetWorld()->SpawnActor<AActor>(Class,FTransform::Identity);ServerHold.Reset(Server);
            if(!Test.TestNotNull(TEXT("RPC server Actor"),Server)||!Test.TestTrue(TEXT("RPC script replication enabled"),Server->GetIsReplicated()))return false;
            Server->bAlwaysRelevant=true;Server->SetOwner(ServerControllers[0]);
            const bool Ready=Worlds->TickUntil([&]()
            {
                if(!Worlds->IsServerObjectReplicated(Server))return false;
                for(int32 Index=0;Index<2;++Index)
                {
                    Clients[Index]=Cast<AActor>(Worlds->FindReplicatedObjectOnClient(Server,Index));
                    if(!IsValid(Clients[Index])||Clients[Index]==Server||Clients[Index]->GetClass()!=Class||Clients[Index]->GetWorld()!=Worlds->Clients[Index].GetWorld())return false;
                }
                return Clients[0]!=Clients[1]&&Clients[0]->GetOwner()==Worlds->Clients[0].GetWorld()->GetFirstPlayerController();
            },240);
            Test.AddInfo(FString::Printf(TEXT("RPC network setup: driver=%s iris=%d clients=%d distinctActors=%d ownerConnectionExact=%d"),*Worlds->Server.GetNetDriver()->GetClass()->GetPathName(),Worlds->Server.GetNetDriver()->IsUsingIrisReplication()?1:0,Worlds->Clients.Num(),Clients[0]&&Clients[1]&&Clients[0]!=Clients[1],Server->GetNetConnection()==ServerControllers[0]->GetNetConnection()));
            return Test.TestTrue(TEXT("RPC replicas and ownership ready"),Ready);
        }

        bool Call(FAutomationTestBase& Test,AActor* Actor,const TCHAR* Name,int32 Value)
        {
            UFunction* Function=Actor?Actor->FindFunction(FName(Name)):nullptr;
            if(!Test.TestNotNull(Name,Function)||!Test.TestEqual(TEXT("RPC sender int argument"),Function->ParmsSize,uint16(sizeof(int32))))return false;
            Actor->ProcessEvent(Function,&Value);return true;
        }

        bool AllowNoArgs(FAutomationTestBase& Test,bool Allowed)
        {
            FBoolProperty* Property=FindFProperty<FBoolProperty>(Server->GetClass(),TEXT("AllowNoArg"));
            if(!Test.TestNotNull(TEXT("Zero-argument validation decision"),Property))return false;
            Property->SetPropertyValue_InContainer(Server,Allowed);return true;
        }

        bool CallNoArgs(FAutomationTestBase& Test,AActor* Actor)
        {
            UFunction* Function=Actor->FindFunction(FName(TEXT("SendNoArg")));
            UFunction* Rpc=Actor->FindFunction(FName(TEXT("ServerNoArg")));
            if(!Test.TestNotNull(TEXT("Zero-argument sender"),Function)||!Test.TestNotNull(TEXT("Zero-argument server RPC"),Rpc))return false;
            if(!Test.TestEqual(TEXT("Sender has no parameter storage"),Function->ParmsSize,uint16(0))||!Test.TestEqual(TEXT("RPC has no parameter storage"),Rpc->ParmsSize,uint16(0)))return false;
            Actor->ProcessEvent(Function,nullptr);return true;
        }

        void ExpectNoArgDisconnect(FAutomationTestBase& Test)
        {
            Test.AddExpectedMessagePlain(TEXT("ReceivedRPC: RPC_GetLastFailedReason: ServerNoArg_Validate"),ELogVerbosity::Error,EAutomationExpectedMessageFlags::Contains,1);
            Test.AddExpectedMessagePlain(TEXT("UActorChannel::ProcessBunch: Replicator.ReceivedBunch failed.  Closing connection."),ELogVerbosity::Error,EAutomationExpectedMessageFlags::Contains,1);
            UNetDriver* Driver=Worlds->Clients[0].GetNetDriver();
            Test.AddExpectedMessagePlain(FString::Printf(TEXT("UEngine::BroadcastNetworkFailure: FailureType = ConnectionLost, ErrorString = Your connection to the host has been lost., Driver = %s"),*Driver->GetDescription()),ELogVerbosity::Error,EAutomationExpectedMessageFlags::Contains,1);
            Test.AddExpectedMessagePlain(FString::Printf(TEXT("Network Failure: %s[ConnectionLost]: Your connection to the host has been lost."),*Driver->NetDriverName.ToString()),ELogVerbosity::Warning,EAutomationExpectedMessageFlags::Contains,1);
        }

        void Observe(FAutomationTestBase& Test,const TCHAR* Stage)
        {
            Test.AddInfo(FString::Printf(TEXT("RPC validation observation: stage=%s validateCount=%d validatedValue=%d order=%d bodyCount=%d bodyValue=%d"),Stage,Read(Server,TEXT("ValidationCount")),Read(Server,TEXT("ValidatedValue")),Read(Server,TEXT("ValidationOrder")),Read(Server,TEXT("BodyCount")),Read(Server,TEXT("BodyValue"))));
        }
    };

TEST_CLASS_WITH_FLAGS(NetworkRpcTransport,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(ScriptMulticastReachesBothClientsAndClientOriginStaysLocal)
    {
        FRpcNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Server,TEXT("SendMulticast"),70)));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("MulticastCount"))));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Clients[0],TEXT("MulticastValue"))==70&&FRpcNetworkSession::Read(Session.Clients[1],TEXT("MulticastValue"))==70;},240)));
        for(AActor* Client:Session.Clients)ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Client,TEXT("MulticastCount"))));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Clients[0],TEXT("SendMulticast"),80)));
        Session.Worlds->TickAll(12);
        ASSERT_THAT(AreEqual(2,FRpcNetworkSession::Read(Session.Clients[0],TEXT("MulticastCount"))));
        ASSERT_THAT(AreEqual(80,FRpcNetworkSession::Read(Session.Clients[0],TEXT("MulticastValue"))));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("MulticastCount"))));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Clients[1],TEXT("MulticastCount"))));
        ASSERT_THAT(AreEqual(70,FRpcNetworkSession::Read(Session.Server,TEXT("MulticastValue"))));
        ASSERT_THAT(AreEqual(70,FRpcNetworkSession::Read(Session.Clients[1],TEXT("MulticastValue"))));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Server,TEXT("SendMulticast"),90)));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Clients[0],TEXT("MulticastValue"))==90&&FRpcNetworkSession::Read(Session.Clients[1],TEXT("MulticastValue"))==90;},240)));
        ASSERT_THAT(AreEqual(2,FRpcNetworkSession::Read(Session.Server,TEXT("MulticastCount"))));
        ASSERT_THAT(AreEqual(3,FRpcNetworkSession::Read(Session.Clients[0],TEXT("MulticastCount"))));
        ASSERT_THAT(AreEqual(2,FRpcNetworkSession::Read(Session.Clients[1],TEXT("MulticastCount"))));
        TestRunner->AddInfo(TEXT("Script multicast transport: clients=2 serverBroadcasts=2 serverLocalBodies=2 clientBodies=3,2 clientOriginLocalOnly=1 payloads=70,80,90 nonReplicatedCounters=1"));
    }

    TEST_METHOD(ValidatedServerRpcRunsValidationBeforeBodyOnlyOnServer)
    {
        FRpcNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Clients[0],TEXT("SendValidated"),47)));
        const bool Accepted=Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Server,TEXT("BodyCount"))==1;},240);
        Session.Observe(*TestRunner,TEXT("accepted"));ASSERT_THAT(IsTrue(Accepted));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("ValidationCount"))));
        ASSERT_THAT(AreEqual(47,FRpcNetworkSession::Read(Session.Server,TEXT("ValidatedValue"))));
        ASSERT_THAT(AreEqual(47,FRpcNetworkSession::Read(Session.Server,TEXT("BodyValue"))));
        ASSERT_THAT(AreEqual(12,FRpcNetworkSession::Read(Session.Server,TEXT("ValidationOrder"))));
        for(AActor* Client:Session.Clients)
        {
            ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Client,TEXT("ValidationCount"))));
            ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Client,TEXT("BodyCount"))));
        }
        ASSERT_THAT(AreEqual(USOCK_Open,Session.ServerControllers[0]->GetNetConnection()->GetConnectionState()));
        TestRunner->AddInfo(TEXT("Script validated RPC accepted: validateCalls=1 bodyCalls=1 input=47 order=12 serverOnly=1 connectionOpen=1"));
    }

    TEST_METHOD(RejectedValidatedServerRpcSkipsBodyAndClosesItsConnection)
    {
        FRpcNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        TStrongObjectPtr<UNetConnection> RejectedConnection(Session.ServerControllers[0]->GetNetConnection());
        ASSERT_THAT(AreEqual(USOCK_Open,RejectedConnection->GetConnectionState()));RPC_ResetLastFailedReason();
        // Exact stock UE diagnostics for a rejected received RPC; require both.
        TestRunner->AddExpectedError(TEXT("ReceivedRPC: RPC_GetLastFailedReason: ServerValidated_Validate"),EAutomationExpectedErrorFlags::Contains,1);
        TestRunner->AddExpectedError(TEXT("UActorChannel::ProcessBunch: Replicator.ReceivedBunch failed.  Closing connection."),EAutomationExpectedErrorFlags::Contains,1);
        UNetDriver* RejectedClientDriver=Session.Worlds->Clients[0].GetNetDriver();
        const FString LostText=TEXT("Your connection to the host has been lost.");
        const FString FailureError=FString::Printf(TEXT("UEngine::BroadcastNetworkFailure: FailureType = ConnectionLost, ErrorString = %s, Driver = %s"),*LostText,*RejectedClientDriver->GetDescription());
        const FString FailureWarning=FString::Printf(TEXT("Network Failure: %s[ConnectionLost]: %s"),*RejectedClientDriver->NetDriverName.ToString(),*LostText);
        TestRunner->AddExpectedMessagePlain(FailureError,ELogVerbosity::Error,EAutomationExpectedMessageFlags::Contains,1);
        TestRunner->AddExpectedMessagePlain(FailureWarning,ELogVerbosity::Warning,EAutomationExpectedMessageFlags::Contains,1);
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Clients[0],TEXT("SendValidated"),-7)));
        const bool Rejected=Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Server,TEXT("ValidationCount"))==1&&RejectedConnection->GetConnectionState()==USOCK_Closed;},240);
        Session.Observe(*TestRunner,TEXT("rejected"));ASSERT_THAT(IsTrue(Rejected));
        ASSERT_THAT(AreEqual(-7,FRpcNetworkSession::Read(Session.Server,TEXT("ValidatedValue"))));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("ValidationOrder"))));
        ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Session.Server,TEXT("BodyCount"))));
        ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Session.Server,TEXT("BodyValue"))));
        ASSERT_THAT(IsTrue(UE::Net::IsClientConnected(Session.Worlds->Clients[1])));
        TestRunner->AddInfo(TEXT("Script validated RPC rejected: validateCalls=1 input=-7 order=1 bodyCalls=0 rejectedConnectionClosed=1 otherClientConnected=1"));
    }
    TEST_METHOD(ZeroArgumentRemoteRpcValidatesBothAcceptanceAndRejection)
    {
        FRpcNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        ASSERT_THAT(IsTrue(Session.AllowNoArgs(*TestRunner,true)));RPC_ResetLastFailedReason();
        ASSERT_THAT(IsTrue(Session.CallNoArgs(*TestRunner,Session.Clients[0])));
        const bool Accepted=Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Server,TEXT("NoArgBodyCount"))==1;},240);
        TestRunner->AddInfo(FString::Printf(TEXT("Zero-argument RPC observation: mode=remote stage=accepted validate=%d body=%d order=%d"),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgValidationCount")),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgBodyCount")),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgOrder"))));
        ASSERT_THAT(IsTrue(Accepted));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgValidationCount"))));
        ASSERT_THAT(AreEqual(12,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgOrder"))));
        ASSERT_THAT(IsTrue(Session.AllowNoArgs(*TestRunner,false)));
        TStrongObjectPtr<UNetConnection> Connection(Session.ServerControllers[0]->GetNetConnection());
        Session.ExpectNoArgDisconnect(*TestRunner);
        ASSERT_THAT(IsTrue(Session.CallNoArgs(*TestRunner,Session.Clients[0])));
        const bool Rejected=Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Server,TEXT("NoArgValidationCount"))==2&&Connection->GetConnectionState()==USOCK_Closed;},240);
        TestRunner->AddInfo(FString::Printf(TEXT("Zero-argument RPC observation: mode=remote stage=rejected validate=%d body=%d order=%d closed=%d"),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgValidationCount")),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgBodyCount")),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgOrder")),Connection->GetConnectionState()==USOCK_Closed));
        ASSERT_THAT(IsTrue(Rejected));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgBodyCount"))));
        ASSERT_THAT(AreEqual(121,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgOrder"))));
        ASSERT_THAT(IsTrue(UE::Net::IsClientConnected(Session.Worlds->Clients[1])));
        TestRunner->AddInfo(TEXT("Zero-argument RPC remote: paramsSize=0 validateCalls=2 bodyCalls=1 order=121 acceptedThenRejected=1 rejectedConnectionClosed=1 otherClientConnected=1"));
    }

    TEST_METHOD(ZeroArgumentServerLocalRpcValidatesWithoutSendingOrClosingConnection)
    {
        FRpcNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        ASSERT_THAT(IsTrue(Session.AllowNoArgs(*TestRunner,true)));RPC_ResetLastFailedReason();
        ASSERT_THAT(IsTrue(Session.CallNoArgs(*TestRunner,Session.Server)));
        TestRunner->AddInfo(FString::Printf(TEXT("Zero-argument RPC observation: mode=local stage=accepted validate=%d body=%d order=%d"),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgValidationCount")),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgBodyCount")),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgOrder"))));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgValidationCount"))));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgBodyCount"))));
        ASSERT_THAT(AreEqual(12,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgOrder"))));
        ASSERT_THAT(IsNull(RPC_GetLastFailedReason()));
        ASSERT_THAT(IsTrue(Session.AllowNoArgs(*TestRunner,false)));
        ASSERT_THAT(IsTrue(Session.CallNoArgs(*TestRunner,Session.Server)));
        TestRunner->AddInfo(FString::Printf(TEXT("Zero-argument RPC observation: mode=local stage=rejected validate=%d body=%d order=%d"),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgValidationCount")),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgBodyCount")),FRpcNetworkSession::Read(Session.Server,TEXT("NoArgOrder"))));
        ASSERT_THAT(AreEqual(2,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgValidationCount"))));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgBodyCount"))));
        ASSERT_THAT(AreEqual(121,FRpcNetworkSession::Read(Session.Server,TEXT("NoArgOrder"))));
        ASSERT_THAT(AreEqual(FString(TEXT("ServerNoArg_Validate")),FString(RPC_GetLastFailedReason()?RPC_GetLastFailedReason():TEXT(""))));RPC_ResetLastFailedReason();
        Session.Worlds->TickAll(12);
        for(AActor* Client:Session.Clients)
        {
            ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Client,TEXT("NoArgValidationCount"))));
            ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Client,TEXT("NoArgBodyCount"))));
        }
        ASSERT_THAT(AreEqual(USOCK_Open,Session.ServerControllers[0]->GetNetConnection()->GetConnectionState()));
        TestRunner->AddInfo(TEXT("Zero-argument RPC local: paramsSize=0 validateCalls=2 bodyCalls=1 order=121 acceptedThenRejected=1 clientsUnchanged=1 connectionOpen=1"));
    }
    TEST_METHOD(UnreliableServerClientAndMulticastUseTheirNativeEndpoints)
    {
        FRpcNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        struct FEndpoint {const TCHAR* Name;EFunctionFlags Flag;};
        const FEndpoint Endpoints[]={{TEXT("ServerUnreliable"),FUNC_NetServer},{TEXT("ClientUnreliable"),FUNC_NetClient},{TEXT("MulticastUnreliable"),FUNC_NetMulticast}};
        for(const FEndpoint& Endpoint:Endpoints)
        {
            UFunction* Function=Session.Server->FindFunction(FName(Endpoint.Name));
            ASSERT_THAT(IsNotNull(Function));
            ASSERT_THAT(IsTrue(Function->HasAllFunctionFlags(FUNC_Net|Endpoint.Flag)));
            ASSERT_THAT(IsFalse(Function->HasAnyFunctionFlags(FUNC_NetReliable)));
        }
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Clients[0],TEXT("SendServerUnreliable"),101)));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Server,TEXT("ServerUnreliableCount"))==1;},240)));
        ASSERT_THAT(AreEqual(101,FRpcNetworkSession::Read(Session.Server,TEXT("ServerUnreliableValue"))));
        for(AActor* Client:Session.Clients)ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Client,TEXT("ServerUnreliableCount"))));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Server,TEXT("SendClientUnreliable"),202)));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Clients[0],TEXT("ClientUnreliableCount"))==1;},240)));
        ASSERT_THAT(AreEqual(202,FRpcNetworkSession::Read(Session.Clients[0],TEXT("ClientUnreliableValue"))));
        ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Session.Server,TEXT("ClientUnreliableCount"))));
        ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Session.Clients[1],TEXT("ClientUnreliableCount"))));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Server,TEXT("SendMulticastUnreliable"),303)));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FRpcNetworkSession::Read(Session.Server,TEXT("MulticastUnreliableCount"))==1&&FRpcNetworkSession::Read(Session.Clients[0],TEXT("MulticastUnreliableCount"))==1&&FRpcNetworkSession::Read(Session.Clients[1],TEXT("MulticastUnreliableCount"))==1;},240)));
        for(AActor* Actor:{Session.Server,Session.Clients[0],Session.Clients[1]})ASSERT_THAT(AreEqual(303,FRpcNetworkSession::Read(Actor,TEXT("MulticastUnreliableValue"))));
        Session.Worlds->TickAll(12);
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Server,TEXT("ServerUnreliableCount"))));
        ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Session.Clients[0],TEXT("ClientUnreliableCount"))));
        for(AActor* Actor:{Session.Server,Session.Clients[0],Session.Clients[1]})ASSERT_THAT(AreEqual(1,FRpcNetworkSession::Read(Actor,TEXT("MulticastUnreliableCount"))));
        for(AActor* Client:Session.Clients)ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Client,TEXT("ServerUnreliableCount"))));
        ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Session.Server,TEXT("ClientUnreliableCount"))));
        ASSERT_THAT(AreEqual(0,FRpcNetworkSession::Read(Session.Clients[1],TEXT("ClientUnreliableCount"))));
        TestRunner->AddInfo(TEXT("Unreliable RPC transport: serverPayload=101 ownerClientPayload=202 multicastPayload=303 serverBodies=1 clientBodies=1 multicastBodies=1,1,1 reliableFlags=0 nonReplicatedCounters=1 loopbackWithoutInjectedLoss=1"));
    }
};

TEST_CLASS_WITH_FLAGS(NetworkWorldCleanup,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(RejectedRpcWorldsDeinitializeSubsystemsBeforeGarbageCollection)
    {
        TSet<FObjectKey> InitializedBefore,WorldsBefore;
        for(UWorld* World:TObjectRange<UWorld>())WorldsBefore.Add(FObjectKey(World));
        for(UTickableWorldSubsystem* Subsystem:TObjectRange<UTickableWorldSubsystem>())
            if(Subsystem->IsInitialized())InitializedBefore.Add(FObjectKey(Subsystem));
        {
            FRpcNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
            ASSERT_THAT(IsTrue(Session.AllowNoArgs(*TestRunner,false)));
            TStrongObjectPtr<UNetConnection> Rejected(Session.ServerControllers[0]->GetNetConnection());
            Session.ExpectNoArgDisconnect(*TestRunner);
            ASSERT_THAT(IsTrue(Session.CallNoArgs(*TestRunner,Session.Clients[0])));
            ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return Rejected->GetConnectionState()==USOCK_Closed;},240)));
        }
        int32 NewUnownedInitialized=0;
        for(UTickableWorldSubsystem* Subsystem:TObjectRange<UTickableWorldSubsystem>())
        {
            UWorld* World=Subsystem->GetWorld();
            const bool HasContext=World&&GEngine->GetWorldContextFromWorld(World)!=nullptr;
            if(Subsystem->IsInitialized()&&!InitializedBefore.Contains(FObjectKey(Subsystem))&&!HasContext)
            {
                ++NewUnownedInitialized;
                TestRunner->AddInfo(FString::Printf(TEXT("Network cleanup live subsystem: subsystem=%s world=%s worldType=%d worldInitialized=%d existedBefore=%d hasGameInstance=%d hasContext=%d"),*Subsystem->GetPathName(),*GetPathNameSafe(World),World?int32(World->WorldType):-1,World&&World->IsInitialized(),World&&WorldsBefore.Contains(FObjectKey(World)),World&&World->GetGameInstance()!=nullptr,HasContext));
            }
        }
        TestRunner->AddInfo(FString::Printf(TEXT("Network cleanup pre-GC observation: newUnownedInitializedSubsystems=%d"),NewUnownedInitialized));
        // A later unrelated GC must not discover a network fixture's live subsystem.
        // Keep native errors visible and retain the existing destructor assertions.
        CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(AreEqual(0,NewUnownedInitialized));
        TestRunner->AddInfo(TEXT("Network cleanup GC boundary: rejectedConnection=1 nativeWorldsReleased=1 newUnownedInitializedSubsystems=0 nativeEnsureSuppression=0"));
    }
};
}
#endif
