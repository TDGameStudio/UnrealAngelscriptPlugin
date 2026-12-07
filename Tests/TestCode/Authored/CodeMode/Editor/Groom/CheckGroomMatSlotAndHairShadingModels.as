/**
 * @version v1
 * @summary Audits UGroomAsset material slots for unassigned references and materials missing hair strand usage flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GroomInspect
 *
 * check-groom-mat-slot-and-hair-shading-models
 */
/**
 * @begin check-groom-mat-slot-and-hair-shading-models
 * @summary Checks every material slot on project UGroomAsset files to verify non-null assignments, Hair shading model usage, and bUsedWithHairStrands flags.
 * @topic CodeMode
 */
TArray<FAssetData> GroomAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/HairStrandsCore", n"GroomAsset"), GroomAssets);

FJsonArray MaterialViolations;
int32 InspectedSlots = 0;

for (int32 Index = 0; Index < GroomAssets.Num(); ++Index)
{
	FString PackageStr = f"{GroomAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UGroomAsset Groom = Cast<UGroomAsset>(GroomAssets[Index].GetAsset());
	if (Groom == nullptr)
	{
		continue;
	}

	int32 SlotCount = GroomAudit::GetMaterialSlotCount(Groom);
	for (int32 SlotIndex = 0; SlotIndex < SlotCount; ++SlotIndex)
	{
		InspectedSlots += 1;
		UMaterialInterface Mat = GroomAudit::GetMaterialSlotInterface(Groom, SlotIndex);
		if (Mat == nullptr)
		{
			FJsonObject Entry;
			Entry.SetStringField("groomPath", Groom.GetPathName());
			Entry.SetNumberField("slotIndex", SlotIndex);
			Entry.SetStringField("issue", "NullMaterialAssignment");
			MaterialViolations.AddObject(Entry);
			continue;
		}

		bool bUsedWithHairStrands = GroomAudit::IsMaterialUsedWithHairStrands(Mat);
		bool bUsesHairShadingModel = GroomAudit::IsHairShadingModel(Mat);
		if (!bUsedWithHairStrands || !bUsesHairShadingModel)
		{
			FJsonObject Entry;
			Entry.SetStringField("groomPath", Groom.GetPathName());
			Entry.SetNumberField("slotIndex", SlotIndex);
			Entry.SetStringField("materialPath", Mat.GetPathName());
			Entry.SetBoolField("usedWithHairStrands", bUsedWithHairStrands);
			Entry.SetBoolField("usesHairShadingModel", bUsesHairShadingModel);
			Entry.SetStringField("issue", !bUsedWithHairStrands ? "MissingHairStrandsUsageFlag" : "NonHairShadingModel");
			MaterialViolations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMaterialSlots", InspectedSlots);
Report.SetNumberField("violationCount", MaterialViolations.Num());
Report.SetArrayField("materialViolations", MaterialViolations);

if (MaterialViolations.Num() > 0)
{
	Warning(f"Groom material audit found {MaterialViolations.Num()} slots with null assignments or missing Hair Strands flags.");
}
else
{
	Log(f"All {InspectedSlots} groom material slots use valid Hair shading materials with Hair Strands enabled.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
