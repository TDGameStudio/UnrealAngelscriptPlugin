#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "CoreGlobals.h"
#include "Editor.h"
#include "Core/AngelscriptEngine.h"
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

namespace AngelscriptRuntimeNetworkConditionsTests
{
    // Supplemental packet-level coverage for the conditions and callbacks in
    // Legacy/Coverage/AngelscriptCoverageNetworkingTests.cpp. The retained old
    // inheritance/default-value scenarios remain separate and unchanged.
    struct FConditionalNetworkSession
    {
        FAngelscriptEngine Runtime;
        AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup WorldCleanup;
        TUniquePtr<UE::Net::FTestWorlds> Worlds;
        AActor* Server=nullptr;
        AActor* Clients[2]={nullptr,nullptr};
        APlayerController* ServerControllers[2]={nullptr,nullptr};
        FAutomationTestBase* Runner=nullptr;
        UWorld* SavedWorld=nullptr;
        int32 SavedPieId=0;
        int32 SavedContextCount=0;
        bool SavedPieFlag=false;

        ~FConditionalNetworkSession()
        {
            Worlds.Reset();WorldCleanup.Cleanup();
            if(Runner)
            {
                const bool Clean=Runner->TestEqual(TEXT("Conditional world restored"),static_cast<UWorld*>(GWorld),SavedWorld)
                    &Runner->TestEqual(TEXT("Conditional PIE id restored"),UE::GetPlayInEditorID(),SavedPieId)
                    &Runner->TestEqual(TEXT("Conditional PIE flag restored"),GIsPlayInEditorWorld,SavedPieFlag)
                    &Runner->TestEqual(TEXT("Conditional world contexts restored"),GEngine->GetWorldContexts().Num(),SavedContextCount);
                if(Clean)Runner->AddInfo(TEXT("Conditional network cleanup: worldContextsRestored=1 globalWorldRestored=1 pieIdAndFlagRestored=1"));
            }
        }

        static int32 Read(AActor* Actor,const TCHAR* Name)
        {
            const FIntProperty* Property=Actor?FindFProperty<FIntProperty>(Actor->GetClass(),Name):nullptr;
            return Property?Property->GetPropertyValue_InContainer(Actor):MIN_int32;
        }

        bool Start(FAutomationTestBase& Test)
        {
            const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/network-conditions")/Id);
            const FString Source=TEXT(R"AS(
class AConditionalReplicationParent : AActor
{
    AConditionalReplicationParent()
    {
        SetReplicates(true);
    }
    UPROPERTY(ReplicatedUsing=OnRep_SharedValue) int SharedValue;
    UPROPERTY() int SharedNotifyCount;
    UPROPERTY() int SharedObserved;
    UFUNCTION() void OnRep_SharedValue() { SharedNotifyCount+=1; SharedObserved=SharedValue; }
}
class AConditionalReplicationActor : AConditionalReplicationParent
{
    UPROPERTY(ReplicatedUsing=OnRep_OwnerValue, ReplicationCondition=OwnerOnly) int OwnerValue;
    UPROPERTY(ReplicatedUsing=OnRep_OthersValue, ReplicationCondition=SkipOwner) int OthersValue;
    UPROPERTY() int OwnerNotifyCount;
    UPROPERTY() int OthersNotifyCount;
    UPROPERTY() int OwnerObserved;
    UPROPERTY() int OthersObserved;
    UFUNCTION() void OnRep_OwnerValue() { OwnerNotifyCount+=1; OwnerObserved=OwnerValue; }
    UFUNCTION() void OnRep_OthersValue() { OthersNotifyCount+=1; OthersObserved=OthersValue; }
    UFUNCTION() void SetValues(int Base) { SharedValue=Base+1; OwnerValue=Base+2; OthersValue=Base+3; }
}
)AS");
            if(!Test.TestTrue(TEXT("Write conditional networking script"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/TEXT("ConditionalReplication.as")))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNetworkConditions_")+Id;
            Runtime.Start(Request);
            if(!Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady()))return false;
            UClass* Class=Runtime.FindScriptClass(TEXT("AConditionalReplicationActor"));
            if(!Test.TestNotNull(TEXT("Conditional script Actor class"),Class))return false;
            Runner=&Test;SavedWorld=GWorld;SavedPieId=UE::GetPlayInEditorID();SavedPieFlag=GIsPlayInEditorWorld;SavedContextCount=GEngine->GetWorldContexts().Num();
            WorldCleanup.Begin();
            Worlds=MakeUnique<UE::Net::FTestWorlds>();Worlds->SetDescription(TEXT("Angelscript two-client replication conditions"));
            if(!Test.TestTrue(TEXT("Conditional server loaded"),Worlds->Server.IsLoaded()))return false;
            for(int32 Index=0;Index<2;++Index)
            {
                if(!Test.TestTrue(TEXT("Connect real client"),Worlds->CreateAndConnectClient()))return false;
                ServerControllers[Index]=Worlds->GetServerPlayerControllerOfClient(Index);
                if(!Test.TestNotNull(TEXT("Server-side owning controller"),ServerControllers[Index]))return false;
                if(!Test.TestNotNull(TEXT("Open owning connection"),ServerControllers[Index]->GetNetConnection()))return false;
                if(!Test.TestEqual(TEXT("Actual client net mode"),Worlds->Clients[Index].GetWorld()->GetNetMode(),NM_Client))return false;
            }
            if(!Test.TestEqual(TEXT("Two client connections"),Worlds->Clients.Num(),2))return false;
            if(!Test.TestTrue(TEXT("Distinct native connections"),ServerControllers[0]->GetNetConnection()!=ServerControllers[1]->GetNetConnection()))return false;
            Server=Worlds->Server.GetWorld()->SpawnActor<AActor>(Class,FTransform::Identity);
            if(!Test.TestNotNull(TEXT("Conditional server Actor"),Server)||!Test.TestTrue(TEXT("Script enables replication"),Server->GetIsReplicated()))return false;
            if(!Test.TestTrue(TEXT("Actual server authority"),Server->HasAuthority()))return false;
            Server->bAlwaysRelevant=true;Server->SetOwner(ServerControllers[0]);
            const bool Replicated=Worlds->TickUntil([&]()
            {
                if(!Worlds->IsServerObjectReplicated(Server))return false;
                for(int32 Index=0;Index<2;++Index)
                {
                    Clients[Index]=Cast<AActor>(Worlds->FindReplicatedObjectOnClient(Server,Index));
                    if(!IsValid(Clients[Index])||Clients[Index]==Server||Clients[Index]->GetClass()!=Class||Clients[Index]->GetWorld()!=Worlds->Clients[Index].GetWorld())return false;
                }
                return Clients[0]!=Clients[1]&&Clients[0]->GetOwner()==Worlds->Clients[0].GetWorld()->GetFirstPlayerController();
            },240);
            Test.AddInfo(FString::Printf(TEXT("Conditional network setup: driver=%s iris=%d clients=%d distinctActors=%d ownerConnectionExact=%d"),*Worlds->Server.GetNetDriver()->GetClass()->GetPathName(),Worlds->Server.GetNetDriver()->IsUsingIrisReplication()?1:0,Worlds->Clients.Num(),Clients[0]&&Clients[1]&&Clients[0]!=Clients[1],Server->GetNetConnection()==ServerControllers[0]->GetNetConnection()));
            return Test.TestTrue(TEXT("Both remote script Actors and owner identity established"),Replicated)
                &&Test.TestTrue(TEXT("Actor uses owner connection"),Server->GetNetConnection()==ServerControllers[0]->GetNetConnection());
        }

        bool SetValues(FAutomationTestBase& Test,int32 Base)
        {
            UFunction* Function=Server?Server->FindFunction(FName(TEXT("SetValues"))):nullptr;
            if(!Test.TestNotNull(TEXT("Script setter"),Function)||!Test.TestEqual(TEXT("One int setter parameter"),Function->ParmsSize,uint16(sizeof(int32))))return false;
            Server->ProcessEvent(Function,&Base);Server->ForceNetUpdate();return true;
        }

        bool WaitValues(int32 Shared,int32 Owner0,int32 Others0,int32 Owner1,int32 Others1)
        {
            return Worlds->TickUntil([&]()
            {
                return Read(Clients[0],TEXT("SharedValue"))==Shared&&Read(Clients[1],TEXT("SharedValue"))==Shared
                    &&Read(Clients[0],TEXT("OwnerValue"))==Owner0&&Read(Clients[0],TEXT("OthersValue"))==Others0
                    &&Read(Clients[1],TEXT("OwnerValue"))==Owner1&&Read(Clients[1],TEXT("OthersValue"))==Others1;
            },240);
        }

        void Observe(FAutomationTestBase& Test,const TCHAR* Stage)
        {
            for(int32 Index=0;Index<2;++Index)
                Test.AddInfo(FString::Printf(TEXT("Conditional network observation: stage=%s client=%d values=%d,%d,%d notify=%d,%d,%d observed=%d,%d,%d"),Stage,Index,Read(Clients[Index],TEXT("SharedValue")),Read(Clients[Index],TEXT("OwnerValue")),Read(Clients[Index],TEXT("OthersValue")),Read(Clients[Index],TEXT("SharedNotifyCount")),Read(Clients[Index],TEXT("OwnerNotifyCount")),Read(Clients[Index],TEXT("OthersNotifyCount")),Read(Clients[Index],TEXT("SharedObserved")),Read(Clients[Index],TEXT("OwnerObserved")),Read(Clients[Index],TEXT("OthersObserved"))));
        }
    };

TEST_CLASS_WITH_FLAGS(NetworkConditions,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(OwnerOnlyAndSkipOwnerDeliverChangesAndNotifyOnlyTheirRecipients)
    {
        FConditionalNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        ASSERT_THAT(IsTrue(Session.SetValues(*TestRunner,10)));
        const bool First=Session.WaitValues(11,12,0,0,13);Session.Observe(*TestRunner,TEXT("first"));ASSERT_THAT(IsTrue(First));
        ASSERT_THAT(AreEqual(1,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("SharedNotifyCount"))));
        ASSERT_THAT(AreEqual(1,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("SharedNotifyCount"))));
        ASSERT_THAT(AreEqual(1,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OwnerNotifyCount"))));
        ASSERT_THAT(AreEqual(0,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OwnerNotifyCount"))));
        ASSERT_THAT(AreEqual(0,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OthersNotifyCount"))));
        ASSERT_THAT(AreEqual(1,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OthersNotifyCount"))));
        ASSERT_THAT(AreEqual(12,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OwnerObserved"))));
        ASSERT_THAT(AreEqual(13,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OthersObserved"))));
        Session.Worlds->TickAll(12);
        ASSERT_THAT(AreEqual(1,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("SharedNotifyCount"))));
        ASSERT_THAT(AreEqual(1,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("SharedNotifyCount"))));
        ASSERT_THAT(IsTrue(Session.SetValues(*TestRunner,20)));
        const bool Second=Session.WaitValues(21,22,0,0,23);Session.Observe(*TestRunner,TEXT("second"));ASSERT_THAT(IsTrue(Second));
        for(int32 Index=0;Index<2;++Index)
        {
            ASSERT_THAT(AreEqual(2,FConditionalNetworkSession::Read(Session.Clients[Index],TEXT("SharedNotifyCount"))));
            ASSERT_THAT(AreEqual(21,FConditionalNetworkSession::Read(Session.Clients[Index],TEXT("SharedObserved"))));
        }
        ASSERT_THAT(AreEqual(2,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OwnerNotifyCount"))));
        ASSERT_THAT(AreEqual(0,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OwnerNotifyCount"))));
        ASSERT_THAT(AreEqual(0,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OthersNotifyCount"))));
        ASSERT_THAT(AreEqual(2,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OthersNotifyCount"))));
        ASSERT_THAT(AreEqual(22,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OwnerObserved"))));
        ASSERT_THAT(AreEqual(23,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OthersObserved"))));
        for(const TCHAR* Name:{TEXT("SharedNotifyCount"),TEXT("OwnerNotifyCount"),TEXT("OthersNotifyCount")})
            ASSERT_THAT(AreEqual(0,FConditionalNetworkSession::Read(Session.Server,Name)));
        TestRunner->AddInfo(TEXT("Conditional replication delivery: clients=2 inheritedShared=1 ownerOnly=1 skipOwner=1 changedStates=2 repNotifyPerChange=1 callbackSeesNewValue=1 filteredClientsUnchanged=1 noServerNotify=1"));
    }

    TEST_METHOD(OwnershipTransferSwitchesConditionsWithoutClearingPreviouslyReceivedValues)
    {
        FConditionalNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner)));
        ASSERT_THAT(IsTrue(Session.SetValues(*TestRunner,10)));
        ASSERT_THAT(IsTrue(Session.WaitValues(11,12,0,0,13)));
        Session.Server->SetOwner(Session.ServerControllers[1]);Session.Server->ForceNetUpdate();
        ASSERT_THAT(IsTrue(Session.Worlds->TickUntil([&]()
        {
            return Session.Clients[1]->GetOwner()==Session.Worlds->Clients[1].GetWorld()->GetFirstPlayerController()
                &&Session.Clients[0]->GetOwner()!=Session.Worlds->Clients[0].GetWorld()->GetFirstPlayerController();
        },240)));
        ASSERT_THAT(IsTrue(Session.Server->GetNetConnection()==Session.ServerControllers[1]->GetNetConnection()));
        // Settle any ownership-triggered resend before measuring the next
        // authored change; the test does not require a resend of unchanged data.
        Session.Worlds->TickAll(12);
        const int32 FormerOwnerCount=FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OwnerNotifyCount"));
        const int32 NewOwnerCount=FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OwnerNotifyCount"));
        const int32 FormerOthersCount=FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OthersNotifyCount"));
        const int32 NewOthersCount=FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OthersNotifyCount"));
        ASSERT_THAT(IsTrue(Session.SetValues(*TestRunner,30)));
        const bool Switched=Session.WaitValues(31,12,33,32,13);Session.Observe(*TestRunner,TEXT("transferred"));ASSERT_THAT(IsTrue(Switched));
        ASSERT_THAT(AreEqual(FormerOwnerCount,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OwnerNotifyCount"))));
        ASSERT_THAT(AreEqual(NewOwnerCount+1,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OwnerNotifyCount"))));
        ASSERT_THAT(AreEqual(FormerOthersCount+1,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OthersNotifyCount"))));
        ASSERT_THAT(AreEqual(NewOthersCount,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OthersNotifyCount"))));
        Session.Worlds->TickAll(12);
        ASSERT_THAT(AreEqual(12,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OwnerValue"))));
        ASSERT_THAT(AreEqual(13,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OthersValue"))));
        ASSERT_THAT(AreEqual(32,FConditionalNetworkSession::Read(Session.Clients[1],TEXT("OwnerObserved"))));
        ASSERT_THAT(AreEqual(33,FConditionalNetworkSession::Read(Session.Clients[0],TEXT("OthersObserved"))));
        TestRunner->AddInfo(TEXT("Conditional replication ownership: clients=2 nativeOwnerConnectionChanged=1 ownerOnlyRecipientSwitched=1 skipOwnerRecipientSwitched=1 previousValuesRetained=1 notifyRecipientsSwitched=1"));
    }
};
}
#endif
