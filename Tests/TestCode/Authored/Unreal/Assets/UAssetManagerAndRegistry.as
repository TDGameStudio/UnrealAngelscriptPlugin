/**
 * @summary Verify UAssetManagerMixinLibrary methods and UAssetRegistryHelpers asset data creation and metadata queries.
 * @topic Unreal, Assets, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin asset-manager-mixin-queries
 * @summary Verify UAssetManagerMixinLibrary primary asset lookups, id lists, callback registration, and null-safe handling.
 */
UCLASS()
class UAssetManagerScanListener : UObject
{
	UPROPERTY()
	int32 ScanCallbacks = 0;

	UFUNCTION()
	void OnInitialScanReady()
	{
		ScanCallbacks++;
	}
}

int VerifyGroup()
{
	UAssetManager Manager = Cast<UAssetManager>(
		NewObject(GetTransientPackage(), UAssetManager::StaticClass(), NAME_None, true));
	if (Manager == nullptr)
	{
		return 1;
	}

	FPrimaryAssetId MissingId("NonExistentPrimaryType:MissingAsset");
	FAssetData FoundData;
	if (Manager.GetPrimaryAssetData(MissingId, FoundData))
	{
		return 2;
	}

	if (Manager.GetPrimaryAssetObject(MissingId) != nullptr)
	{
		return 3;
	}

	TArray<FAssetData> DataList;
	FPrimaryAssetType MissingType(FName("NonExistentPrimaryType"));
	if (Manager.GetPrimaryAssetDataList(MissingType, DataList) || DataList.Num() != 0)
	{
		return 4;
	}

	TArray<FPrimaryAssetId> IdList;
	if (Manager.GetPrimaryAssetIdList(MissingType, IdList) || IdList.Num() != 0)
	{
		return 5;
	}

	UAssetManagerScanListener Listener = Cast<UAssetManagerScanListener>(
		NewObject(GetTransientPackage(), UAssetManagerScanListener::StaticClass(), NAME_None, true));
	if (Listener == nullptr)
	{
		return 7;
	}

	FPrimaryAssetId ObjId = Manager.GetPrimaryAssetIdForObject(Listener);
	if (ObjId.IsValid())
	{
		return 6;
	}

	Manager.CallOrRegister_OnCompletedInitialScan(Listener, FName("OnInitialScanReady"));
	Manager.CallOrRegister_OnCompletedInitialScan(Listener, NAME_None);

	return 0;
}
/** @end */

/**
 * @begin asset-registry-helpers-metadata
 * @summary Verify UAssetRegistryHelpers CreateAssetData, IsValid, IsUAsset, IsRedirector, GetFullName, ToSoftObjectPath, and GetClass.
 */
UCLASS()
class UAssetRegistrySampleAsset : UObject
{
}

int VerifyGroup()
{
	UAssetRegistrySampleAsset SampleObj = Cast<UAssetRegistrySampleAsset>(
		NewObject(GetTransientPackage(), UAssetRegistrySampleAsset::StaticClass(), FName("AssetRegistrySampleObj"), true));
	if (SampleObj == nullptr)
	{
		return 1;
	}

	// Transient objects are not assets, so CreateAssetData returns an empty FAssetData.
	FAssetData Data = UAssetRegistryHelpers::CreateAssetData(SampleObj, false);
	if (UAssetRegistryHelpers::IsValid(Data))
	{
		return 2;
	}

	if (UAssetRegistryHelpers::IsRedirector(Data))
	{
		return 3;
	}

	if (UAssetRegistryHelpers::IsUAsset(Data))
	{
		return 4;
	}

	FString FullName = UAssetRegistryHelpers::GetFullName(Data);
	FSoftObjectPath SoftPath = UAssetRegistryHelpers::ToSoftObjectPath(Data);
	UClass AssetClass = UAssetRegistryHelpers::GetClass(Data);
	if (SoftPath.IsValid() || AssetClass != nullptr)
	{
		return 5;
	}
	if (FullName.Contains("AssetRegistrySampleObj"))
	{
		return 7;
	}

	FAssetData EmptyData;
	if (UAssetRegistryHelpers::IsValid(EmptyData))
	{
		return 6;
	}

	return 0;
}
/** @end */
