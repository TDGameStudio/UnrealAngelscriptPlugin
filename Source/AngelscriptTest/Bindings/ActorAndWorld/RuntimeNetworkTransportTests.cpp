#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "Engine/Engine.h"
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
#include "UObject/UnrealType.h"

namespace AngelscriptRuntimeNetworkTransportTests
{
    struct FScriptNetworkSession
    {
        FAngelscriptEngine Runtime;
        AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup WorldCleanup;
        TUniquePtr<UE::Net::FTestWorlds> Worlds;
        UClass* Class=nullptr;
        AActor* Server=nullptr;
        AActor* Client=nullptr;
        ~FScriptNetworkSession(){Worlds.Reset();WorldCleanup.Cleanup();}

        static int32 Read(AActor* Actor,const TCHAR* Name)
        {
            const FIntProperty* Property=Actor?FindFProperty<FIntProperty>(Actor->GetClass(),Name):nullptr;
            return Property?Property->GetPropertyValue_InContainer(Actor):MIN_int32;
        }
        bool Call(FAutomationTestBase& Test,AActor* Actor,const TCHAR* Name,int32 Value)
        {
            UFunction* Function=Actor?Actor->FindFunction(FName(Name)):nullptr;
            if(!Test.TestNotNull(Name,Function))return false;
            if(!Test.TestEqual(TEXT("One int parameter"),Function->ParmsSize,uint16(sizeof(int32))))return false;
            Actor->ProcessEvent(Function,&Value);
            return true;
        }
        bool Start(FAutomationTestBase& Test)
        {
            const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/script-network-transport")/Id);
            const FString Source=TEXT(R"AS(
class AScriptNetworkParent : AActor
{
    AScriptNetworkParent()
    {
        SetReplicates(true);
    }
    UPROPERTY(ReplicatedUsing=OnRep_State) int State=17;
    UPROPERTY() int NotifyCount=0;
    UFUNCTION() void OnRep_State() { NotifyCount+=1; }
}
class AScriptNetworkActor : AScriptNetworkParent
{
    UPROPERTY(Replicated) int ChildState=23;
    UPROPERTY() int ServerRpcValue=0;
    UPROPERTY() int ClientRpcValue=0;
    UFUNCTION(Server) void ServerReceive(int Value) { ServerRpcValue=Value; State=Value; ChildState=Value+1; }
    UFUNCTION(Client) void ClientReceive(int Value) { ClientRpcValue=Value; }
    UFUNCTION() void SendServer(int Value) { ServerReceive(Value); }
    UFUNCTION() void SendClient(int Value) { ClientReceive(Value); }
    UFUNCTION() void SetServerState(int Value) { State=Value; ChildState=Value+1; }
}
)AS");
            if(!Test.TestTrue(TEXT("Write real networking script"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/TEXT("ScriptNetworkTransport.as")))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNetworkTransport_")+Id;
            Runtime.Start(Request);
            if(!Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady()))return false;
            Class=Runtime.FindScriptClass(TEXT("AScriptNetworkActor"));
            if(!Test.TestNotNull(TEXT("Published script Actor"),Class))return false;
            WorldCleanup.Begin();
            Worlds=MakeUnique<UE::Net::FTestWorlds>();Worlds->SetDescription(TEXT("Angelscript real network transport"));
            if(!Test.TestTrue(TEXT("Server loaded"),Worlds->Server.IsLoaded())||!Test.TestTrue(TEXT("Client connected"),Worlds->CreateAndConnectClient()))return false;
            APlayerController* Owner=Worlds->GetServerPlayerControllerOfClient(0);
            if(!Test.TestNotNull(TEXT("Server-side owning controller"),Owner))return false;
            Server=Worlds->Server.GetWorld()->SpawnActor<AActor>(Class,FTransform::Identity);
            if(!Test.TestNotNull(TEXT("Server script Actor"),Server)||!Test.TestTrue(TEXT("Script default enables replication"),Server->GetIsReplicated()))return false;
            Server->bAlwaysRelevant=true;Server->SetOwner(Owner);
            const bool Connected=Worlds->TickUntil([&]()
            {
                if(!Worlds->IsServerObjectReplicated(Server))return false;
                Client=Cast<AActor>(Worlds->FindReplicatedObjectOnClient(Server,0));
                return IsValid(Client)&&Client!=Server&&Client->GetClass()==Class&&Client->GetWorld()==Worlds->Clients[0].GetWorld();
            },240);
            Test.AddInfo(FString::Printf(TEXT("Script network setup: driver=%s iris=%d distinctActor=%d remoteClassExact=%d"),*Worlds->Server.GetNetDriver()->GetClass()->GetPathName(),Worlds->Server.GetNetDriver()->IsUsingIrisReplication()?1:0,Client&&Client!=Server,Client&&Client->GetClass()==Class));
            return Test.TestTrue(TEXT("Remote script Actor replicated through native driver"),Connected);
        }
    };

TEST_CLASS_WITH_FLAGS(NetworkTransport,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(ScriptActorReplicatesPropertiesAndRoutesReflectedRpc)
    {
        FScriptNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        ASSERT_THAT(IsTrue(Session.Server->HasAuthority()));ASSERT_THAT(IsFalse(Session.Client->HasAuthority()));
        ASSERT_THAT(AreEqual(17,FScriptNetworkSession::Read(Session.Server,TEXT("State"))));
        ASSERT_THAT(AreEqual(23,FScriptNetworkSession::Read(Session.Server,TEXT("ChildState"))));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Server,TEXT("SetServerState"),39)));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FScriptNetworkSession::Read(Session.Client,TEXT("State"))==39&&FScriptNetworkSession::Read(Session.Client,TEXT("ChildState"))==40&&FScriptNetworkSession::Read(Session.Client,TEXT("NotifyCount"))>0;},240)));
        ASSERT_THAT(AreEqual(0,FScriptNetworkSession::Read(Session.Server,TEXT("NotifyCount"))));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Client,TEXT("ServerReceive"),57)));
        ASSERT_THAT(AreEqual(0,FScriptNetworkSession::Read(Session.Client,TEXT("ServerRpcValue"))));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FScriptNetworkSession::Read(Session.Server,TEXT("ServerRpcValue"))==57&&FScriptNetworkSession::Read(Session.Client,TEXT("State"))==57&&FScriptNetworkSession::Read(Session.Client,TEXT("ChildState"))==58;},240)));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Server,TEXT("ClientReceive"),83)));
        ASSERT_THAT(AreEqual(0,FScriptNetworkSession::Read(Session.Server,TEXT("ClientRpcValue"))));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FScriptNetworkSession::Read(Session.Client,TEXT("ClientRpcValue"))==83;},240)));
        TestRunner->AddInfo(TEXT("Script network reflected transport: inheritedProperty=1 childProperty=1 repNotify=1 clientToServerRpc=1 stateReplicatedBack=1 serverToClientRpc=1 wrongEndpointUnchanged=1"));
    }
    TEST_METHOD(ScriptCallsRouteRpcThroughNativeCallspace)
    {
        FScriptNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Client,TEXT("SendServer"),61)));
        ASSERT_THAT(AreEqual(0,FScriptNetworkSession::Read(Session.Client,TEXT("ServerRpcValue"))));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FScriptNetworkSession::Read(Session.Server,TEXT("ServerRpcValue"))==61&&FScriptNetworkSession::Read(Session.Client,TEXT("State"))==61&&FScriptNetworkSession::Read(Session.Client,TEXT("ChildState"))==62;},240)));
        ASSERT_THAT(IsTrue(Session.Call(*TestRunner,Session.Server,TEXT("SendClient"),89)));
        ASSERT_THAT(AreEqual(0,FScriptNetworkSession::Read(Session.Server,TEXT("ClientRpcValue"))));
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&](){return FScriptNetworkSession::Read(Session.Client,TEXT("ClientRpcValue"))==89;},240)));
        TestRunner->AddInfo(TEXT("Script network script-call transport: vmSenderMethods=2 clientToServerRpc=1 replicatedState=1 serverToClientRpc=1 wrongEndpointUnchanged=1"));
    }
};
}
#endif
