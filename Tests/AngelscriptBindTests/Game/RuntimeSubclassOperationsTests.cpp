#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/StructOnScope.h"
#include "UObject/NoExportTypes.h"
#include "Templates/SubclassOf.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeSubclassOperationsTests
{
    struct FSubclassOperationsFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/subclass-operations")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction return/object script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASSubclassOperations_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction return/object Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASSubclassOperations_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction return/object World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction return/object GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FSubclassOperationsFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

struct FBindFixture_RuntimeSubclassOperationsTests_SubclassOperations_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using SubclassOperations = FBindFixture_RuntimeSubclassOperationsTests_SubclassOperations_0;

    void VerifyOperations(const TCHAR* Body)
    {
        const FString Source=FString(TEXT("UCLASS() class ASubclassOperationsActor:AActor { UFUNCTION() int Run(){"))+Body+TEXT("} }");
        FSubclassOperationsFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("Subclass operation source must start"),Fixture.Start(Source,TEXT("SubclassOperations.as"),TEXT("ASubclassOperationsActor")))){TestRunner->AddError(Fixture.Error);return;}
        UFunction* Function=Fixture.Actor->FindFunction(TEXT("Run"));
        if(!TestRunner->TestNotNull(TEXT("Subclass operation Run must exist"),Function))return;
        const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
        if(!TestRunner->TestNotNull(TEXT("Subclass operation must return int"),Return))return;
        FStructOnScope Parameters(Function);
        Fixture.Actor->ProcessEvent(Function,Parameters.GetStructMemory());
        TestRunner->TestEqual(TEXT("All subclass operation boundaries must pass"),Return->GetPropertyValue_InContainer(Parameters.GetStructMemory()),42);
    }
    void HierarchyChecksClassAndNullBoundaries()
    {
        VerifyOperations(TEXT("TSubclassOf<AActor> Value=AActor::StaticClass(); TSubclassOf<AActor> Empty; if(!Value.IsChildOf(AActor::StaticClass()))return 1; if(!Value.IsChildOf(UObject::StaticClass()))return 2; if(Empty.IsChildOf(AActor::StaticClass()))return 3; if(Value.IsChildOf(nullptr))return 4; return 42;"));
    }
    void ValueComparisonsPreserveEmptyAndCopiedClasses()
    {
        VerifyOperations(TEXT("TSubclassOf<AActor> Value=AActor::StaticClass(); TSubclassOf<AActor> Copy=Value; TSubclassOf<AActor> Empty; if(!(Value==Copy))return 1; if(Value!=Copy)return 2; if(Value==Empty)return 3; if(!(Empty!=Value))return 4; if(!(Empty==Empty))return 5; return 42;"));
    }
    void ClassHandleComparisonsDoNotConstructInvalidSubclasses()
    {
        VerifyOperations(TEXT("TSubclassOf<AActor> Value=AActor::StaticClass(); UClass Same=AActor::StaticClass(); UClass Unrelated=UObject::StaticClass(); if(!(Value==Same))return 1; if(Value!=Same)return 2; if(Value==Unrelated)return 3; if(!(Value!=Unrelated))return 4; return 42;"));
    }
    void NullComparisonsPreserveEmptyAndSelectedClasses()
    {
        VerifyOperations(TEXT("TSubclassOf<AActor> Empty; TSubclassOf<AActor> Value=AActor::StaticClass(); if(!(Empty==nullptr))return 1; if(Empty!=nullptr)return 2; if(Value==nullptr)return 3; if(!(Value!=nullptr))return 4; return 42;"));
    }
    void ConstReceiverOperationsPreserveClassIdentity()
    {
        VerifyOperations(TEXT("const TSubclassOf<AActor> Value=AActor::StaticClass(); UClass Other=AActor::StaticClass(); if(!Value.IsChildOf(Other))return 1; if(!(Value==Other))return 2; if(Value==nullptr)return 3; if(!Value.IsValid())return 4; return Value.Get()==Other?42:5;"));
    }
    void ExistingGetAndIsValidRemainUsable()
    {
        VerifyOperations(TEXT("TSubclassOf<AActor> Empty; TSubclassOf<AActor> Value=AActor::StaticClass(); if(Empty.IsValid())return 1; if(!Value.IsValid())return 2; if(Empty.Get()!=nullptr)return 3; if(Value.Get()!=AActor::StaticClass())return 4; return 42;"));
    }
};

TEST_CASE("AngelscriptBind.Game.SubclassOperations.HierarchyChecksClassAndNullBoundaries", "[Game][SubclassOperations]")
{
	FBindFixture_RuntimeSubclassOperationsTests_SubclassOperations_0 FixtureInstance;
	FixtureInstance.HierarchyChecksClassAndNullBoundaries();
}
TEST_CASE("AngelscriptBind.Game.SubclassOperations.ValueComparisonsPreserveEmptyAndCopiedClasses", "[Game][SubclassOperations]")
{
	FBindFixture_RuntimeSubclassOperationsTests_SubclassOperations_0 FixtureInstance;
	FixtureInstance.ValueComparisonsPreserveEmptyAndCopiedClasses();
}
TEST_CASE("AngelscriptBind.Game.SubclassOperations.ClassHandleComparisonsDoNotConstructInvalidSubclasses", "[Game][SubclassOperations]")
{
	FBindFixture_RuntimeSubclassOperationsTests_SubclassOperations_0 FixtureInstance;
	FixtureInstance.ClassHandleComparisonsDoNotConstructInvalidSubclasses();
}
TEST_CASE("AngelscriptBind.Game.SubclassOperations.NullComparisonsPreserveEmptyAndSelectedClasses", "[Game][SubclassOperations]")
{
	FBindFixture_RuntimeSubclassOperationsTests_SubclassOperations_0 FixtureInstance;
	FixtureInstance.NullComparisonsPreserveEmptyAndSelectedClasses();
}
TEST_CASE("AngelscriptBind.Game.SubclassOperations.ConstReceiverOperationsPreserveClassIdentity", "[Game][SubclassOperations]")
{
	FBindFixture_RuntimeSubclassOperationsTests_SubclassOperations_0 FixtureInstance;
	FixtureInstance.ConstReceiverOperationsPreserveClassIdentity();
}
TEST_CASE("AngelscriptBind.Game.SubclassOperations.ExistingGetAndIsValidRemainUsable", "[Game][SubclassOperations]")
{
	FBindFixture_RuntimeSubclassOperationsTests_SubclassOperations_0 FixtureInstance;
	FixtureInstance.ExistingGetAndIsValidRemainUsable();
}

}
#endif
