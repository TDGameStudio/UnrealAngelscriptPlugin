#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Game/RuntimeMultipleInterfaceTestTypes.h"
#include "Core/AngelscriptEngine.h"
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

#if WITH_ANGELSCRIPT_TESTS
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
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASInterfaceCoverage_")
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
            if (Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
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

struct FBindFixture_RuntimeInterfaceCoverageTests_InterfaceCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using InterfaceCoverage = FBindFixture_RuntimeInterfaceCoverageTests_InterfaceCoverage_0;

    // Original: Legacy/Coverage/AngelscriptCoverageUInterfaceTests.cpp,
    // NativeMultipleInterfaceMetadataAndIndependentDispatch. Keep both metadata
    // entries, all BeginPlay observations, both setter values and reflected call.
    void NativeMultipleInterfaceMetadataAndIndependentDispatch()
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
        ParentRef.SetNativeMarker(FName("FromParentInterface"));
        SecondaryRef.SetSecondaryLabel("FromSecondaryInterface");
        IndependentDispatchWorked = ParentResult == 31 && SecondaryResult == 409;
    }
}
)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("MultipleInterfaces.as")))));
        FAngelscriptEngineStartupRequest Request{true, true};
        Request.SourceRoots.Add(Root); Request.ScriptPackageName = TEXT("/Script/ASInterfaceCoverage_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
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
    void MutableReferenceCannotImplementAValueInputInterface()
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
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASInvalidInterfaceInput_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsFalse(Ready));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("SetSecondaryLabel")), *Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("incompatible signature")), *Runtime.GetDiagnostic()));
        ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("UInvalidMutableInterfaceInput"))));
        ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageUInterfaceTests.cpp,
    // NativeInterfacePolymorphicReferencesAndParameters.
    void NativeInterfacePolymorphicReferencesAndParameters()
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-interface-polymorphism") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeInterfaceBaseActor : AActor, URuntimeMultiParentInterface
			{
				UPROPERTY()
				int NativeValue = 11;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UFUNCTION()
				int GetNativeValue() const
				{
					return NativeValue;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					NativeMarker = Marker;
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta + NativeValue;
				}
			}

			UCLASS()
			class ARuntimeInterfaceChildActor : AActor, URuntimeMultiChildInterface
			{
				UPROPERTY()
				int NativeValue = 23;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UFUNCTION()
				int GetChildValue() const
				{
					return 223;
				}

				UFUNCTION()
				int GetNativeValue() const
				{
					return 46;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					NativeMarker = Marker;
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta + NativeValue;
				}
			}

			UCLASS()
			class ARuntimeInterfacePolymorphicCollector : AActor
			{
				UPROPERTY()
				UObject FirstSource;

				UPROPERTY()
				UObject SecondSource;

				URuntimeMultiParentInterface CurrentRef;

				UPROPERTY()
				int PolymorphicSum = 0;

				UPROPERTY()
				int ParameterAdjustedValue = 0;

				UPROPERTY()
				int ChildInterfaceValue = 0;

				UPROPERTY()
				bool FirstAssigned = false;

				UPROPERTY()
				bool SecondAssigned = false;

				UPROPERTY()
				bool PolymorphicDispatchWorked = false;

				UPROPERTY()
				bool InterfaceParameterWorked = false;

				UPROPERTY()
				bool ChildCastWorked = false;

				void CaptureParent(URuntimeMultiParentInterface InInterface)
				{
					if (InInterface == nullptr)
						return;

					int Value = 5;
					InInterface.AdjustNativeValue(3, Value);
					ParameterAdjustedValue += Value;
					InterfaceParameterWorked = ParameterAdjustedValue == 50;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					URuntimeMultiParentInterface FirstRef = Cast<URuntimeMultiParentInterface>(FirstSource);
					URuntimeMultiParentInterface SecondRef = Cast<URuntimeMultiParentInterface>(SecondSource);

					FirstAssigned = FirstRef != nullptr;
					SecondAssigned = SecondRef != nullptr;
					if (FirstRef == nullptr || SecondRef == nullptr)
						return;

					PolymorphicSum = FirstRef.GetNativeValue() + SecondRef.GetNativeValue();
					PolymorphicDispatchWorked = PolymorphicSum == 57;

					CurrentRef = SecondRef;
					CaptureParent(FirstRef);
					CaptureParent(CurrentRef);

					URuntimeMultiChildInterface ChildRef = Cast<URuntimeMultiChildInterface>(SecondSource);
					ChildCastWorked = ChildRef != nullptr;
					if (ChildRef != nullptr)
					{
						ChildInterfaceValue = ChildRef.GetChildValue();
					}
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("PolymorphicInterfaces.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASInterfacePolymorphism_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeInterfacePolymorphicCollector"));
        UClass* BaseClass = Runtime.FindScriptClass(TEXT("ARuntimeInterfaceBaseActor"));
        UClass* ChildClass = Runtime.FindScriptClass(TEXT("ARuntimeInterfaceChildActor"));
        ASSERT_THAT(IsNotNull(Class)); ASSERT_THAT(IsNotNull(BaseClass)); ASSERT_THAT(IsNotNull(ChildClass));
        ASSERT_THAT(IsTrue(BaseClass->ImplementsInterface(URuntimeMultiParentInterface::StaticClass())));
        ASSERT_THAT(IsTrue(ChildClass->ImplementsInterface(URuntimeMultiParentInterface::StaticClass())));
        ASSERT_THAT(IsTrue(ChildClass->ImplementsInterface(URuntimeMultiChildInterface::StaticClass())));
        auto* FirstSource = FindFProperty<FObjectPropertyBase>(Class, TEXT("FirstSource"));
        auto* SecondSource = FindFProperty<FObjectPropertyBase>(Class, TEXT("SecondSource"));
        ASSERT_THAT(IsNotNull(FirstSource)); ASSERT_THAT(IsNotNull(SecondSource));
        FInterfaceCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* BaseActor = Fixture.World->SpawnActor<AActor>(BaseClass, FTransform::Identity);
        AActor* ChildActor = Fixture.World->SpawnActor<AActor>(ChildClass, FTransform::Identity);
        AActor* Collector = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(BaseActor)); ASSERT_THAT(IsNotNull(ChildActor)); ASSERT_THAT(IsNotNull(Collector));
        FirstSource->SetObjectPropertyValue_InContainer(Collector, BaseActor);
        SecondSource->SetObjectPropertyValue_InContainer(Collector, ChildActor);
        ASSERT_THAT(IsFalse(Collector->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Collector->HasActorBegunPlay()));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Collector, TEXT("FirstAssigned"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Collector, TEXT("SecondAssigned"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Collector, TEXT("PolymorphicDispatchWorked"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Collector, TEXT("InterfaceParameterWorked"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Collector, TEXT("ChildCastWorked"))));
        ASSERT_THAT(AreEqual(57, ReadInterfaceInt(Collector, TEXT("PolymorphicSum"))));
        ASSERT_THAT(AreEqual(50, ReadInterfaceInt(Collector, TEXT("ParameterAdjustedValue"))));
        ASSERT_THAT(AreEqual(223, ReadInterfaceInt(Collector, TEXT("ChildInterfaceValue"))));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageUInterfaceTests.cpp,
    // NativeSingleInterfaceMetadataAndReflectedDispatch.
    void NativeSingleInterfaceMetadataAndReflectedDispatch()
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-single-interface") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeSingleInterfaceActor : AActor, URuntimeMultiParentInterface
			{
				UPROPERTY()
				int NativeValue = 64;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UPROPERTY()
				int AdjustedValue = 0;

				UPROPERTY()
				bool SelfCastWorked = false;

				UPROPERTY()
				bool SelfDispatchWorked = false;

				UFUNCTION()
				int GetNativeValue() const
				{
					return NativeValue;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					NativeMarker = Marker;
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta + NativeValue;
					AdjustedValue = Value;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UObject SelfObject = this;
					URuntimeMultiParentInterface ParentRef = Cast<URuntimeMultiParentInterface>(SelfObject);
					SelfCastWorked = ParentRef != nullptr;
					if (ParentRef == nullptr)
						return;

					int Value = 3;
					ParentRef.AdjustNativeValue(5, Value);
					ParentRef.SetNativeMarker(FName("FromSingleInterfaceCast"));
					SelfDispatchWorked = ParentRef.GetNativeValue() == 64 && Value == 72;
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("SingleInterface.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASSingleInterface_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeSingleInterfaceActor")); ASSERT_THAT(IsNotNull(Class));
        ASSERT_THAT(IsTrue(Class->ImplementsInterface(URuntimeMultiParentInterface::StaticClass())));
        const auto* Parent = Class->Interfaces.FindByPredicate([](const FImplementedInterface& Entry)
            { return Entry.Class == URuntimeMultiParentInterface::StaticClass(); });
        ASSERT_THAT(IsNotNull(Parent)); ASSERT_THAT(IsTrue(Parent->bImplementedByK2));
        FInterfaceCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("SelfCastWorked"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("SelfDispatchWorked"))));
        ASSERT_THAT(AreEqual(72, ReadInterfaceInt(Actor, TEXT("AdjustedValue"))));
        UFunction* Getter = Class->FindFunctionByName(TEXT("GetNativeValue")); ASSERT_THAT(IsNotNull(Getter));
        struct FResult { int32 ReturnValue = MIN_int32; } Result;
        Actor->ProcessEvent(Getter, &Result); ASSERT_THAT(AreEqual(64, Result.ReturnValue));
        const auto* Marker = FindFProperty<FNameProperty>(Class, TEXT("NativeMarker")); ASSERT_THAT(IsNotNull(Marker));
        ASSERT_THAT(AreEqual(FName(TEXT("FromSingleInterfaceCast")), Marker->GetPropertyValue_InContainer(Actor)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageUInterfaceTests.cpp,
    // NativeInterfaceReferenceMemberAndDispatch.
    void NativeInterfaceReferenceMemberAndDispatch()
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-interface-member") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeInterfaceReferenceActor : AActor, URuntimeMultiParentInterface
			{
				URuntimeMultiParentInterface InterfaceRef;

				UPROPERTY()
				int NativeValue = 42;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UPROPERTY()
				bool DefaultNullWorked = false;

				UPROPERTY()
				bool AssignmentWorked = false;

				UPROPERTY()
				bool NullResetWorked = false;

				UPROPERTY()
				bool InterfaceCallWorked = false;

				UFUNCTION()
				int GetNativeValue() const
				{
					return NativeValue;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					NativeMarker = Marker;
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					URuntimeMultiParentInterface EmptyRef;
					DefaultNullWorked = EmptyRef == nullptr;

					UObject SelfObject = this;
					InterfaceRef = Cast<URuntimeMultiParentInterface>(SelfObject);
					AssignmentWorked = InterfaceRef != nullptr;

					if (InterfaceRef != nullptr)
					{
						InterfaceCallWorked = InterfaceRef.GetNativeValue() == 42;
						InterfaceRef.SetNativeMarker(FName("FromInterfaceRef"));
					}

					InterfaceRef = nullptr;
					NullResetWorked = InterfaceRef == nullptr;
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("InterfaceMember.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASInterfaceMember_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeInterfaceReferenceActor")); ASSERT_THAT(IsNotNull(Class));
        ASSERT_THAT(IsTrue(Class->ImplementsInterface(URuntimeMultiParentInterface::StaticClass())));
        FInterfaceCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        ASSERT_THAT(AreEqual(42, ReadInterfaceInt(Actor, TEXT("NativeValue")), TEXT("Scalar default must be initialized before BeginPlay")));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        ASSERT_THAT(AreEqual(42, ReadInterfaceInt(Actor, TEXT("NativeValue")), TEXT("Interface member writes must preserve NativeValue")));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("DefaultNullWorked"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("AssignmentWorked"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("InterfaceCallWorked"))));
        ASSERT_THAT(IsTrue(ReadInterfaceBool(Actor, TEXT("NullResetWorked"))));
        const auto* Marker = FindFProperty<FNameProperty>(Class, TEXT("NativeMarker")); ASSERT_THAT(IsNotNull(Marker));
        ASSERT_THAT(AreEqual(FName(TEXT("FromInterfaceRef")), Marker->GetPropertyValue_InContainer(Actor)));
    }

};

TEST_CASE("AngelscriptBind.Game.InterfaceCoverage.NativeMultipleInterfaceMetadataAndIndependentDispatch", "[Game][InterfaceCoverage]")
{
	FBindFixture_RuntimeInterfaceCoverageTests_InterfaceCoverage_0 FixtureInstance;
	FixtureInstance.NativeMultipleInterfaceMetadataAndIndependentDispatch();
}
TEST_CASE("AngelscriptBind.Game.InterfaceCoverage.MutableReferenceCannotImplementAValueInputInterface", "[Game][InterfaceCoverage]")
{
	FBindFixture_RuntimeInterfaceCoverageTests_InterfaceCoverage_0 FixtureInstance;
	FixtureInstance.MutableReferenceCannotImplementAValueInputInterface();
}
TEST_CASE("AngelscriptBind.Game.InterfaceCoverage.NativeInterfacePolymorphicReferencesAndParameters", "[Game][InterfaceCoverage]")
{
	FBindFixture_RuntimeInterfaceCoverageTests_InterfaceCoverage_0 FixtureInstance;
	FixtureInstance.NativeInterfacePolymorphicReferencesAndParameters();
}
TEST_CASE("AngelscriptBind.Game.InterfaceCoverage.NativeSingleInterfaceMetadataAndReflectedDispatch", "[Game][InterfaceCoverage]")
{
	FBindFixture_RuntimeInterfaceCoverageTests_InterfaceCoverage_0 FixtureInstance;
	FixtureInstance.NativeSingleInterfaceMetadataAndReflectedDispatch();
}
TEST_CASE("AngelscriptBind.Game.InterfaceCoverage.NativeInterfaceReferenceMemberAndDispatch", "[Game][InterfaceCoverage]")
{
	FBindFixture_RuntimeInterfaceCoverageTests_InterfaceCoverage_0 FixtureInstance;
	FixtureInstance.NativeInterfaceReferenceMemberAndDispatch();
}

#endif
