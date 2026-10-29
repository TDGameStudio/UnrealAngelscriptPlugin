#include "CQTest.h"
#include "RuntimeMultipleInterfaceTestTypes.h"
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

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    struct FInterfaceCoverageWorld
    {
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World = nullptr;
        bool Create()
        {
            if (!GEngine) return false;
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASInterfaceCoverage_")
                + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
            World = Instance->GetWorld();
            if (!World) return false;
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if (!World->SetGameMode(URL)) return false;
            World->InitializeActorsForPlay(URL);
            return World->AreActorsInitialized();
        }
        ~FInterfaceCoverageWorld()
        {
            if (!World) return;
            if (World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if (!World->bIsTearingDown) World->BeginTearingDown();
            if (Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World);
            World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
    int32 ReadInterfaceInt(const UObject* Object, const TCHAR* Name)
    {
        const auto* Property = FindFProperty<FIntProperty>(Object->GetClass(), Name);
        return Property ? Property->GetPropertyValue_InContainer(Object) : MIN_int32;
    }
    bool ReadInterfaceBool(const UObject* Object, const TCHAR* Name)
    {
        const auto* Property = FindFProperty<FBoolProperty>(Object->GetClass(), Name);
        return Property && Property->GetPropertyValue_InContainer(Object);
    }
}

TEST_CLASS_WITH_FLAGS(InterfaceCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    // Original: Legacy/Coverage/AngelscriptCoverageUInterfaceTests.cpp,
    // NativeMultipleInterfaceMetadataAndIndependentDispatch. Keep both metadata
    // entries, all BeginPlay observations, both setter values and reflected call.
    TEST_METHOD(NativeMultipleInterfaceMetadataAndIndependentDispatch)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-interfaces") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(// Restores the assertions in Legacy/Coverage/AngelscriptCoverageUInterfaceTests.cpp
// NativeMultipleInterfaceMetadataAndIndependentDispatch using the new Runtime.
UCLASS()
class ARuntimeMultipleInterfaceActor : AActor, URuntimeMultiParentInterface, URuntimeMultiSecondaryInterface
{
    UPROPERTY() int NativeValue = 31;
    UPROPERTY() FName NativeMarker = NAME_None;
    UPROPERTY() int SecondaryValue = 409;
    UPROPERTY() FString SecondaryLabel;
    UPROPERTY() int ParentResult = 0;
    UPROPERTY() int SecondaryResult = 0;
    UPROPERTY() bool ParentCastWorked = false;
    UPROPERTY() bool SecondaryCastWorked = false;
    UPROPERTY() bool IndependentDispatchWorked = false;

    UFUNCTION() int GetNativeValue() const { return NativeValue; }
    UFUNCTION() void SetNativeMarker(FName Marker) { NativeMarker = Marker; }
    UFUNCTION() void AdjustNativeValue(int Delta, int& Value) { Value += Delta + NativeValue; }
    UFUNCTION() int GetSecondaryValue() const { return SecondaryValue; }
    UFUNCTION() void SetSecondaryLabel(const FString& NewLabel) { SecondaryLabel = NewLabel; }

    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        UObject SelfObject = this;
        URuntimeMultiParentInterface ParentRef = Cast<URuntimeMultiParentInterface>(SelfObject);
        URuntimeMultiSecondaryInterface SecondaryRef = Cast<URuntimeMultiSecondaryInterface>(SelfObject);
        ParentCastWorked = ParentRef != nullptr;
        SecondaryCastWorked = SecondaryRef != nullptr;
        if (ParentRef == nullptr || SecondaryRef == nullptr)
            return;
        ParentResult = ParentRef.GetNativeValue();
        SecondaryResult = SecondaryRef.GetSecondaryValue();
        ParentRef.SetNativeMarker(n"FromParentInterface");
        SecondaryRef.SetSecondaryLabel("FromSecondaryInterface");
        IndependentDispatchWorked = ParentResult == 31 && SecondaryResult == 409;
    }
}
)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("MultipleInterfaces.as")))));
        FAngelscriptRuntimeStartupRequest Request{true, true};
        Request.SourceRoots.Add(Root); Request.ScriptPackageName = TEXT("/Script/ASInterfaceCoverage_") + Id;
        FAngelscriptRuntime Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeMultipleInterfaceActor"));
        ASSERT_THAT(IsNotNull(Class));
        ASSERT_THAT(IsTrue(Class->ImplementsInterface(URuntimeMultiParentInterface::StaticClass())));
        ASSERT_THAT(IsTrue(Class->ImplementsInterface(URuntimeMultiSecondaryInterface::StaticClass())));
        const auto* Parent = Class->Interfaces.FindByPredicate([](const FImplementedInterface& Entry)
            { return Entry.Class == URuntimeMultiParentInterface::StaticClass(); });
        const auto* Secondary = Class->Interfaces.FindByPredicate([](const FImplementedInterface& Entry)
            { return Entry.Class == URuntimeMultiSecondaryInterface::StaticClass(); });
        ASSERT_THAT(IsNotNull(Parent)); ASSERT_THAT(IsNotNull(Secondary));
        ASSERT_THAT(IsTrue(Parent->bImplementedByK2)); ASSERT_THAT(IsTrue(Secondary->bImplementedByK2));
        FInterfaceCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay();
        ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("ParentCastWorked"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("SecondaryCastWorked"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("IndependentDispatchWorked"))));
        ASSERT_THAT(AreEqual(31, ReadInterfaceInt(Actor, TEXT("ParentResult"))));
        ASSERT_THAT(AreEqual(409, ReadInterfaceInt(Actor, TEXT("SecondaryResult"))));
        const auto* Marker = FindFProperty<FNameProperty>(Class, TEXT("NativeMarker"));
        const auto* Label = FindFProperty<FStrProperty>(Class, TEXT("SecondaryLabel"));
        ASSERT_THAT(IsNotNull(Marker)); ASSERT_THAT(IsNotNull(Label));
        ASSERT_THAT(AreEqual(FName(TEXT("FromParentInterface")), Marker->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(FString(TEXT("FromSecondaryInterface")), Label->GetPropertyValue_InContainer(Actor)));
        UFunction* Getter = Class->FindFunctionByName(TEXT("GetSecondaryValue")); ASSERT_THAT(IsNotNull(Getter));
        struct FResult { int32 ReturnValue = MIN_int32; } Result;
        Actor->ProcessEvent(Getter, &Result); ASSERT_THAT(AreEqual(409, Result.ReturnValue));
    }
    TEST_METHOD(MutableReferenceCannotImplementAValueInputInterface)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/interface-input-reject") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
class UInvalidMutableInterfaceInput : UObject, URuntimeMultiSecondaryInterface
{
    UFUNCTION() int GetSecondaryValue() const { return 409; }
    UFUNCTION() void SetSecondaryLabel(FString& NewLabel) { }
}
)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("InvalidInput.as")))));
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASInvalidInterfaceInput_") + Id;
        FAngelscriptRuntime Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsFalse(Ready));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("SetSecondaryLabel")), *Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("incompatible signature")), *Runtime.GetDiagnostic()));
        ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("UInvalidMutableInterfaceInput"))));
        ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
    }

};
#endif
