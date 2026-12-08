/**
 * @version v1
 * @summary Audits MaterialInstanceConstant static switch combinations to quantify unique live shader permutations per master material.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-mat-static-switch-permutation-bloat
 */
/**
 * @begin check-mat-static-switch-permutation-bloat
 * @summary Aggregates static switch signature hashes across all /Game MaterialInstanceConstants and flags master materials with over 16 live variants.
 * @topic CodeMode
 */
int32 MaxLiveSwitchVariantsPerMaster = 16;
TArray<FAssetData> MatInstAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("MaterialInstanceConstant")), MatInstAssets);

TMap<FString, int32> InstanceCountByMaster;
TMap<FString, int32> SeenSignatureKeys;
TMap<FString, int32> UniqueVariantCountByMaster;
int32 InspectedInstances = 0;

for (int32 Index = 0; Index < MatInstAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", MatInstAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterialInstanceConstant MatInst = Cast<UMaterialInstanceConstant>(MatInstAssets[Index].GetAsset());
	if (MatInst == nullptr)
	{
		continue;
	}

	UMaterial BaseMat = MatInst.GetMaterial();
	if (BaseMat == nullptr)
	{
		continue;
	}

	InspectedInstances += 1;
	FString MasterPath = BaseMat.GetPathName();
	if (InstanceCountByMaster.Contains(MasterPath))
	{
		InstanceCountByMaster[MasterPath] = InstanceCountByMaster[MasterPath] + 1;
	}
	else
	{
		InstanceCountByMaster.Add(MasterPath, 1);
	}

	FString SwitchSignature = MaterialAudit::GetStaticSwitchSignatureHash(MatInst);
	FString CompositeKey = FString::Format("{}|{}", MasterPath, SwitchSignature);
	if (!SeenSignatureKeys.Contains(CompositeKey))
	{
		SeenSignatureKeys.Add(CompositeKey, 1);
		if (UniqueVariantCountByMaster.Contains(MasterPath))
		{
			UniqueVariantCountByMaster[MasterPath] = UniqueVariantCountByMaster[MasterPath] + 1;
		}
		else
		{
			UniqueVariantCountByMaster.Add(MasterPath, 1);
		}
	}
}

FJsonArray FragmentedMasters;
for (auto& __Pair : UniqueVariantCountByMaster)
{
	auto MasterPath = __Pair.Key;
	auto VariantCount = __Pair.Value;
	if (VariantCount > MaxLiveSwitchVariantsPerMaster)
	{
		FJsonObject Entry;
		Entry.SetStringField("masterMaterialPath", MasterPath);
		Entry.SetNumberField("uniqueStaticSwitchVariants", VariantCount);
		Entry.SetNumberField("totalChildInstances", InstanceCountByMaster[MasterPath]);
		FragmentedMasters.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMaterialInstances", InspectedInstances);
Report.SetNumberField("uniqueMasterMaterials", UniqueVariantCountByMaster.Num());
Report.SetNumberField("maxLiveSwitchVariantsPerMaster", MaxLiveSwitchVariantsPerMaster);
Report.SetNumberField("fragmentedMasterCount", FragmentedMasters.Num());
Report.SetArrayField("fragmentedMasters", FragmentedMasters);

if (FragmentedMasters.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} master materials generating more than {} distinct static switch shader variants.", FragmentedMasters.Num(), MaxLiveSwitchVariantsPerMaster);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} master materials stayed within {} static switch variants.", UniqueVariantCountByMaster.Num(), MaxLiveSwitchVariantsPerMaster);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
