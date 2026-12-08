/**
 * @version v1
 * @summary Audits WidgetBlueprint assets under /Game/UI/ to confirm that soft icon texture references resolve to existing Texture2D packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * verify-widget-blueprint-soft-icon-paths
 */
/**
 * @begin verify-widget-blueprint-soft-icon-paths
 * @summary Inspects WidgetBlueprint assets under /Game/UI/ and verifies SoftObjectPaths entries pointing to UI icons exist and are typed as Texture2D.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for UI icon soft path verification.");
}

TArray<FAssetData> AllUiTextures;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), AllUiTextures, true);
TSet<FString> KnownTexturePackages;
for (int32 Index = 0; Index < AllUiTextures.Num(); ++Index)
{
	if (AllUiTextures[Index].AssetClassPath.AssetName == FName("Texture2D"))
	{
		KnownTexturePackages.Add(FString::Format("{}", AllUiTextures[Index].PackageName));
	}
}

int32 WidgetsChecked = 0;
int32 IconPathsVerified = 0;
FJsonArray BrokenIconRefs;

for (int32 Index = 0; Index < AllUiTextures.Num(); ++Index)
{
	FAssetData Asset = AllUiTextures[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	WidgetsChecked += 1;
	FString SoftPathsRaw;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("SoftObjectPaths"), SoftPathsRaw) || SoftPathsRaw.IsEmpty())
	{
		continue;
	}

	TArray<FString> Entries;
	SoftPathsRaw.ParseIntoArray(Entries, ",", true);
	for (int32 EntryIdx = 0; EntryIdx < Entries.Num(); ++EntryIdx)
	{
		FString Candidate = Entries[EntryIdx].TrimStartAndEnd();
		if (!Candidate.Contains("/Icons/") && !Candidate.Contains("/T_UI_"))
		{
			continue;
		}

		int32 DotIdx = Candidate.Find(".");
		FString PkgPath = DotIdx > 0 ? Candidate.Left(DotIdx) : Candidate;
		if (!AssetSubsys.DoesAssetExist(PkgPath))
		{
			FJsonObject Broken;
			Broken.SetStringField("widgetBlueprint", FString::Format("{}", Asset.PackageName));
			Broken.SetStringField("iconPath", Candidate);
			Broken.SetStringField("reason", "MissingIconPackage");
			BrokenIconRefs.AddObject(Broken);
		}
		else if (!KnownTexturePackages.Contains(PkgPath))
		{
			FJsonObject WrongType;
			WrongType.SetStringField("widgetBlueprint", FString::Format("{}", Asset.PackageName));
			WrongType.SetStringField("iconPath", Candidate);
			WrongType.SetStringField("reason", "TargetNotUiTexture2D");
			BrokenIconRefs.AddObject(WrongType);
		}
		else
		{
			IconPathsVerified += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("widgetBlueprintsChecked", WidgetsChecked);
Report.SetNumberField("validIconPaths", IconPathsVerified);
Report.SetNumberField("brokenIconCount", BrokenIconRefs.Num());
Report.SetArrayField("brokenIconRefs", BrokenIconRefs);

if (BrokenIconRefs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "UI icon soft-path audit found {} missing or mistyped icon references.", BrokenIconRefs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} UI icon soft paths across {} WidgetBlueprints.", IconPathsVerified, WidgetsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
