/**
 * @version v1
 * @summary Detects duplicate PrimaryAssetId registrations across all PrimaryDataAsset packages under /Game/ using zero-load AssetRegistry tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-primary-asset-type-collision
 */
/**
 * @begin check-primary-asset-type-collision
 * @summary Scans PrimaryAssetType and PrimaryAssetName tags across /Game/ to report any colliding Type:Name identifiers shared by multiple packages.
 * @topic CodeMode
 */
TArray<FAssetData> AllGameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllGameAssets, true);

TMap<FString, FString> FirstOwnerById;
TMap<FString, int32> CollisionCounts;
FJsonArray Collisions;
int32 RegisteredPrimaryAssets = 0;

for (int32 Index = 0; Index < AllGameAssets.Num(); ++Index)
{
	FAssetData Asset = AllGameAssets[Index];
	FString PrimaryType;
	FString PrimaryName;
	bool bHasType = IAssetRegistry::GetAssetTagValue(Asset, FName("PrimaryAssetType"), PrimaryType) && !PrimaryType.IsEmpty();
	bool bHasName = IAssetRegistry::GetAssetTagValue(Asset, FName("PrimaryAssetName"), PrimaryName) && !PrimaryName.IsEmpty();
	if (!bHasType || !bHasName)
	{
		continue;
	}

	RegisteredPrimaryAssets += 1;
	FString CompositeId = FString::Format("{}:{}", PrimaryType, PrimaryName);
	FString PackageStr = FString::Format("{}", Asset.PackageName);

	FString ExistingOwner;
	if (FirstOwnerById.Find(CompositeId, ExistingOwner))
	{
		if (ExistingOwner != PackageStr)
		{
			FJsonObject CollisionObj;
			CollisionObj.SetStringField("primaryAssetId", CompositeId);
			CollisionObj.SetStringField("firstPackage", ExistingOwner);
			CollisionObj.SetStringField("collidingPackage", PackageStr);
			Collisions.AddObject(CollisionObj);

			int32 PrevCount = 0;
			if (CollisionCounts.Find(CompositeId, PrevCount))
			{
				CollisionCounts[CompositeId] = PrevCount + 1;
			}
			else
			{
				CollisionCounts.Add(CompositeId, 2);
			}
		}
	}
	else
	{
		FirstOwnerById.Add(CompositeId, PackageStr);
	}
}

FJsonObject Report;
Report.SetNumberField("assetsScanned", AllGameAssets.Num());
Report.SetNumberField("registeredPrimaryAssets", RegisteredPrimaryAssets);
Report.SetNumberField("uniquePrimaryIds", FirstOwnerById.Num());
Report.SetNumberField("collisionCount", Collisions.Num());
Report.SetArrayField("collisions", Collisions);

if (Collisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "PrimaryAssetId collision audit detected {} duplicate Type:Name registrations.", Collisions.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} PrimaryAssetId registrations with zero collisions.", RegisteredPrimaryAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
