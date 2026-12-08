/**
 * @version v1
 * @summary Audits top-level /Game/ content directories against the approved shipping staging whitelist to prevent stray root folders from entering packaged builds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * verify-packaging-staging-whitelist-rule
 */
/**
 * @begin verify-packaging-staging-whitelist-rule
 * @summary Extracts top-level /Game/<Folder>/ segments across all registered game assets and reports any unapproved directories with their asset counts.
 * @topic CodeMode
 */
TSet<FString> ApprovedTopFolders;
ApprovedTopFolders.Add("Art");
ApprovedTopFolders.Add("Audio");
ApprovedTopFolders.Add("Characters");
ApprovedTopFolders.Add("Core");
ApprovedTopFolders.Add("Data");
ApprovedTopFolders.Add("DLC");
ApprovedTopFolders.Add("Environment");
ApprovedTopFolders.Add("Gameplay");
ApprovedTopFolders.Add("L10N");
ApprovedTopFolders.Add("Levels");
ApprovedTopFolders.Add("Localization");
ApprovedTopFolders.Add("Maps");
ApprovedTopFolders.Add("Materials");
ApprovedTopFolders.Add("UI");
ApprovedTopFolders.Add("VFX");
ApprovedTopFolders.Add("Weapons");

TArray<FAssetData> AllGameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllGameAssets, true);

TMap<FString, int32> UnapprovedFolderCounts;
int32 ApprovedAssetCount = 0;

for (int32 Index = 0; Index < AllGameAssets.Num(); ++Index)
{
	FString PkgStr = FString::Format("{}", AllGameAssets[Index].PackageName);
	if (!PkgStr.StartsWith("/Game/"))
	{
		continue;
	}

	FString Relative = PkgStr.RightChop(6);
	int32 SlashIdx = Relative.Find("/");
	FString TopFolder = SlashIdx > 0 ? Relative.Left(SlashIdx) : "<Root>";

	if (ApprovedTopFolders.Contains(TopFolder))
	{
		ApprovedAssetCount += 1;
	}
	else
	{
		int32 Count = 0;
		if (UnapprovedFolderCounts.Find(TopFolder, Count))
		{
			UnapprovedFolderCounts[TopFolder] = Count + 1;
		}
		else
		{
			UnapprovedFolderCounts.Add(TopFolder, 1);
		}
	}
}

FJsonArray UnapprovedFolders;
TArray<FString> UnapprovedFolderCounts_Keys;
UnapprovedFolderCounts.GetKeys(UnapprovedFolderCounts_Keys);
for (int32 UnapprovedFolderCounts_Idx = 0; UnapprovedFolderCounts_Idx < UnapprovedFolderCounts_Keys.Num(); ++UnapprovedFolderCounts_Idx)
{
	FString MapKey = UnapprovedFolderCounts_Keys[UnapprovedFolderCounts_Idx];
	int32 MapValue = 0;
	UnapprovedFolderCounts.Find(MapKey, MapValue);
	FJsonObject Entry;
	Entry.SetStringField("topFolder", MapKey);
	Entry.SetNumberField("assetCount", MapValue);
	UnapprovedFolders.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalGameAssets", AllGameAssets.Num());
Report.SetNumberField("approvedAssetCount", ApprovedAssetCount);
Report.SetNumberField("unapprovedFolderCount", UnapprovedFolders.Num());
Report.SetArrayField("unapprovedFolders", UnapprovedFolders);

if (UnapprovedFolders.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Staging whitelist audit found {} unapproved top-level directories under /Game/.", UnapprovedFolders.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} /Game/ assets reside inside approved shipping top-level folders.", ApprovedAssetCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
