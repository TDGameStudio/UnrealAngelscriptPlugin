/**
 * @version v1
 * @summary Verifies that migrated gameplay Blueprints inherit from their expected AngelScript base classes and expose valid default objects.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * verify-post-reparent-as-class-hierarchy
 */
/**
 * @begin verify-post-reparent-as-class-hierarchy
 * @summary Inspects Blueprint assets under /Game/Gameplay to confirm parent class migration onto /Script/AngelscriptCode bases and valid CDOs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

int32 MigratedToASCount = 0;
int32 StillLegacyNativeCount = 0;
int32 MissingCDOOrClassCount = 0;
FJsonArray LegacyHoldouts;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".Blueprint"))
	{
		continue;
	}

	FTopLevelAssetPath GenClassPath;
	if (!IAssetRegistry::GetGeneratedClassName(Asset, GenClassPath) || !GenClassPath.IsValid())
	{
		MissingCDOOrClassCount += 1;
		continue;
	}

	UClass GenClass = UClass::FindClass(GenClassPath.ToString());
	if (GenClass == nullptr || GenClass.GetSuperClass() == nullptr)
	{
		MissingCDOOrClassCount += 1;
		continue;
	}

	UObject CDO = GenClass.GetDefaultObject();
	if (CDO == nullptr)
	{
		MissingCDOOrClassCount += 1;
		continue;
	}

	UClass ParentCls = GenClass.GetSuperClass();
	bool bHasASAncestor = false;
	UClass WalkClass = ParentCls;
	while (WalkClass != nullptr)
	{
		if (WalkClass.GetPathName().StartsWith("/Script/AngelscriptCode.") || !WalkClass.GetScriptModuleName().IsEmpty())
		{
			bHasASAncestor = true;
			break;
		}
		WalkClass = WalkClass.GetSuperClass();
	}

	if (bHasASAncestor)
	{
		MigratedToASCount += 1;
	}
	else
	{
		StillLegacyNativeCount += 1;
		FJsonObject Holdout;
		Holdout.SetStringField("blueprint", Asset.PackageName.ToString());
		Holdout.SetStringField("currentParent", ParentCls.GetPathName());
		LegacyHoldouts.AddObject(Holdout);
	}
}

FJsonObject Report;
Report.SetNumberField("migratedToASCount", MigratedToASCount);
Report.SetNumberField("stillLegacyNativeCount", StillLegacyNativeCount);
Report.SetNumberField("missingCDOOrClassCount", MissingCDOOrClassCount);
Report.SetArrayField("legacyHoldouts", LegacyHoldouts);

UE_LOGFMT(LogAngelscript, Log, "Post-reparent verification: {} Blueprints inherit from AngelScript bases, {} legacy holdouts remain.", MigratedToASCount, StillLegacyNativeCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
