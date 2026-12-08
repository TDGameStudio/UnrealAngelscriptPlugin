/**
 * @version v1
 * @summary Cross-references ObjectRedirector packages against SoftObjectPath tags in /Game/Data/ to flag soft references still pointing at stale redirectors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * detect-soft-path-targets-pointing-to-redir
 */
/**
 * @begin detect-soft-path-targets-pointing-to-redir
 * @summary Collects all ObjectRedirector package paths in /Game/ and scans DataAsset SoftObjectPaths tags to report any soft links targeting a redirector.
 * @topic CodeMode
 */
TArray<FAssetData> RedirectorAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/CoreUObject"), FName("ObjectRedirector")), RedirectorAssets);

TSet<FString> RedirectorPackages;
for (int32 Index = 0; Index < RedirectorAssets.Num(); ++Index)
{
	RedirectorPackages.Add(FString::Format("{}", RedirectorAssets[Index].PackageName));
}

TArray<FAssetData> DataAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data"), DataAssets, true);

FJsonArray StaleSoftLinks;
int32 SoftLinksChecked = 0;

for (int32 Index = 0; Index < DataAssets.Num(); ++Index)
{
	FAssetData Asset = DataAssets[Index];
	FString SoftPathsRaw;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("SoftObjectPaths"), SoftPathsRaw) || SoftPathsRaw.IsEmpty())
	{
		continue;
	}

	TArray<FString> Entries;
	SoftPathsRaw.ParseIntoArray(Entries, ",", true);
	for (int32 EntryIdx = 0; EntryIdx < Entries.Num(); ++EntryIdx)
	{
		FString PathVal = Entries[EntryIdx].TrimStartAndEnd();
		int32 DotIdx = PathVal.Find(".");
		FString TargetPkg = DotIdx > 0 ? PathVal.Left(DotIdx) : PathVal;
		if (!TargetPkg.StartsWith("/Game/"))
		{
			continue;
		}

		SoftLinksChecked += 1;
		if (RedirectorPackages.Contains(TargetPkg))
		{
			FJsonObject Hit;
			Hit.SetStringField("sourcePackage", FString::Format("{}", Asset.PackageName));
			Hit.SetStringField("redirectorTarget", TargetPkg);
			Hit.SetStringField("rawSoftPath", PathVal);
			StaleSoftLinks.AddObject(Hit);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("redirectorsIndexed", RedirectorPackages.Num());
Report.SetNumberField("softLinksChecked", SoftLinksChecked);
Report.SetNumberField("staleSoftLinkCount", StaleSoftLinks.Num());
Report.SetArrayField("staleSoftLinks", StaleSoftLinks);

if (StaleSoftLinks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} SoftObjectPath references still pointing at ObjectRedirectors.", StaleSoftLinks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} soft links against {} redirectors with zero stale targets.", SoftLinksChecked, RedirectorPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
