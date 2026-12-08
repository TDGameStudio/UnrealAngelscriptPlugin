/**
 * @version v1
 * @summary Validates asset naming prefixes for all added and modified packages in the active source control changelist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-asset-naming-prefixes
 */
/**
 * @begin gate-changelist-asset-naming-prefixes
 * @summary Queries the active changelist and checks each modified or added asset name against studio class-to-prefix naming rules.
 * @topic CodeMode
 */
TMap<FString, FString> RequiredPrefixes;
RequiredPrefixes.Add("StaticMesh", "SM_");
RequiredPrefixes.Add("SkeletalMesh", "SK_");
RequiredPrefixes.Add("Material", "M_");
RequiredPrefixes.Add("MaterialInstanceConstant", "MI_");
RequiredPrefixes.Add("Texture2D", "T_");
RequiredPrefixes.Add("Blueprint", "BP_");
RequiredPrefixes.Add("WidgetBlueprint", "WBP_");
RequiredPrefixes.Add("DataTable", "DT_");
RequiredPrefixes.Add("NiagaraSystem", "NS_");
RequiredPrefixes.Add("SoundCue", "SC_");
RequiredPrefixes.Add("AnimSequence", "A_");

TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 CheckedAssets = 0;
int32 SkippedNonAssets = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < ChangelistFiles.Num(); ++Index)
{
	FString DiskPath = ChangelistFiles[Index];
	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(DiskPath, PackageName))
	{
		SkippedNonAssets += 1;
		continue;
	}

	if (!PackageName.StartsWith("/Game/"))
	{
		SkippedNonAssets += 1;
		continue;
	}

	TArray<FAssetData> PackageAssets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), PackageAssets);
	for (int32 AssetIdx = 0; AssetIdx < PackageAssets.Num(); ++AssetIdx)
	{
		FAssetData Asset = PackageAssets[AssetIdx];
		FString ClassName = FString::Format("{}", Asset.AssetClassPath.AssetName);
		FString AssetName = FString::Format("{}", Asset.AssetName);
		CheckedAssets += 1;

		FString ExpectedPrefix;
		if (!RequiredPrefixes.Find(ClassName, ExpectedPrefix))
		{
			continue;
		}

		if (!AssetName.StartsWith(ExpectedPrefix))
		{
			FJsonObject Entry;
			Entry.SetStringField("packageName", PackageName);
			Entry.SetStringField("assetName", AssetName);
			Entry.SetStringField("assetClass", ClassName);
			Entry.SetStringField("expectedPrefix", ExpectedPrefix);
			Entry.SetStringField("suggestedName", FString::Format("{}{}", ExpectedPrefix, AssetName));
			Violations.AddObject(Entry);
		}
	}
}

bool bGatePassed = Violations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("changelistFileCount", ChangelistFiles.Num());
Report.SetNumberField("checkedAssets", CheckedAssets);
Report.SetNumberField("skippedNonAssets", SkippedNonAssets);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist naming gate failed with {} prefix violations across {} assets.", Violations.Num(), CheckedAssets);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist naming gate passed for all {} checked assets.", CheckedAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
