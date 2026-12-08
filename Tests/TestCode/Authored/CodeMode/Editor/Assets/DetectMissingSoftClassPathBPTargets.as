/**
 * @version v1
 * @summary Audits SoftClassPath references ending in _C across /Game/AI/ and /Game/Abilities/ to detect missing Blueprint class targets before cook.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * detect-missing-soft-class-path-bp-targets
 */
/**
 * @begin detect-missing-soft-class-path-bp-targets
 * @summary Extracts Blueprint generated class soft paths (_C) from AssetRegistry tags under /Game/AI/ and /Game/Abilities/ and validates backing packages exist.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for SoftClassPath verification.");
}

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/AI"), Assets, true);
TArray<FAssetData> AbilityAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Abilities"), AbilityAssets, true);
Assets.Append(AbilityAssets);

int32 SoftClassPathsChecked = 0;
FJsonArray MissingBlueprintTargets;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	FString SoftClassesRaw;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("SoftClassPaths"), SoftClassesRaw) || SoftClassesRaw.IsEmpty())
	{
		continue;
	}

	TArray<FString> Entries;
	SoftClassesRaw.ParseIntoArray(Entries, ",", true);
	for (int32 EntryIdx = 0; EntryIdx < Entries.Num(); ++EntryIdx)
	{
		FString ClassPath = Entries[EntryIdx].TrimStartAndEnd();
		if (!ClassPath.StartsWith("/Game/") || !ClassPath.EndsWith("_C"))
		{
			continue;
		}

		SoftClassPathsChecked += 1;
		int32 DotIdx = ClassPath.Find(".");
		FString BlueprintPkg = DotIdx > 0 ? ClassPath.Left(DotIdx) : ClassPath;
		if (!AssetSubsys.DoesAssetExist(BlueprintPkg))
		{
			FJsonObject Missing;
			Missing.SetStringField("sourcePackage", FString::Format("{}", Asset.PackageName));
			Missing.SetStringField("softClassPath", ClassPath);
			Missing.SetStringField("missingBlueprintPackage", BlueprintPkg);
			MissingBlueprintTargets.AddObject(Missing);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("assetsScanned", Assets.Num());
Report.SetNumberField("softClassPathsChecked", SoftClassPathsChecked);
Report.SetNumberField("missingTargetCount", MissingBlueprintTargets.Num());
Report.SetArrayField("missingBlueprintTargets", MissingBlueprintTargets);

if (MissingBlueprintTargets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "SoftClassPath audit found {} missing Blueprint _C targets.", MissingBlueprintTargets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} Blueprint SoftClassPath references across /Game/AI/ and /Game/Abilities/.", SoftClassPathsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
