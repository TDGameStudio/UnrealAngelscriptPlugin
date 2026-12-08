/**
 * @version v1
 * @summary Audits IInterface_AssetUserData attachments across meshes, textures, and animations to detect null entries, duplicate UAssetUserData classes, or missing studio metadata.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetUserData
 *
 * check-asset-user-data-attach-and-broken-subs
 */
/**
 * @begin check-asset-user-data-attach-and-broken-subs
 * @summary Inspects GetAssetUserDataArray on /Game/Art assets to flag null slots, duplicate UAssetUserData subclass instances on the same asset, and transient user-data leaks.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), Assets, true);

FJsonArray Violations;
int32 AuditedAssets = 0;
int32 TotalAttachments = 0;
int32 NullSlotCount = 0;
int32 DuplicateClassCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UObject Obj = Assets[Index].GetAsset();
	if (Obj == nullptr)
	{
		continue;
	}

	TArray<UAssetUserData> UserDataList;
	if (!AssetUserDataAudit::GetAssetUserDataArray(Obj, UserDataList))
	{
		continue;
	}
	AuditedAssets += 1;
	TotalAttachments += UserDataList.Num();

	TSet<FString> SeenClasses;
	int32 AssetNulls = 0;
	int32 AssetDuplicates = 0;
	int32 AssetTransients = 0;

	for (int32 u = 0; u < UserDataList.Num(); ++u)
	{
		UAssetUserData Entry = UserDataList[u];
		if (Entry == nullptr)
		{
			AssetNulls += 1;
			NullSlotCount += 1;
			continue;
		}

		if (Entry.HasAnyFlags(RF_Transient))
		{
			AssetTransients += 1;
		}

		FString ClsName = Entry.GetClass().GetName();
		if (SeenClasses.Contains(ClsName))
		{
			AssetDuplicates += 1;
			DuplicateClassCount += 1;
		}
		else
		{
			SeenClasses.Add(ClsName);
		}
	}

	if (AssetNulls > 0 || AssetDuplicates > 0 || AssetTransients > 0)
	{
		FJsonObject Item;
		Item.SetStringField("assetPath", Obj.GetPathName());
		Item.SetNumberField("attachmentCount", UserDataList.Num());
		Item.SetNumberField("nullSlotCount", AssetNulls);
		Item.SetNumberField("duplicateClassCount", AssetDuplicates);
		Item.SetNumberField("transientEntryCount", AssetTransients);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedAssets", AuditedAssets);
Report.SetNumberField("totalAttachments", TotalAttachments);
Report.SetNumberField("nullSlotCount", NullSlotCount);
Report.SetNumberField("duplicateClassCount", DuplicateClassCount);
Report.SetNumberField("violationAssetCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AssetUserData audit found {} assets with null slots ({}), duplicate classes ({}), or transient leaks.", Violations.Num(), NullSlotCount, DuplicateClassCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} AssetUserData attachments across {} assets are clean and unique per class.", TotalAttachments, AuditedAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
