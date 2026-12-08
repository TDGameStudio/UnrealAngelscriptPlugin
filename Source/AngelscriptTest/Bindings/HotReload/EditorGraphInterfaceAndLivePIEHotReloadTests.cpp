#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Components/ActorTestSpawner.h"
#include "Core/AngelscriptEngine.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "HAL/FileManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace EditorGraphInterfaceAndLivePIEHotReload_Private
{
	static bool WriteScriptFile(const FString& Path, const FString& Source)
	{
		return IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)
			&& FFileHelper::SaveStringToFile(Source, *Path);
	}

	static UScriptStruct* FindScriptStruct(const FAngelscriptEngine& Runtime, const TCHAR* StructName)
	{
		UPackage* Pkg = Runtime.GetPackageInstance();
		if (Pkg == nullptr || StructName == nullptr)
		{
			return nullptr;
		}

		if (UScriptStruct* Found = FindObject<UScriptStruct>(Pkg, StructName))
		{
			return Found;
		}

		if (StructName[0] == TEXT('F'))
		{
			return FindObject<UScriptStruct>(Pkg, StructName + 1);
		}

		return nullptr;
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

	static float ReadFloatProp(UObject* Obj, const TCHAR* PropName)
	{
		if (Obj == nullptr)
		{
			return -999999.0f;
		}

		if (const FFloatProperty* Prop = FindFProperty<FFloatProperty>(Obj->GetClass(), FName(PropName)))
		{
			return Prop->GetPropertyValue_InContainer(Obj);
		}
		if (const FDoubleProperty* DProp = FindFProperty<FDoubleProperty>(Obj->GetClass(), FName(PropName)))
		{
			return static_cast<float>(DProp->GetPropertyValue_InContainer(Obj));
		}
		return -999998.0f;
	}

	static FString ReadStringProp(UObject* Obj, const TCHAR* PropName)
	{
		if (Obj == nullptr)
		{
			return FString();
		}

		const FStrProperty* Prop = FindFProperty<FStrProperty>(Obj->GetClass(), FName(PropName));
		return Prop != nullptr ? Prop->GetPropertyValue_InContainer(Obj) : FString();
	}

	static bool WriteStringProp(UObject* Obj, const TCHAR* PropName, const FString& Value)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		const FStrProperty* Prop = FindFProperty<FStrProperty>(Obj->GetClass(), FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}

		Prop->SetPropertyValue_InContainer(Obj, Value);
		return true;
	}

	static bool WriteObjectProp(UObject* Obj, const TCHAR* PropName, UObject* Value)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		const FObjectPropertyBase* Prop = FindFProperty<FObjectPropertyBase>(Obj->GetClass(), FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}

		Prop->SetObjectPropertyValue_InContainer(Obj, Value);
		return true;
	}

	static UObject* ReadObjectProp(UObject* Obj, const TCHAR* PropName)
	{
		if (Obj == nullptr)
		{
			return nullptr;
		}

		const FObjectPropertyBase* Prop = FindFProperty<FObjectPropertyBase>(Obj->GetClass(), FName(PropName));
		return Prop != nullptr ? Prop->GetObjectPropertyValue_InContainer(Obj) : nullptr;
	}

	static bool CallVoidMethod(UObject* Obj, const TCHAR* FuncName)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return false;
		}

		Obj->ProcessEvent(Fn, nullptr);
		return true;
	}

	static bool CallVoidIntMethod(UObject* Obj, const TCHAR* FuncName, int32 Arg)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return false;
		}

		Obj->ProcessEvent(Fn, &Arg);
		return true;
	}

	static float CallFloatMethod(UObject* Obj, const TCHAR* FuncName)
	{
		if (Obj == nullptr)
		{
			return -999999.0f;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return -999998.0f;
		}

		if (Fn->GetReturnProperty() && Fn->GetReturnProperty()->IsA<FDoubleProperty>())
		{
			struct FDoubleParams
			{
				double ReturnValue = -999997.0;
			} Params;
			Obj->ProcessEvent(Fn, &Params);
			return static_cast<float>(Params.ReturnValue);
		}

		struct FParams
		{
			float ReturnValue = -999997.0f;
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
				TEXT("/Temp/ASEditorGraphHr_%s_%s"),
				Suffix,
				*FGuid::NewGuid().ToString(EGuidFormats::Digits));
			UPackage* Pkg = CreatePackage(*PackagePath);
			if (Pkg == nullptr)
			{
				return false;
			}

			Pkg->SetFlags(RF_Transient);
			const FName AssetName(*FPackageName::GetLongPackageAssetName(PackagePath));

			Blueprint = FKismetEditorUtilities::CreateBlueprint(
				ParentClass,
				Pkg,
				AssetName,
				BPTYPE_Normal,
				UBlueprint::StaticClass(),
				UBlueprintGeneratedClass::StaticClass(),
				TEXT("EditorGraphHotReloadTest"));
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
			if (UPackage* Pkg = Blueprint->GetOutermost())
			{
				Pkg->MarkAsGarbage();
			}

			RetainedBlueprint.Reset();
			Blueprint->MarkAsGarbage();
			Blueprint = nullptr;
			CollectGarbage(RF_NoFlags, true);
		}
	};
}

TEST_CLASS_WITH_FLAGS(
	EditorGraphInterfaceAndLivePIEHotReload,
	"Angelscript.UnitTest.HotReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(BlueprintCallingAngelscriptFunctionLibraryAndStructFieldsSurvivesReload)
	{
		using namespace EditorGraphInterfaceAndLivePIEHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-graph-bfl") / Id);
		const FString ScriptPath = SourceRoot / TEXT("DamageMathLib.as");
		const FString StructName = TEXT("FDamageSpec_") + Id;
		const FString LibClassName = TEXT("UDamageMathLib_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
USTRUCT(BlueprintType)
struct __STRUCT__
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Base = 10;
}

UCLASS()
class __LIB__ : UBlueprintFunctionLibrary
{
	UFUNCTION(BlueprintCallable)
	int32 CalcDamage(__STRUCT__ Spec) const
	{
		return Spec.Base;
	}
}
)AS");
		SourceV1.ReplaceInline(TEXT("__STRUCT__"), *StructName);
		SourceV1.ReplaceInline(TEXT("__LIB__"), *LibClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorGraphBfl_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UScriptStruct* SpecStructV1 = FindScriptStruct(Runtime, *StructName);
		UClass* LibClassV1 = Runtime.FindScriptClass(*LibClassName);
		ASSERT_THAT(IsNotNull(SpecStructV1));
		ASSERT_THAT(IsNotNull(LibClassV1));
		UFunction* CalcFnV1 = LibClassV1->FindFunctionByName(TEXT("CalcDamage"));
		ASSERT_THAT(IsNotNull(CalcFnV1));

		// Build a Blueprint graph referencing the AS USTRUCT pin and AS BlueprintFunctionLibrary function
		FScopedTransientBlueprint CallerBp;
		ASSERT_THAT(IsTrue(CallerBp.Create(AActor::StaticClass(), TEXT("BflCaller"))));
		UEdGraph* EventGraph = FBlueprintEditorUtils::FindEventGraph(CallerBp.Blueprint);
		ASSERT_THAT(IsNotNull(EventGraph));

		UK2Node_CustomEvent* EventNode = NewObject<UK2Node_CustomEvent>(EventGraph);
		EventNode->CustomFunctionName = FName(TEXT("OnDamageSpec"));
		EventNode->CreateNewGuid();
		EventNode->PostPlacedNewNode();
		EventNode->AllocateDefaultPins();
		FEdGraphPinType StructPinType;
		StructPinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
		StructPinType.PinSubCategoryObject = SpecStructV1;
		EventNode->CreateUserDefinedPin(FName(TEXT("Spec")), StructPinType, EGPD_Output);
		EventGraph->AddNode(EventNode, false, false);

		UK2Node_CallFunction* CallNode = NewObject<UK2Node_CallFunction>(EventGraph);
		CallNode->SetFromFunction(CalcFnV1);
		CallNode->CreateNewGuid();
		CallNode->PostPlacedNewNode();
		CallNode->AllocateDefaultPins();
		EventGraph->AddNode(CallNode, false, false);

		ASSERT_THAT(IsTrue(CallerBp.Compile()));

		// Compatible reload: update CalcDamage formula
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("return Spec.Base;"), TEXT("return Spec.Base * 2;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(IsTrue(CallerBp.Blueprint->Status != BS_Error));

		// Structural reload: add CritBonus field to USTRUCT and reference it in CalcDamage
		FString SourceV3 = TEXT(R"AS(
USTRUCT(BlueprintType)
struct __STRUCT__
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Base = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CritBonus = 5;
}

UCLASS()
class __LIB__ : UBlueprintFunctionLibrary
{
	UFUNCTION(BlueprintCallable)
	int32 CalcDamage(__STRUCT__ Spec) const
	{
		return Spec.Base * 2 + Spec.CritBonus;
	}
}
)AS");
		SourceV3.ReplaceInline(TEXT("__STRUCT__"), *StructName);
		SourceV3.ReplaceInline(TEXT("__LIB__"), *LibClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV3)));
		TestRunner->AddExpectedError(TEXT("Full Reload is required"), EAutomationExpectedErrorFlags::Contains, 1);
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		ASSERT_THAT(IsTrue(CallerBp.Compile()));
		UScriptStruct* SpecStructV3 = FindScriptStruct(Runtime, *StructName);
		ASSERT_THAT(IsNotNull(SpecStructV3));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(SpecStructV3, TEXT("Base"))));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(SpecStructV3, TEXT("CritBonus"))));

		CallerBp.Cleanup();
	}

	TEST_METHOD(SaveGameDerivedInAngelscriptSurvivesFieldEvolution)
	{
		using namespace EditorGraphInterfaceAndLivePIEHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-savegame") / Id);
		const FString ScriptPath = SourceRoot / TEXT("ProfileSaveGame.as");
		const FString ClassName = TEXT("UProfileSaveGame_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(BlueprintType)
class __CLASS__ : USaveGame
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString PlayerName = "Hero";

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Gold = 100;
}
)AS");
		SourceV1.ReplaceInline(TEXT("__CLASS__"), *ClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorSaveGame_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* SaveClassV1 = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(SaveClassV1));
		ASSERT_THAT(IsTrue(SaveClassV1->IsChildOf(USaveGame::StaticClass())));

		TStrongObjectPtr<USaveGame> SaveV1(NewObject<USaveGame>(GetTransientPackage(), SaveClassV1));
		ASSERT_THAT(IsNotNull(SaveV1.Get()));
		ASSERT_THAT(IsTrue(WriteStringProp(SaveV1.Get(), TEXT("PlayerName"), TEXT("Knight"))));
		ASSERT_THAT(IsTrue(WriteIntProp(SaveV1.Get(), TEXT("Gold"), 950)));

		// Serialize v1 SaveGame into memory buffer before schema evolution
		TArray<uint8> SerializedBytes;
		{
			FMemoryWriter MemWriter(SerializedBytes, true);
			FObjectAndNameAsStringProxyArchive Ar(MemWriter, false);
			SaveV1->Serialize(Ar);
		}
		ASSERT_THAT(IsTrue(SerializedBytes.Num() > 0));

		// Structural reload: evolve SaveGame schema with Chapter and PlayTimeSeconds
		FString SourceV2 = TEXT(R"AS(
UCLASS(BlueprintType)
class __CLASS__ : USaveGame
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString PlayerName = "Hero";

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Gold = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Chapter = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float PlayTimeSeconds = 12.5f;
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

		UClass* SaveClassV2 = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(SaveClassV2));

		// Deserialize v1 bytes into evolved v2 SaveGame instance
		TStrongObjectPtr<USaveGame> SaveV2(NewObject<USaveGame>(GetTransientPackage(), SaveClassV2));
		ASSERT_THAT(IsNotNull(SaveV2.Get()));
		{
			FMemoryReader MemReader(SerializedBytes, true);
			FObjectAndNameAsStringProxyArchive Ar(MemReader, true);
			SaveV2->Serialize(Ar);
		}

		ASSERT_THAT(AreEqual(FString(TEXT("Knight")), ReadStringProp(SaveV2.Get(), TEXT("PlayerName"))));
		ASSERT_THAT(AreEqual(950, ReadIntProp(SaveV2.Get(), TEXT("Gold"))));
		ASSERT_THAT(AreEqual(3, ReadIntProp(SaveV2.Get(), TEXT("Chapter"))));
		ASSERT_THAT(IsNear(12.5f, ReadFloatProp(SaveV2.Get(), TEXT("PlayTimeSeconds")), 0.01f));

		SaveV2.Reset();
		SaveV1.Reset();
	}

	TEST_METHOD(MaterialInstanceDynamicParameterRoundTripSurvivesCompatibleReload)
	{
		using namespace EditorGraphInterfaceAndLivePIEHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-mid") / Id);
		const FString ScriptPath = SourceRoot / TEXT("MidHotReloadActor.as");
		const FString ClassName = TEXT("AMidHotReloadActor_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS()
class __CLASS__ : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent Mesh;

	UPROPERTY()
	UMaterialInterface SourceMaterial;

	UPROPERTY()
	UMaterialInstanceDynamic DynamicMaterial;

	UFUNCTION()
	float ApplyAndReadScalar()
	{
		if (DynamicMaterial == nullptr && Mesh != nullptr && SourceMaterial != nullptr)
		{
			DynamicMaterial = Mesh.CreateDynamicMaterialInstance(0, SourceMaterial);
		}
		if (DynamicMaterial == nullptr)
		{
			return -1.0f;
		}
		DynamicMaterial.SetScalarParameterValue(FName("Intensity"), 0.25f);
		return DynamicMaterial.GetScalarParameterValue(FName("Intensity"));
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
		Req.ScriptPackageName = TEXT("/Script/ASEditorMid_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* ActorClass = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(ActorClass));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		UWorld* World = &Spawner.GetWorld();
		ASSERT_THAT(IsNotNull(World));

		TStrongObjectPtr<UMaterial> BaseMaterial(NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient));
		ASSERT_THAT(IsNotNull(BaseMaterial.Get()));

		AActor* Actor = World->SpawnActor<AActor>(ActorClass);
		ASSERT_THAT(IsNotNull(Actor));
		ASSERT_THAT(IsTrue(WriteObjectProp(Actor, TEXT("SourceMaterial"), BaseMaterial.Get())));

		const float ScalarV1 = CallFloatMethod(Actor, TEXT("ApplyAndReadScalar"));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScalarV1, 0.25f, 0.001f)));
		UObject* MidV1 = ReadObjectProp(Actor, TEXT("DynamicMaterial"));
		ASSERT_THAT(IsNotNull(MidV1));

		// Compatible reload: update scalar value written to existing DynamicMaterial
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("0.25f"), TEXT("0.75f"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		const float ScalarV2 = CallFloatMethod(Actor, TEXT("ApplyAndReadScalar"));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(ScalarV2, 0.75f, 0.001f)));
		ASSERT_THAT(AreEqual(MidV1, ReadObjectProp(Actor, TEXT("DynamicMaterial"))));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(BaseMaterial.Get()), ReadObjectProp(Actor, TEXT("SourceMaterial"))));

		BaseMaterial.Reset();
	}

	TEST_METHOD(LiveActorInstancesWithDynamicDelegatesSurviveCompatibleReload)
	{
		using namespace EditorGraphInterfaceAndLivePIEHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-live-delegates") / Id);
		const FString ScriptPath = SourceRoot / TEXT("LiveDelegateActor.as");
		const FString ClassName = TEXT("ALiveDelegateActor_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLivePulseEvent, int32, Amount);

UCLASS()
class __CLASS__ : AActor
{
	UPROPERTY()
	FOnLivePulseEvent OnPulse;

	UPROPERTY()
	int32 Score = 0;

	UFUNCTION()
	void BindPulse()
	{
		OnPulse.AddDynamic(this, FName("HandlePulse"));
	}

	UFUNCTION()
	void HandlePulse(int32 Amount)
	{
		Score += Amount;
	}

	UFUNCTION()
	void EmitPulse(int32 Amount)
	{
		OnPulse.Broadcast(Amount);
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
		Req.ScriptPackageName = TEXT("/Script/ASEditorLiveDelegate_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* ActorClass = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(ActorClass));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		UWorld* World = &Spawner.GetWorld();
		ASSERT_THAT(IsNotNull(World));

		AActor* ActorA = World->SpawnActor<AActor>(ActorClass);
		AActor* ActorB = World->SpawnActor<AActor>(ActorClass);
		ASSERT_THAT(IsNotNull(ActorA));
		ASSERT_THAT(IsNotNull(ActorB));

		ASSERT_THAT(IsTrue(CallVoidMethod(ActorA, TEXT("BindPulse"))));
		ASSERT_THAT(IsTrue(CallVoidMethod(ActorB, TEXT("BindPulse"))));
		ASSERT_THAT(IsTrue(CallVoidIntMethod(ActorA, TEXT("EmitPulse"), 5)));
		ASSERT_THAT(IsTrue(CallVoidIntMethod(ActorB, TEXT("EmitPulse"), 2)));
		ASSERT_THAT(AreEqual(5, ReadIntProp(ActorA, TEXT("Score"))));
		ASSERT_THAT(AreEqual(2, ReadIntProp(ActorB, TEXT("Score"))));

		// Compatible reload: update HandlePulse body on both live actors
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("Score += Amount;"), TEXT("Score += Amount * 3 + 1;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(AreEqual(5, ReadIntProp(ActorA, TEXT("Score"))));
		ASSERT_THAT(AreEqual(2, ReadIntProp(ActorB, TEXT("Score"))));
		ASSERT_THAT(IsTrue(CallVoidIntMethod(ActorA, TEXT("EmitPulse"), 4)));
		ASSERT_THAT(IsTrue(CallVoidIntMethod(ActorB, TEXT("EmitPulse"), 3)));
		ASSERT_THAT(AreEqual(18, ReadIntProp(ActorA, TEXT("Score"))));
		ASSERT_THAT(AreEqual(12, ReadIntProp(ActorB, TEXT("Score"))));
	}
};
#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
