#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Components/ActorComponent.h"
#include "Components/ActorTestSpawner.h"
#include "Components/SceneComponent.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace EditorBlueprintHierarchyAndSCSHotReload_Private
{
	static bool WriteScriptFile(const FString& Path, const FString& Source)
	{
		return IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)
			&& FFileHelper::SaveStringToFile(Source, *Path);
	}

	static int32 ReadIntProp(UObject* Obj, const TCHAR* PropName)
	{
		if (Obj == nullptr)
		{
			return MIN_int32;
		}

		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(PropName));
		return Prop != nullptr ? Prop->GetPropertyValue_InContainer(Obj) : (MIN_int32 + 1);
	}

	static bool WriteIntProp(UObject* Obj, const TCHAR* PropName, int32 Value)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}

		Prop->SetPropertyValue_InContainer(Obj, Value);
		return true;
	}

	static int32 CallIntMethod(UObject* Obj, const TCHAR* FuncName)
	{
		if (Obj == nullptr)
		{
			return MIN_int32;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return MIN_int32 + 1;
		}

		struct FParams
		{
			int32 ReturnValue = MIN_int32 + 2;
		} Params;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}

	struct FScopedTransientBlueprint
	{
		UBlueprint* Blueprint = nullptr;
		TStrongObjectPtr<UBlueprint> RetainedBlueprint;

		~FScopedTransientBlueprint()
		{
			Cleanup();
		}

		bool Create(UClass* ParentClass, const TCHAR* Suffix)
		{
			if (ParentClass == nullptr)
			{
				return false;
			}

			const FString PackagePath = FString::Printf(
				TEXT("/Temp/ASEditorBpHierarchy_%s_%s"),
				Suffix,
				*FGuid::NewGuid().ToString(EGuidFormats::Digits));
			UPackage* BlueprintPackage = CreatePackage(*PackagePath);
			if (BlueprintPackage == nullptr)
			{
				return false;
			}

			BlueprintPackage->SetFlags(RF_Transient);
			const FName BlueprintName(*FPackageName::GetLongPackageAssetName(PackagePath));

			Blueprint = FKismetEditorUtilities::CreateBlueprint(
				ParentClass,
				BlueprintPackage,
				BlueprintName,
				BPTYPE_Normal,
				UBlueprint::StaticClass(),
				UBlueprintGeneratedClass::StaticClass(),
				TEXT("EditorBlueprintHierarchyTest"));
			RetainedBlueprint.Reset(Blueprint);
			return Blueprint != nullptr;
		}

		bool Compile()
		{
			if (Blueprint == nullptr)
			{
				return false;
			}

			FKismetEditorUtilities::CompileBlueprint(Blueprint);
			return Blueprint->Status != BS_Error && Blueprint->GeneratedClass != nullptr;
		}

		bool CreateAndCompile(UClass* ParentClass, const TCHAR* Suffix)
		{
			return Create(ParentClass, Suffix) && Compile();
		}

		UClass* GetGeneratedClass() const
		{
			return Blueprint != nullptr ? Blueprint->GeneratedClass.Get() : nullptr;
		}

		void Cleanup()
		{
			if (Blueprint == nullptr)
			{
				return;
			}

			if (UClass* BpClass = Blueprint->GeneratedClass)
			{
				BpClass->MarkAsGarbage();
			}
			if (UPackage* BpPackage = Blueprint->GetOutermost())
			{
				BpPackage->MarkAsGarbage();
			}

			RetainedBlueprint.Reset();
			Blueprint->MarkAsGarbage();
			Blueprint = nullptr;
			CollectGarbage(RF_NoFlags, true);
		}
	};
}

TEST_CLASS_WITH_FLAGS(
	EditorBlueprintHierarchyAndSCSHotReload,
	"Angelscript.UnitTest.HotReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(MultiLevelBlueprintInheritanceSurvivesCompatibleAndStructuralReload)
	{
		using namespace EditorBlueprintHierarchyAndSCSHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-bp-multilevel") / Id);
		const FString ScriptPath = SourceRoot / TEXT("MultiLevelBase.as");
		const FString ClassName = TEXT("AMultiLevelBase_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BasePower = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 1;

	UFUNCTION(BlueprintEvent)
	int32 EvaluateScore() const
	{
		return BasePower + Level;
	}
}
)AS");
		SourceV1.ReplaceInline(TEXT("__CLASS__"), *ClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorMultiLevel_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* BaseClass = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(BaseClass));

		// AS -> ParentBP -> ChildBP
		FScopedTransientBlueprint ParentBp;
		ASSERT_THAT(IsTrue(ParentBp.CreateAndCompile(BaseClass, TEXT("Parent"))));
		ASSERT_THAT(IsTrue(WriteIntProp(ParentBp.GetGeneratedClass()->GetDefaultObject(), TEXT("BasePower"), 50)));
		ASSERT_THAT(IsTrue(ParentBp.Compile()));

		FScopedTransientBlueprint ChildBp;
		ASSERT_THAT(IsTrue(ChildBp.CreateAndCompile(ParentBp.GetGeneratedClass(), TEXT("Child"))));
		ASSERT_THAT(IsTrue(WriteIntProp(ChildBp.GetGeneratedClass()->GetDefaultObject(), TEXT("Level"), 7)));
		ASSERT_THAT(IsTrue(ChildBp.Compile()));

		ASSERT_THAT(AreEqual(50, ReadIntProp(ParentBp.GetGeneratedClass()->GetDefaultObject(), TEXT("BasePower"))));
		ASSERT_THAT(AreEqual(50, ReadIntProp(ChildBp.GetGeneratedClass()->GetDefaultObject(), TEXT("BasePower"))));
		ASSERT_THAT(AreEqual(7, ReadIntProp(ChildBp.GetGeneratedClass()->GetDefaultObject(), TEXT("Level"))));
		ASSERT_THAT(AreEqual(57, CallIntMethod(ChildBp.GetGeneratedClass()->GetDefaultObject(), TEXT("EvaluateScore"))));

		// Compatible reload: modify BlueprintEvent body and base default
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("int32 BasePower = 10;"), TEXT("int32 BasePower = 15;"));
		SourceV2.ReplaceInline(TEXT("return BasePower + Level;"), TEXT("return BasePower * 2 + Level;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(IsTrue(ParentBp.Blueprint->Status != BS_Error));
		ASSERT_THAT(IsTrue(ChildBp.Blueprint->Status != BS_Error));
		ASSERT_THAT(AreEqual(50, ReadIntProp(ParentBp.GetGeneratedClass()->GetDefaultObject(), TEXT("BasePower"))));
		ASSERT_THAT(AreEqual(50, ReadIntProp(ChildBp.GetGeneratedClass()->GetDefaultObject(), TEXT("BasePower"))));
		ASSERT_THAT(AreEqual(7, ReadIntProp(ChildBp.GetGeneratedClass()->GetDefaultObject(), TEXT("Level"))));
		ASSERT_THAT(AreEqual(107, CallIntMethod(ChildBp.GetGeneratedClass()->GetDefaultObject(), TEXT("EvaluateScore"))));

		// Structural reload: add Bonus property to AS base class
		FString SourceV3 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BasePower = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Bonus = 25;

	UFUNCTION(BlueprintEvent)
	int32 EvaluateScore() const
	{
		return BasePower + Level + Bonus;
	}
}
)AS");
		SourceV3.ReplaceInline(TEXT("__CLASS__"), *ClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV3)));
		TestRunner->AddExpectedError(TEXT("Full Reload is required"), EAutomationExpectedErrorFlags::Contains, 1);
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		ASSERT_THAT(IsTrue(ParentBp.Blueprint->Status != BS_Error));
		ASSERT_THAT(IsTrue(ChildBp.Blueprint->Status != BS_Error));
		UObject* ChildCdoV3 = ChildBp.GetGeneratedClass()->GetDefaultObject();
		ASSERT_THAT(AreEqual(50, ReadIntProp(ChildCdoV3, TEXT("BasePower"))));
		ASSERT_THAT(AreEqual(7, ReadIntProp(ChildCdoV3, TEXT("Level"))));
		ASSERT_THAT(AreEqual(25, ReadIntProp(ChildCdoV3, TEXT("Bonus"))));
		ASSERT_THAT(AreEqual(82, CallIntMethod(ChildCdoV3, TEXT("EvaluateScore"))));

		ChildBp.Cleanup();
		ParentBp.Cleanup();
	}

	TEST_METHOD(BlueprintSimpleConstructionScriptWithAngelscriptComponentsSurvivesReload)
	{
		using namespace EditorBlueprintHierarchyAndSCSHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-bp-scs") / Id);
		const FString ScriptPath = SourceRoot / TEXT("ScsComponents.as");
		const FString SceneCompName = TEXT("UAsScsSceneComp_") + Id;
		const FString ActorCompName = TEXT("UAsScsActorComp_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class __SCENE__ : USceneComponent
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TagId = 11;
}

UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class __ACTORCOMP__ : UActorComponent
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TickWeight = 3;
}
)AS");
		SourceV1.ReplaceInline(TEXT("__SCENE__"), *SceneCompName);
		SourceV1.ReplaceInline(TEXT("__ACTORCOMP__"), *ActorCompName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorScs_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* SceneCompClassV1 = Runtime.FindScriptClass(*SceneCompName);
		UClass* ActorCompClassV1 = Runtime.FindScriptClass(*ActorCompName);
		ASSERT_THAT(IsNotNull(SceneCompClassV1));
		ASSERT_THAT(IsNotNull(ActorCompClassV1));

		FScopedTransientBlueprint HostBp;
		ASSERT_THAT(IsTrue(HostBp.Create(AActor::StaticClass(), TEXT("ScsHost"))));
		USimpleConstructionScript* Scs = HostBp.Blueprint->SimpleConstructionScript;
		ASSERT_THAT(IsNotNull(Scs));

		USCS_Node* SceneNode = Scs->CreateNode(SceneCompClassV1, TEXT("AsSceneRoot"));
		ASSERT_THAT(IsNotNull(SceneNode));
		ASSERT_THAT(IsNotNull(SceneNode->ComponentTemplate));
		ASSERT_THAT(IsTrue(WriteIntProp(SceneNode->ComponentTemplate, TEXT("TagId"), 88)));
		Scs->AddNode(SceneNode);

		USCS_Node* LogicNode = Scs->CreateNode(ActorCompClassV1, TEXT("AsLogicComp"));
		ASSERT_THAT(IsNotNull(LogicNode));
		ASSERT_THAT(IsNotNull(LogicNode->ComponentTemplate));
		ASSERT_THAT(IsTrue(WriteIntProp(LogicNode->ComponentTemplate, TEXT("TickWeight"), 9)));
		Scs->AddNode(LogicNode);

		ASSERT_THAT(IsTrue(HostBp.Compile()));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		UWorld* World = &Spawner.GetWorld();
		ASSERT_THAT(IsNotNull(World));

		AActor* SpawnedV1 = World->SpawnActor<AActor>(HostBp.GetGeneratedClass());
		ASSERT_THAT(IsNotNull(SpawnedV1));
		UActorComponent* FoundSceneV1 = SpawnedV1->FindComponentByClass(SceneCompClassV1);
		UActorComponent* FoundLogicV1 = SpawnedV1->FindComponentByClass(ActorCompClassV1);
		ASSERT_THAT(IsNotNull(FoundSceneV1));
		ASSERT_THAT(IsNotNull(FoundLogicV1));
		ASSERT_THAT(AreEqual(88, ReadIntProp(FoundSceneV1, TEXT("TagId"))));
		ASSERT_THAT(AreEqual(9, ReadIntProp(FoundLogicV1, TEXT("TickWeight"))));

		// Structural reload: add properties to both AS component classes
		FString SourceV2 = TEXT(R"AS(
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class __SCENE__ : USceneComponent
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TagId = 11;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraRank = 42;
}

UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class __ACTORCOMP__ : UActorComponent
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TickWeight = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Priority = 5;
}
)AS");
		SourceV2.ReplaceInline(TEXT("__SCENE__"), *SceneCompName);
		SourceV2.ReplaceInline(TEXT("__ACTORCOMP__"), *ActorCompName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		ASSERT_THAT(IsTrue(HostBp.Blueprint->Status != BS_Error));
		UClass* SceneCompClassV2 = Runtime.FindScriptClass(*SceneCompName);
		UClass* ActorCompClassV2 = Runtime.FindScriptClass(*ActorCompName);
		ASSERT_THAT(IsNotNull(SceneCompClassV2));
		ASSERT_THAT(IsNotNull(ActorCompClassV2));

		AActor* SpawnedV2 = World->SpawnActor<AActor>(HostBp.GetGeneratedClass());
		ASSERT_THAT(IsNotNull(SpawnedV2));
		UActorComponent* FoundSceneV2 = SpawnedV2->FindComponentByClass(SceneCompClassV2);
		UActorComponent* FoundLogicV2 = SpawnedV2->FindComponentByClass(ActorCompClassV2);
		ASSERT_THAT(IsNotNull(FoundSceneV2));
		ASSERT_THAT(IsNotNull(FoundLogicV2));
		ASSERT_THAT(AreEqual(88, ReadIntProp(FoundSceneV2, TEXT("TagId"))));
		ASSERT_THAT(AreEqual(42, ReadIntProp(FoundSceneV2, TEXT("ExtraRank"))));
		ASSERT_THAT(AreEqual(9, ReadIntProp(FoundLogicV2, TEXT("TickWeight"))));
		ASSERT_THAT(AreEqual(5, ReadIntProp(FoundLogicV2, TEXT("Priority"))));

		HostBp.Cleanup();
	}

	TEST_METHOD(PlacedBlueprintActorInstanceOverridesSurviveBaseClassStructuralReload)
	{
		using namespace EditorBlueprintHierarchyAndSCSHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-placed-instance") / Id);
		const FString ScriptPath = SourceRoot / TEXT("PlacedOverrideBase.as");
		const FString ClassName = TEXT("APlacedOverrideBase_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Health = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Mana = 50;
}
)AS");
		SourceV1.ReplaceInline(TEXT("__CLASS__"), *ClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorPlacedInst_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* BaseClass = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(BaseClass));

		FScopedTransientBlueprint ActorBp;
		ASSERT_THAT(IsTrue(ActorBp.CreateAndCompile(BaseClass, TEXT("PlacedActor"))));
		ASSERT_THAT(IsTrue(WriteIntProp(ActorBp.GetGeneratedClass()->GetDefaultObject(), TEXT("Health"), 200)));
		ASSERT_THAT(IsTrue(ActorBp.Compile()));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		UWorld* World = &Spawner.GetWorld();
		ASSERT_THAT(IsNotNull(World));

		AActor* PlacedActor = World->SpawnActor<AActor>(ActorBp.GetGeneratedClass());
		ASSERT_THAT(IsNotNull(PlacedActor));
		const FName PlacedName = PlacedActor->GetFName();
		UObject* PlacedOuter = PlacedActor->GetOuter();
		ASSERT_THAT(IsTrue(WriteIntProp(PlacedActor, TEXT("Health"), 777)));
		ASSERT_THAT(AreEqual(777, ReadIntProp(PlacedActor, TEXT("Health"))));
		ASSERT_THAT(AreEqual(50, ReadIntProp(PlacedActor, TEXT("Mana"))));

		// Structural reload: update Mana default and add Stamina
		FString SourceV2 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Health = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Mana = 80;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Stamina = 33;
}
)AS");
		SourceV2.ReplaceInline(TEXT("__CLASS__"), *ClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		TestRunner->AddExpectedError(TEXT("Full Reload is required"), EAutomationExpectedErrorFlags::Contains, 1);
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		ASSERT_THAT(IsTrue(ActorBp.Blueprint->Status != BS_Error));
		UClass* BaseClassV2 = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(BaseClassV2));
		ASSERT_THAT(AreEqual(80, ReadIntProp(BaseClassV2->GetDefaultObject(), TEXT("Mana"))));
		UObject* CdoV2 = ActorBp.GetGeneratedClass()->GetDefaultObject();
		ASSERT_THAT(AreEqual(200, ReadIntProp(CdoV2, TEXT("Health"))));
		ASSERT_THAT(AreEqual(33, ReadIntProp(CdoV2, TEXT("Stamina"))));

		AActor* ReinstancedActor = FindObject<AActor>(PlacedOuter, *PlacedName.ToString());
		ASSERT_THAT(IsNotNull(ReinstancedActor));
		ASSERT_THAT(AreEqual(777, ReadIntProp(ReinstancedActor, TEXT("Health"))));
		ASSERT_THAT(AreEqual(33, ReadIntProp(ReinstancedActor, TEXT("Stamina"))));

		ActorBp.Cleanup();
	}
};
#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
