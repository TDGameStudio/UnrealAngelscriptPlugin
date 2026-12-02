#include "CQTest.h"
#include "BlueprintCompilationManager.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASStruct.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeStructuralStructMigrationTests
{
    struct FStructMigrationFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/struct-migration") / Id);
        FAngelscriptRuntime Runtime;
        bool Write(bool Changed)
        {
            const FString Source = FString(TEXT("USTRUCT()\nstruct FStructuralLivePayload {\nUPROPERTY() int Value = 3;\nUPROPERTY() FString Label = \"initial\";\n"))
                + (Changed ? TEXT("UPROPERTY() int Bonus = 7;\n") : TEXT(""))
                + TEXT("}\nclass AStructuralPayloadActor : AActor {\nUPROPERTY() FStructuralLivePayload Payload;\ndefault Payload.Value = ")
                + (Changed ? TEXT("5") : TEXT("3"))
                + TEXT(";\ndefault Payload.Label = \"") + (Changed ? TEXT("new-default") : TEXT("initial"))
                + TEXT("\";\nUFUNCTION() int Read() { return Payload.Value")
                + (Changed ? TEXT(" + Payload.Bonus") : TEXT("")) + TEXT("; }\n}\n");
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / TEXT("StructMigration.as")));
        }
        bool Start()
        {
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASStructMigration_") + Id;
            Runtime.Start(Request); return Runtime.IsReady();
        }
        UASStruct* FindStruct() const
        {
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            if (!Context) return nullptr;
            auto Desc = Context->GetClass(TEXT("FStructuralLivePayload"));
            return Desc.IsValid() ? Cast<UASStruct>(Desc->Struct) : nullptr;
        }
    };
}
using namespace AngelscriptRuntimeStructuralStructMigrationTests;

TEST_CLASS_WITH_FLAGS(StructuralStructMigration, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{

    TEST_METHOD(NativeActorHierarchyReplacementKeepsExistingValuesBeforeApplyingNewDefaults)
    {
        // This oracle uses native Actor fields and raw UE Blueprint classes.
        // It never creates a script Runtime or calls the AS reload adapter.
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        auto CreateNativeBlueprint = [](const FString& Name)
        {
            UPackage* Package = CreatePackage(*(TEXT("/Temp/") + Name));
            if (!Package) return static_cast<UBlueprint*>(nullptr);
            Package->SetFlags(RF_Transient);
            UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), Package,
                FName(*Name), BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("NativeStructMigrationOracle"));
            if (Blueprint) FKismetEditorUtilities::CompileBlueprint(Blueprint);
            return Blueprint;
        };
        TStrongObjectPtr<UBlueprint> OldBlueprint(CreateNativeBlueprint(TEXT("BP_StructOracleOld_") + Id));
        TStrongObjectPtr<UBlueprint> NewBlueprint(CreateNativeBlueprint(TEXT("BP_StructOracleNew_") + Id));
        ASSERT_THAT(IsNotNull(OldBlueprint.Get())); ASSERT_THAT(IsNotNull(NewBlueprint.Get()));
        ON_SCOPE_EXIT
        {
            for (UBlueprint* Blueprint : {OldBlueprint.Get(), NewBlueprint.Get()})
            {
                if (Blueprint->GeneratedClass) Blueprint->GeneratedClass->MarkAsGarbage();
                Blueprint->GetOutermost()->MarkAsGarbage(); Blueprint->MarkAsGarbage();
            }
        };
        UClass* OldClass = OldBlueprint->GeneratedClass.Get();
        UClass* NewClass = NewBlueprint->GeneratedClass.Get();
        ASSERT_THAT(IsNotNull(OldClass)); ASSERT_THAT(IsNotNull(NewClass));
        FStructProperty* Tick = FindFProperty<FStructProperty>(AActor::StaticClass(), TEXT("PrimaryActorTick"));
        ASSERT_THAT(IsNotNull(Tick));
        FFloatProperty* Interval = FindFProperty<FFloatProperty>(Tick->Struct, TEXT("TickInterval"));
        ASSERT_THAT(IsNotNull(Interval));
        ASSERT_THAT(IsFalse(Interval->HasAnyPropertyFlags(CPF_Transient)));
        auto NativeInterval = [Tick, Interval](UObject* Object)
        { return Interval->ContainerPtrToValuePtr<float>(Tick->ContainerPtrToValuePtr<void>(Object)); };
        AActor* OldCdo = Cast<AActor>(OldClass->GetDefaultObject());
        AActor* NewCdo = Cast<AActor>(NewClass->GetDefaultObject());
        ASSERT_THAT(IsNotNull(OldCdo)); ASSERT_THAT(IsNotNull(NewCdo));
        OldCdo->InitialLifeSpan = 3.f; *NativeInterval(OldCdo) = 3.;
        NewCdo->InitialLifeSpan = 5.f; *NativeInterval(NewCdo) = 5.;
        // Direct native CDO edits require the same list refresh as Blueprint compilation.
        CastChecked<UBlueprintGeneratedClass>(OldClass)->UpdateCustomPropertyListForPostConstruction();
        CastChecked<UBlueprintGeneratedClass>(NewClass)->UpdateCustomPropertyListForPostConstruction();
        FActorTestSpawner Spawner; Spawner.InitializeGameSubsystems();
        AActor* Edited = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), OldClass);
        AActor* Unedited = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), OldClass);
        AActor& EditedHolder = Spawner.SpawnActor<AActor>();
        AActor& UneditedHolder = Spawner.SpawnActor<AActor>();
        EditedHolder.SetOwner(Edited); UneditedHolder.SetOwner(Unedited);
        TestRunner->AddInfo(FString::Printf(TEXT("Native struct migration setup: classMatches=%d cdo=%g,%g instance=%g,%g"), Unedited->GetClass() == OldClass, OldCdo->InitialLifeSpan, *NativeInterval(OldCdo), Unedited->InitialLifeSpan, *NativeInterval(Unedited)));
        ASSERT_THAT(IsTrue(Unedited->GetClass() == OldClass));
        ASSERT_THAT(IsTrue(Unedited->InitialLifeSpan == 3.f));
        ASSERT_THAT(IsTrue(*NativeInterval(Unedited) == 3.));
        Edited->InitialLifeSpan = 42.f; *NativeInterval(Edited) = 42.;
        TMap<UClass*, UClass*> Replacements; Replacements.Add(OldClass, NewClass);
        FBlueprintCompilationManager::ReparentHierarchies(Replacements);
        AActor* MigratedEdited = EditedHolder.GetOwner();
        AActor* MigratedUnedited = UneditedHolder.GetOwner();
        ASSERT_THAT(IsNotNull(MigratedEdited)); ASSERT_THAT(IsNotNull(MigratedUnedited));
        ASSERT_THAT(IsTrue(MigratedEdited != Edited)); ASSERT_THAT(IsTrue(MigratedUnedited != Unedited));
        ASSERT_THAT(IsTrue(MigratedEdited->GetClass() == NewClass)); ASSERT_THAT(IsTrue(MigratedUnedited->GetClass() == NewClass));
        const float CopiedCdo = CastChecked<AActor>(NewClass->GetDefaultObject())->InitialLifeSpan;
        // Match the adapter's explicit post-replacement CDO default application.
        NewCdo = CastChecked<AActor>(NewClass->GetDefaultObject());
        NewCdo->InitialLifeSpan = 5.f; *NativeInterval(NewCdo) = 5.;
        CastChecked<UBlueprintGeneratedClass>(NewClass)->UpdateCustomPropertyListForPostConstruction();
        AActor* Fresh = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), NewClass);
        TestRunner->AddInfo(FString::Printf(TEXT("Native struct migration oracle: copiedCdo=%g edited=%g,%g unedited=%g,%g fresh=%g,%g nativeOwnerReferences=2 scriptRuntimeUsed=0"),
            CopiedCdo, MigratedEdited->InitialLifeSpan, *NativeInterval(MigratedEdited),
            MigratedUnedited->InitialLifeSpan, *NativeInterval(MigratedUnedited), Fresh->InitialLifeSpan, *NativeInterval(Fresh)));
        ASSERT_THAT(IsTrue(MigratedEdited->InitialLifeSpan == 42.f)); ASSERT_THAT(IsTrue(*NativeInterval(MigratedEdited) == 42.));
        ASSERT_THAT(IsTrue(MigratedUnedited->InitialLifeSpan == 3.f)); ASSERT_THAT(IsTrue(*NativeInterval(MigratedUnedited) == 3.));
        ASSERT_THAT(IsTrue(Fresh->InitialLifeSpan == 5.f)); ASSERT_THAT(IsTrue(*NativeInterval(Fresh) == 5.));
    }

    TEST_METHOD(ExistingActorStructValuesAndNativeOwnerReferencesFollowLayoutReplacement)
    {
        FStructMigrationFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(false)));
        ASSERT_THAT(IsTrue(Fixture.Start(), *Fixture.Runtime.GetDiagnostic()));
        auto* Sdk = Fixture.Runtime.GetScriptEngine();
        TStrongObjectPtr<UASStruct> OldStruct(Fixture.FindStruct());
        ASSERT_THAT(IsNotNull(OldStruct.Get()));
        const int32 OldSize = OldStruct->GetStructureSize();
        FIntProperty* OldValue = FindFProperty<FIntProperty>(OldStruct.Get(), TEXT("Value"));
        FStrProperty* OldLabel = FindFProperty<FStrProperty>(OldStruct.Get(), TEXT("Label"));
        ASSERT_THAT(IsNotNull(OldValue)); ASSERT_THAT(IsNotNull(OldLabel));
        ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(OldStruct.Get(), TEXT("Bonus"))));
        UClass* OldClass = Fixture.Runtime.FindScriptClass(TEXT("AStructuralPayloadActor"));
        ASSERT_THAT(IsNotNull(OldClass));
        FStructProperty* OldPayload = FindFProperty<FStructProperty>(OldClass, TEXT("Payload"));
        ASSERT_THAT(IsNotNull(OldPayload)); ASSERT_THAT(IsTrue(OldPayload->Struct == OldStruct.Get()));
        FActorTestSpawner Spawner;
        Spawner.InitializeGameSubsystems();
        AActor* Edited = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), OldClass);
        AActor* Unedited = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), OldClass);
        AActor& EditedHolder = Spawner.SpawnActor<AActor>();
        AActor& UneditedHolder = Spawner.SpawnActor<AActor>();
        ASSERT_THAT(IsNotNull(Edited)); ASSERT_THAT(IsNotNull(Unedited));
        EditedHolder.SetOwner(Edited); UneditedHolder.SetOwner(Unedited);
        void* EditedPayload = OldPayload->ContainerPtrToValuePtr<void>(Edited);
        OldValue->SetPropertyValue_InContainer(EditedPayload, 42);
        OldLabel->SetPropertyValue_InContainer(EditedPayload, FString(TEXT("user-authored")));
        void* UneditedPayload = OldPayload->ContainerPtrToValuePtr<void>(Unedited);
        ASSERT_THAT(AreEqual(3, OldValue->GetPropertyValue_InContainer(UneditedPayload)));
        ASSERT_THAT(AreEqual(FString(TEXT("initial")), OldLabel->GetPropertyValue_InContainer(UneditedPayload)));
        // Native values can outlive publication of a replacement script struct.
        auto NativeBefore = MakeUnique<FStructOnScope>(OldStruct.Get());
        OldValue->SetPropertyValue_InContainer(NativeBefore->GetStructMemory(), 71);
        OldLabel->SetPropertyValue_InContainer(NativeBefore->GetStructMemory(), FString(TEXT("native-survivor")));
        ASSERT_THAT(IsTrue(Fixture.Write(true)));
        const auto Result = Fixture.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied, Result, *Fixture.Runtime.GetDiagnostic()));
        UASStruct* NewStruct = Fixture.FindStruct();
        UClass* NewClass = Fixture.Runtime.FindScriptClass(TEXT("AStructuralPayloadActor"));
        ASSERT_THAT(IsNotNull(NewStruct)); ASSERT_THAT(IsNotNull(NewClass));
        ASSERT_THAT(IsTrue(NewStruct != OldStruct.Get())); ASSERT_THAT(IsTrue(NewClass != OldClass));
        ASSERT_THAT(IsTrue(OldStruct->GetNewestVersion() == NewStruct));
        ASSERT_THAT(IsTrue(NewStruct->GetStructureSize() > OldSize));
        ASSERT_THAT(AreEqual(OldSize, OldStruct->GetStructureSize()));
        ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(OldStruct.Get(), TEXT("Bonus"))));
        FStructProperty* Payload = FindFProperty<FStructProperty>(NewClass, TEXT("Payload"));
        FIntProperty* Value = FindFProperty<FIntProperty>(NewStruct, TEXT("Value"));
        FStrProperty* Label = FindFProperty<FStrProperty>(NewStruct, TEXT("Label"));
        FIntProperty* Bonus = FindFProperty<FIntProperty>(NewStruct, TEXT("Bonus"));
        ASSERT_THAT(IsNotNull(Payload)); ASSERT_THAT(IsTrue(Payload->Struct == NewStruct));
        ASSERT_THAT(IsNotNull(Value)); ASSERT_THAT(IsNotNull(Label)); ASSERT_THAT(IsNotNull(Bonus));
        AActor* MigratedEdited = EditedHolder.GetOwner();
        AActor* MigratedUnedited = UneditedHolder.GetOwner();
        ASSERT_THAT(IsNotNull(MigratedEdited)); ASSERT_THAT(IsNotNull(MigratedUnedited));
        ASSERT_THAT(IsTrue(MigratedEdited != Edited)); ASSERT_THAT(IsTrue(MigratedUnedited != Unedited));
        ASSERT_THAT(IsTrue(MigratedEdited->GetClass() == NewClass)); ASSERT_THAT(IsTrue(MigratedUnedited->GetClass() == NewClass));
        ASSERT_THAT(IsTrue(MigratedEdited->GetWorld() == &Spawner.GetWorld()));
        ASSERT_THAT(IsTrue(MigratedUnedited->GetWorld() == &Spawner.GetWorld()));
        void* EditedAfter = Payload->ContainerPtrToValuePtr<void>(MigratedEdited);
        void* UneditedAfter = Payload->ContainerPtrToValuePtr<void>(MigratedUnedited);
        TestRunner->AddInfo(FString::Printf(TEXT("Structural struct migration outcome: edited=%d,%s,%d unedited=%d,%s,%d oldSize=%d newSize=%d"),
            Value->GetPropertyValue_InContainer(EditedAfter), *Label->GetPropertyValue_InContainer(EditedAfter), Bonus->GetPropertyValue_InContainer(EditedAfter),
            Value->GetPropertyValue_InContainer(UneditedAfter), *Label->GetPropertyValue_InContainer(UneditedAfter), Bonus->GetPropertyValue_InContainer(UneditedAfter),
            OldSize, NewStruct->GetStructureSize()));
        ASSERT_THAT(AreEqual(42, Value->GetPropertyValue_InContainer(EditedAfter)));
        ASSERT_THAT(AreEqual(FString(TEXT("user-authored")), Label->GetPropertyValue_InContainer(EditedAfter)));
        ASSERT_THAT(AreEqual(7, Bonus->GetPropertyValue_InContainer(EditedAfter)));
        // Raw UE Actor replacement preserves existing serialized values.
        // Updated CDO defaults apply to fresh instances, as the native oracle proves.
        ASSERT_THAT(AreEqual(3, Value->GetPropertyValue_InContainer(UneditedAfter)));
        ASSERT_THAT(AreEqual(FString(TEXT("initial")), Label->GetPropertyValue_InContainer(UneditedAfter)));
        ASSERT_THAT(AreEqual(7, Bonus->GetPropertyValue_InContainer(UneditedAfter)));
        AActor* Fresh = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), NewClass);
        ASSERT_THAT(IsNotNull(Fresh));
        void* FreshPayload = Payload->ContainerPtrToValuePtr<void>(Fresh);
        ASSERT_THAT(AreEqual(5, Value->GetPropertyValue_InContainer(FreshPayload)));
        ASSERT_THAT(AreEqual(FString(TEXT("new-default")), Label->GetPropertyValue_InContainer(FreshPayload)));
        ASSERT_THAT(AreEqual(7, Bonus->GetPropertyValue_InContainer(FreshPayload)));
        UFunction* Read = NewClass->FindFunctionByName(TEXT("Read"));
        ASSERT_THAT(IsNotNull(Read));
        int32 EditedRead = 0, UneditedRead = 0, FreshRead = 0;
        MigratedEdited->ProcessEvent(Read, &EditedRead);
        MigratedUnedited->ProcessEvent(Read, &UneditedRead);
        Fresh->ProcessEvent(Read, &FreshRead);
        ASSERT_THAT(AreEqual(49, EditedRead)); ASSERT_THAT(AreEqual(10, UneditedRead)); ASSERT_THAT(AreEqual(12, FreshRead));
        ASSERT_THAT(AreEqual(71, OldValue->GetPropertyValue_InContainer(NativeBefore->GetStructMemory())));
        ASSERT_THAT(AreEqual(FString(TEXT("native-survivor")), OldLabel->GetPropertyValue_InContainer(NativeBefore->GetStructMemory())));
        NativeBefore.Reset();
        ASSERT_THAT(IsTrue(Sdk == Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(AreEqual(uint32(1), Fixture.Runtime.GetNativeEngineCreateCount()));
        TestRunner->AddInfo(TEXT("Structural struct migration: editedFields=42,user-authored,7 uneditedValues=3,initial,7 freshDefaults=5,new-default,7 calls=49,10,12 nativeOwnerReferences=2 oldNativeValueDestroyed=1 sameRuntime=1"));
    }
};
#endif
