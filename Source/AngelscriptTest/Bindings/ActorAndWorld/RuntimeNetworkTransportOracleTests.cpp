#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "CoreGlobals.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/Guid.h"
#include "Tests/NetTestHelpers.h"
#include "RuntimeNetworkWorldTestUtils.h"

namespace AngelscriptNativeNetworkTransportOracle
{
TEST_CLASS_WITH_FLAGS(NetworkTransportNativeOracle,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NativeDriverReplicatesStateAndRoutesServerAndClientRpc)
    {
        ASSERT_THAT(IsNotNull(GEngine));ASSERT_THAT(IsNotNull(GEditor));
        UWorld* SavedWorld=GWorld;const int32 SavedPieId=UE::GetPlayInEditorID();
        const bool SavedPieFlag=GIsPlayInEditorWorld;const int32 SavedContexts=GEngine->GetWorldContexts().Num();
        AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup WorldCleanup;
        WorldCleanup.Begin();
        {
            UE::Net::FTestWorlds Worlds;Worlds.SetDescription(TEXT("Angelscript native network transport oracle"));
            ASSERT_THAT(IsTrue(Worlds.Server.IsLoaded()));
            UWorld* ServerWorld=Worlds.Server.GetWorld();ASSERT_THAT(IsNotNull(ServerWorld));
            UNetDriver* ServerDriver=Worlds.Server.GetNetDriver();ASSERT_THAT(IsNotNull(ServerDriver));
            ASSERT_THAT(IsTrue(ServerDriver->IsServer()));ASSERT_THAT(IsTrue(Worlds.Server.GetPort()>0));
            ASSERT_THAT(IsTrue(Worlds.CreateAndConnectClient()));ASSERT_THAT(AreEqual(1,Worlds.Clients.Num()));
            UWorld* ClientWorld=Worlds.Clients[0].GetWorld();ASSERT_THAT(IsNotNull(ClientWorld));
            UNetDriver* ClientDriver=Worlds.Clients[0].GetNetDriver();ASSERT_THAT(IsNotNull(ClientDriver));
            ASSERT_THAT(IsTrue(ServerWorld!=ClientWorld));ASSERT_THAT(IsFalse(ClientDriver->IsServer()));
            ASSERT_THAT(IsTrue(ServerWorld->GetNetMode()!=NM_Standalone&&ServerWorld->GetNetMode()!=NM_Client));
            ASSERT_THAT(AreEqual(NM_Client,ClientWorld->GetNetMode()));
            ASSERT_THAT(IsTrue(UE::Net::IsClientConnected(Worlds.Clients[0])));ASSERT_THAT(IsTrue(UE::Net::IsServerConnected(Worlds.Server)));
            ASSERT_THAT(IsNotNull(ClientDriver->ServerConnection));ASSERT_THAT(AreEqual(USOCK_Open,ClientDriver->ServerConnection->GetConnectionState()));
            APlayerController* ServerPC=Worlds.GetServerPlayerControllerOfClient(0);ASSERT_THAT(IsNotNull(ServerPC));
            APlayerController* ClientPC=ClientWorld->GetFirstPlayerController();ASSERT_THAT(IsNotNull(ClientPC));
            ASSERT_THAT(IsTrue(ServerPC!=ClientPC));ASSERT_THAT(AreEqual(ServerWorld,ServerPC->GetWorld()));ASSERT_THAT(AreEqual(ClientWorld,ClientPC->GetWorld()));
            ASSERT_THAT(AreEqual(ROLE_Authority,ServerPC->GetLocalRole()));ASSERT_THAT(AreEqual(ROLE_AutonomousProxy,ClientPC->GetLocalRole()));
            ASSERT_THAT(IsNotNull(ServerPC->PlayerState.Get()));ASSERT_THAT(IsNotNull(ClientPC->PlayerState.Get()));
            ASSERT_THAT(IsTrue(ServerPC->PlayerState.Get()!=ClientPC->PlayerState.Get()));
            AActor* ServerActor=ServerWorld->SpawnActor<AActor>();ASSERT_THAT(IsNotNull(ServerActor));
            ServerActor->bAlwaysRelevant=true;ServerActor->SetOwner(ServerPC);ServerActor->SetReplicates(true);
            AActor* ClientActor=nullptr;
            ASSERT_THAT(IsTrue(Worlds.TickUntil([&]()
            {
                if(!Worlds.IsServerObjectReplicated(ServerActor))return false;
                ClientActor=Cast<AActor>(Worlds.FindReplicatedObjectOnClient(ServerActor,0));
                return IsValid(ClientActor)&&ClientActor!=ServerActor&&ClientActor->GetWorld()==ClientWorld;
            },240)));
            ASSERT_THAT(IsNotNull(ClientActor));ASSERT_THAT(IsFalse(ClientActor->HasAuthority()));
            ASSERT_THAT(IsFalse(ServerActor->IsHidden()));ASSERT_THAT(IsFalse(ClientActor->IsHidden()));
            ServerActor->SetActorHiddenInGame(true);
            ASSERT_THAT(IsTrue(Worlds.TickUntil([&](){return IsValid(ClientActor)&&ClientActor->IsHidden();},240)));
            const FString Nonce=TEXT("ASNative_")+FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
            ASSERT_THAT(IsTrue(ServerPC->PlayerState->GetPlayerName()!=Nonce));
            ClientPC->ServerChangeName(Nonce);
            ASSERT_THAT(IsTrue(Worlds.TickUntil([&](){return ServerPC->PlayerState&&ServerPC->PlayerState->GetPlayerName()==Nonce;},240)));
            ASSERT_THAT(IsTrue(Worlds.TickUntil([&](){return ClientPC->PlayerState&&ClientPC->PlayerState->GetPlayerName()==Nonce;},240)));
            ASSERT_THAT(IsTrue(ClientPC->GetViewTarget()!=ClientActor));
            ServerPC->ClientSetViewTarget(ServerActor,FViewTargetTransitionParams());
            ASSERT_THAT(IsTrue(Worlds.TickUntil([&](){return ClientPC->GetViewTarget()==ClientActor;},240)));
            TestRunner->AddInfo(FString::Printf(TEXT("Native network transport: driver=%s iris=%d serverPort=%d distinctWorlds=1 connectionOpen=1 distinctActors=1 replicatedHidden=1 clientToServerNameRpc=1 nameReplicatedBack=1 serverToClientViewRpc=1"),*ServerDriver->GetClass()->GetPathName(),ServerDriver->IsUsingIrisReplication()?1:0,Worlds.Server.GetPort()));
        }
        WorldCleanup.Cleanup();
        ASSERT_THAT(AreEqual(SavedWorld,static_cast<UWorld*>(GWorld)));ASSERT_THAT(AreEqual(SavedPieId,UE::GetPlayInEditorID()));
        ASSERT_THAT(AreEqual(SavedPieFlag,GIsPlayInEditorWorld));ASSERT_THAT(AreEqual(SavedContexts,GEngine->GetWorldContexts().Num()));
        TestRunner->AddInfo(TEXT("Native network cleanup: worldContextsRestored=1 globalWorldRestored=1 pieIdAndFlagRestored=1"));
    }
};
}
#endif
