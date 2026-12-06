#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"

namespace EditorAssetDataHotReload_Private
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

	static int32 ReadIntProp(const UStruct* StructType, const void* Container, const TCHAR* PropName)
	{
		if (StructType == nullptr || Container == nullptr)
		{
			return MIN_int32;
		}

		const FIntProperty* Prop = FindFProperty<FIntProperty>(StructType, FName(PropName));
		return Prop != nullptr ? Prop->GetPropertyValue_InContainer(Container) : (MIN_int32 + 1);
	}

	static bool WriteIntProp(const UStruct* StructType, void* Container, const TCHAR* PropName, int32 Value)
	{
		if (StructType == nullptr || Container == nullptr)
		{
			return false;
		}

		const FIntProperty* Prop = FindFProperty<FIntProperty>(StructType, FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}

		Prop->SetPropertyValue_InContainer(Container, Value);
		return true;
	}

	static float ReadFloatProp(const UStruct* StructType, const void* Container, const TCHAR* PropName)
	{
		if (StructType == nullptr || Container == nullptr)
		{
			return -999999.0f;
		}

		if (const FFloatProperty* Prop = FindFProperty<FFloatProperty>(StructType, FName(PropName)))
		{
			return Prop->GetPropertyValue_InContainer(Container);
		}
		if (const FDoubleProperty* DProp = FindFProperty<FDoubleProperty>(StructType, FName(PropName)))
		{
			return static_cast<float>(DProp->GetPropertyValue_InContainer(Container));
		}
		return -999998.0f;
	}

	static bool WriteFloatProp(const UStruct* StructType, void* Container, const TCHAR* PropName, float Value)
	{
		if (StructType == nullptr || Container == nullptr)
		{
			return false;
		}

		if (const FFloatProperty* Prop = FindFProperty<FFloatProperty>(StructType, FName(PropName)))
		{
			Prop->SetPropertyValue_InContainer(Container, Value);
			return true;
		}
		if (const FDoubleProperty* DProp = FindFProperty<FDoubleProperty>(StructType, FName(PropName)))
		{
			DProp->SetPropertyValue_InContainer(Container, static_cast<double>(Value));
			return true;
		}
		return false;
	}

	static FString ReadStringProp(const UStruct* StructType, const void* Container, const TCHAR* PropName)
	{
		if (StructType == nullptr || Container == nullptr)
		{
			return FString();
		}

		const FStrProperty* Prop = FindFProperty<FStrProperty>(StructType, FName(PropName));
		return Prop != nullptr ? Prop->GetPropertyValue_InContainer(Container) : FString();
	}

	static bool WriteStringProp(const UStruct* StructType, void* Container, const TCHAR* PropName, const FString& Value)
	{
		if (StructType == nullptr || Container == nullptr)
		{
			return false;
		}

		const FStrProperty* Prop = FindFProperty<FStrProperty>(StructType, FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}

		Prop->SetPropertyValue_InContainer(Container, Value);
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
}

TEST_CLASS_WITH_FLAGS(
	EditorAssetDataHotReload,
	"Angelscript.UnitTest.HotReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(DataAssetCompatibleAndStructuralReloadWithPackageRoundTrip)
	{
		using namespace EditorAssetDataHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString BaseDir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-data-asset") / Id);
		const FString SourceRoot = BaseDir / TEXT("Scripts");
		const FString MountDir = BaseDir / TEXT("Content");
		const FString MountRoot = FString::Printf(TEXT("/ASEditorDataAsset_%s/"), *Id);
		const FString ScriptPath = SourceRoot / TEXT("EnemyConfigAsset.as");
		const FString ClassName = TEXT("UEnemyConfigAsset_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*MountDir, true)));
		FPackageName::RegisterMountPoint(MountRoot, MountDir);

		ON_SCOPE_EXIT
		{
			FPackageName::UnRegisterMountPoint(MountRoot, MountDir);
			IFileManager::Get().DeleteDirectory(*BaseDir, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(BlueprintType)
class __CLASS__ : UDataAsset
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxHp = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Speed = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Title = "Base";

	UFUNCTION(BlueprintCallable)
	int32 CalcRating() const
	{
		return MaxHp;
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
		Req.ScriptPackageName = TEXT("/Script/ASEditorDataAsset_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* AssetClassV1 = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(AssetClassV1));
		ASSERT_THAT(IsTrue(AssetClassV1->IsChildOf(UDataAsset::StaticClass())));

		const FString PackageName = MountRoot + TEXT("DA_EnemyConfig");
		const FString AssetFilePath = MountDir / TEXT("DA_EnemyConfig.uasset");
		UPackage* AssetPackage = CreatePackage(*PackageName);
		ASSERT_THAT(IsNotNull(AssetPackage));

		TStrongObjectPtr<UDataAsset> Asset(NewObject<UDataAsset>(AssetPackage, AssetClassV1, TEXT("DA_EnemyConfig"), RF_Public | RF_Standalone));
		ASSERT_THAT(IsNotNull(Asset.Get()));
		ASSERT_THAT(IsTrue(WriteIntProp(Asset->GetClass(), Asset.Get(), TEXT("MaxHp"), 250)));
		ASSERT_THAT(IsTrue(WriteFloatProp(Asset->GetClass(), Asset.Get(), TEXT("Speed"), 3.25f)));
		ASSERT_THAT(IsTrue(WriteStringProp(Asset->GetClass(), Asset.Get(), TEXT("Title"), TEXT("Boss"))));
		ASSERT_THAT(AreEqual(250, CallIntMethod(Asset.Get(), TEXT("CalcRating"))));

		// Compatible reload: update method body and default values; non-default values must survive
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("int32 MaxHp = 100;"), TEXT("int32 MaxHp = 150;"));
		SourceV2.ReplaceInline(TEXT("return MaxHp;"), TEXT("return MaxHp + 50;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(AreEqual(250, ReadIntProp(Asset->GetClass(), Asset.Get(), TEXT("MaxHp"))));
		ASSERT_THAT(IsNear(3.25f, ReadFloatProp(Asset->GetClass(), Asset.Get(), TEXT("Speed")), 0.01f));
		ASSERT_THAT(AreEqual(FString(TEXT("Boss")), ReadStringProp(Asset->GetClass(), Asset.Get(), TEXT("Title"))));
		ASSERT_THAT(AreEqual(300, CallIntMethod(Asset.Get(), TEXT("CalcRating"))));

		// Structural reload: add Armor, remove Speed, keep MaxHp & Title
		FString SourceV3 = TEXT(R"AS(
UCLASS(BlueprintType)
class __CLASS__ : UDataAsset
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxHp = 150;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Armor = 40;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Title = "Base";

	UFUNCTION(BlueprintCallable)
	int32 CalcRating() const
	{
		return MaxHp + Armor;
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

		UDataAsset* MigratedAsset = FindObject<UDataAsset>(AssetPackage, TEXT("DA_EnemyConfig"));
		ASSERT_THAT(IsNotNull(MigratedAsset));
		Asset.Reset(MigratedAsset);
		ASSERT_THAT(AreEqual(250, ReadIntProp(Asset->GetClass(), Asset.Get(), TEXT("MaxHp"))));
		ASSERT_THAT(AreEqual(40, ReadIntProp(Asset->GetClass(), Asset.Get(), TEXT("Armor"))));
		ASSERT_THAT(AreEqual(FString(TEXT("Boss")), ReadStringProp(Asset->GetClass(), Asset.Get(), TEXT("Title"))));
		ASSERT_THAT(IsNull(FindFProperty<FProperty>(Asset->GetClass(), TEXT("Speed"))));
		ASSERT_THAT(AreEqual(290, CallIntMethod(Asset.Get(), TEXT("CalcRating"))));

		// SavePackage / LoadPackage round-trip in temp mount directory
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		ASSERT_THAT(IsTrue(UPackage::SavePackage(AssetPackage, Asset.Get(), *AssetFilePath, SaveArgs)));
		ASSERT_THAT(IsTrue(IFileManager::Get().FileExists(*AssetFilePath)));

		// Clear in-memory package so LoadPackage reads back from disk
		Asset->ClearFlags(RF_Standalone | RF_Public);
		Asset->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		Asset->MarkAsGarbage();
		Asset.Reset();
		AssetPackage->MarkAsGarbage();
		CollectGarbage(RF_NoFlags, true);

		UPackage* LoadedPackage = LoadPackage(nullptr, *PackageName, LOAD_None);
		ASSERT_THAT(IsNotNull(LoadedPackage));
		UDataAsset* LoadedAsset = FindObject<UDataAsset>(LoadedPackage, TEXT("DA_EnemyConfig"));
		ASSERT_THAT(IsNotNull(LoadedAsset));
		ASSERT_THAT(AreEqual(250, ReadIntProp(LoadedAsset->GetClass(), LoadedAsset, TEXT("MaxHp"))));
		ASSERT_THAT(AreEqual(40, ReadIntProp(LoadedAsset->GetClass(), LoadedAsset, TEXT("Armor"))));
		ASSERT_THAT(AreEqual(FString(TEXT("Boss")), ReadStringProp(LoadedAsset->GetClass(), LoadedAsset, TEXT("Title"))));
		ASSERT_THAT(AreEqual(290, CallIntMethod(LoadedAsset, TEXT("CalcRating"))));

		LoadedAsset->ClearFlags(RF_Standalone | RF_Public);
		LoadedAsset->MarkAsGarbage();
		LoadedPackage->MarkAsGarbage();
	}

	TEST_METHOD(DataTableWithAngelscriptRowStructStructuralReload)
	{
		using namespace EditorAssetDataHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-datatable") / Id);
		const FString ScriptPath = SourceRoot / TEXT("ItemRowStruct.as");
		const FString StructName = TEXT("FItemRow_") + Id;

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
	int32 ItemId = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName = "Unknown";
}
)AS");
		SourceV1.ReplaceInline(TEXT("__STRUCT__"), *StructName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorDataTable_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UScriptStruct* RowStructV1 = FindScriptStruct(Runtime, *StructName);
		ASSERT_THAT(IsNotNull(RowStructV1));

		TStrongObjectPtr<UDataTable> Table(NewObject<UDataTable>(GetTransientPackage(), NAME_None, RF_Transient));
		ASSERT_THAT(IsNotNull(Table.Get()));
		Table->RowStruct = RowStructV1;

		{
			FStructOnScope Row1(RowStructV1);
			ASSERT_THAT(IsTrue(WriteIntProp(RowStructV1, Row1.GetStructMemory(), TEXT("ItemId"), 101)));
			ASSERT_THAT(IsTrue(WriteStringProp(RowStructV1, Row1.GetStructMemory(), TEXT("DisplayName"), TEXT("IronSword"))));
			Table->AddRow(FName(TEXT("Sword")), *reinterpret_cast<const FTableRowBase*>(Row1.GetStructMemory()));

			FStructOnScope Row2(RowStructV1);
			ASSERT_THAT(IsTrue(WriteIntProp(RowStructV1, Row2.GetStructMemory(), TEXT("ItemId"), 202)));
			ASSERT_THAT(IsTrue(WriteStringProp(RowStructV1, Row2.GetStructMemory(), TEXT("DisplayName"), TEXT("OakShield"))));
			Table->AddRow(FName(TEXT("Shield")), *reinterpret_cast<const FTableRowBase*>(Row2.GetStructMemory()));
		}

		ASSERT_THAT(AreEqual(2, Table->GetRowNames().Num()));
		const uint8* SwordRowV1 = Table->FindRowUnchecked(FName(TEXT("Sword")));
		ASSERT_THAT(IsNotNull(SwordRowV1));
		ASSERT_THAT(AreEqual(101, ReadIntProp(Table->GetRowStruct(), SwordRowV1, TEXT("ItemId"))));

		// Structural reload: add Tier and Weight fields to the AS row struct
		FString SourceV2 = TEXT(R"AS(
USTRUCT(BlueprintType)
struct __STRUCT__
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ItemId = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName = "Unknown";

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Tier = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Weight = 2.5f;
}
)AS");
		SourceV2.ReplaceInline(TEXT("__STRUCT__"), *StructName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		TestRunner->AddExpectedError(TEXT("Full Reload is required"), EAutomationExpectedErrorFlags::Contains, 1);
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		UScriptStruct* RowStructV2 = FindScriptStruct(Runtime, *StructName);
		ASSERT_THAT(IsNotNull(RowStructV2));
		ASSERT_THAT(AreEqual(static_cast<const UScriptStruct*>(RowStructV2), Table->GetRowStruct()));
		ASSERT_THAT(AreEqual(2, Table->GetRowNames().Num()));

		const uint8* SwordRowV2 = Table->FindRowUnchecked(FName(TEXT("Sword")));
		const uint8* ShieldRowV2 = Table->FindRowUnchecked(FName(TEXT("Shield")));
		ASSERT_THAT(IsNotNull(SwordRowV2));
		ASSERT_THAT(IsNotNull(ShieldRowV2));

		ASSERT_THAT(AreEqual(101, ReadIntProp(RowStructV2, SwordRowV2, TEXT("ItemId"))));
		ASSERT_THAT(AreEqual(FString(TEXT("IronSword")), ReadStringProp(RowStructV2, SwordRowV2, TEXT("DisplayName"))));
		ASSERT_THAT(AreEqual(5, ReadIntProp(RowStructV2, SwordRowV2, TEXT("Tier"))));
		ASSERT_THAT(IsNear(2.5f, ReadFloatProp(RowStructV2, SwordRowV2, TEXT("Weight")), 0.01f));

		ASSERT_THAT(AreEqual(202, ReadIntProp(RowStructV2, ShieldRowV2, TEXT("ItemId"))));
		ASSERT_THAT(AreEqual(FString(TEXT("OakShield")), ReadStringProp(RowStructV2, ShieldRowV2, TEXT("DisplayName"))));
		ASSERT_THAT(AreEqual(5, ReadIntProp(RowStructV2, ShieldRowV2, TEXT("Tier"))));

		Table.Reset();
	}

	TEST_METHOD(SoftClassAndSoftObjectPtrReloadAndRemoval)
	{
		using namespace EditorAssetDataHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-softptr") / Id);
		const FString KeepPath = SourceRoot / TEXT("SoftKeep.as");
		const FString TargetPath = SourceRoot / TEXT("SoftTarget.as");
		const FString KeepClassName = TEXT("USoftKeep_") + Id;
		const FString TargetClassName = TEXT("USoftTarget_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		const FString KeepSource = FString::Printf(
			TEXT("UCLASS()\nclass %s : UObject\n{\n\tUFUNCTION() int32 Ping() const { return 1; }\n}\n"),
			*KeepClassName);
		FString TargetV1 = TEXT(R"AS(
UCLASS(BlueprintType)
class __CLASS__ : UObject
{
	UPROPERTY(EditAnywhere)
	int32 Tag = 10;

	UFUNCTION()
	int32 GetCode() const
	{
		return Tag;
	}
}
)AS");
		TargetV1.ReplaceInline(TEXT("__CLASS__"), *TargetClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(KeepPath, KeepSource)));
		ASSERT_THAT(IsTrue(WriteScriptFile(TargetPath, TargetV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorSoftPtr_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* TargetClassV1 = Runtime.FindScriptClass(*TargetClassName);
		ASSERT_THAT(IsNotNull(TargetClassV1));

		const FSoftObjectPath TargetClassPath(TargetClassV1);
		TSoftClassPtr<UObject> SoftClassPtr(TargetClassPath);
		ASSERT_THAT(AreEqual(TargetClassV1, SoftClassPtr.LoadSynchronous()));

		TStrongObjectPtr<UObject> LiveTarget(NewObject<UObject>(GetTransientPackage(), TargetClassV1, FName(*(TEXT("SoftObj_") + Id))));
		TSoftObjectPtr<UObject> SoftObjPtr(LiveTarget.Get());
		ASSERT_THAT(AreEqual(LiveTarget.Get(), SoftObjPtr.LoadSynchronous()));

		// Compatible reload: soft pointers continue resolving and updated code runs
		FString TargetV2 = TargetV1;
		TargetV2.ReplaceInline(TEXT("return Tag;"), TEXT("return Tag + 5;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(TargetPath, TargetV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		UClass* ResolvedV2 = SoftClassPtr.LoadSynchronous();
		ASSERT_THAT(IsNotNull(ResolvedV2));
		ASSERT_THAT(AreEqual(15, CallIntMethod(ResolvedV2->GetDefaultObject(), TEXT("GetCode"))));
		ASSERT_THAT(IsNotNull(SoftObjPtr.LoadSynchronous()));

		// Structural reload: add a field, re-resolve TSoftClassPtr by path
		FString TargetV3 = TEXT(R"AS(
UCLASS(BlueprintType)
class __CLASS__ : UObject
{
	UPROPERTY(EditAnywhere)
	int32 Tag = 10;

	UPROPERTY(EditAnywhere)
	int32 Extra = 22;

	UFUNCTION()
	int32 GetCode() const
	{
		return Tag + Extra;
	}
}
)AS");
		TargetV3.ReplaceInline(TEXT("__CLASS__"), *TargetClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(TargetPath, TargetV3)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		TSoftClassPtr<UObject> SoftClassAfterStructural(TargetClassPath);
		UClass* ResolvedV3 = SoftClassAfterStructural.LoadSynchronous();
		ASSERT_THAT(IsNotNull(ResolvedV3));
		ASSERT_THAT(AreEqual(32, CallIntMethod(ResolvedV3->GetDefaultObject(), TEXT("GetCode"))));

		// Delete script file and reload: soft class pointer must fail gracefully with nullptr
		LiveTarget.Reset();
		ASSERT_THAT(IsTrue(IFileManager::Get().Delete(*TargetPath, false, true, true)));
		EAngelscriptSourceReloadResult RemoveRes = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		if (RemoveRes == EAngelscriptSourceReloadResult::RequiresStructuralReload)
		{
			RemoveRes = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
		}
		ASSERT_THAT(AreEqual(int32(EAngelscriptSourceReloadResult::Applied), int32(RemoveRes)));
		CollectGarbage(RF_NoFlags, true);

		TSoftClassPtr<UObject> SoftClassAfterDelete(TargetClassPath);
		ASSERT_THAT(IsNull(SoftClassAfterDelete.LoadSynchronous()));
	}
};
#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
