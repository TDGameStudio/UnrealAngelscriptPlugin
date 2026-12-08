/**
 * @version v1
 * @summary Compares CDO FProperty values across sibling weapon Blueprints sharing a common base class to detect balance outliers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * compare-sibling-blueprint-cdo-divergence
 */
/**
 * @begin compare-sibling-blueprint-cdo-divergence
 * @summary Inspects sibling weapon Blueprint CDOs under /Game/Weapons and reports pairwise property divergence against the first baseline sibling.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

TArray<UObject> WeaponCDOs;
for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	UObject CDO = ActorCDOs[Index];
	if (CDO != nullptr && CDO.GetClass().GetPathName().StartsWith("/Game/Weapons/"))
	{
		WeaponCDOs.Add(CDO);
	}
}

FJsonArray Divergences;
if (WeaponCDOs.Num() >= 2)
{
	UObject BaselineCDO = WeaponCDOs[0];
	for (int32 Index = 1; Index < WeaponCDOs.Num(); ++Index)
	{
		UObject SiblingCDO = WeaponCDOs[Index];
		TArray<FString> DiffProps;
		Reflection::DiffAgainstArchetype(SiblingCDO, BaselineCDO, DiffProps);

		FJsonObject Item;
		Item.SetStringField("baselineClass", BaselineCDO.GetClass().GetPathName());
		Item.SetStringField("siblingClass", SiblingCDO.GetClass().GetPathName());
		Item.SetNumberField("differingPropertyCount", DiffProps.Num());

		FJsonArray DiffArray;
		for (int32 PropIndex = 0; PropIndex < DiffProps.Num(); ++PropIndex)
		{
			DiffArray.AddString(DiffProps[PropIndex]);
		}
		Item.SetArrayField("differingProperties", DiffArray);
		Divergences.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("weaponBlueprintCount", WeaponCDOs.Num());
Report.SetNumberField("comparisonsPerformed", Divergences.Num());
Report.SetArrayField("divergences", Divergences);

UE_LOGFMT(LogAngelscript, Log, "Compared {} sibling weapon Blueprint CDOs against the baseline archetype.", Divergences.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
