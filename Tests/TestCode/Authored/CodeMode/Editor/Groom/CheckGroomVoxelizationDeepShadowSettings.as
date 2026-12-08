/**
 * @version v1
 * @summary Audits UGroomAsset voxelization flags, hair width scales, and deep shadow density overrides for GPU rasterization cost.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GroomInspect
 *
 * check-groom-voxelization-deep-shadow-settings
 */
/**
 * @begin check-groom-voxelization-deep-shadow-settings
 * @summary Inspects FHairGroupRendering geometry and shadow settings on project grooms to catch extreme hair widths or excessive shadow density multipliers.
 * @topic CodeMode
 */
float32 MinSafeHairWidthCm = 0.003f;
float32 MaxSafeHairWidthCm = 0.08f;
float32 MaxShadowDensityScale = 4.0f;

TArray<FAssetData> GroomAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/HairStrandsCore"), FName("GroomAsset")), GroomAssets);

FJsonArray RenderAnomalies;
int32 InspectedGroups = 0;
int32 VoxelizedGroups = 0;

for (int32 Index = 0; Index < GroomAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", GroomAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UGroomAsset Groom = Cast<UGroomAsset>(GroomAssets[Index].GetAsset());
	if (Groom == nullptr)
	{
		continue;
	}

	int32 GroupCount = GroomAudit::GetHairGroupCount(Groom);
	for (int32 GroupIndex = 0; GroupIndex < GroupCount; ++GroupIndex)
	{
		InspectedGroups += 1;
		bool bVoxelized = GroomAudit::IsGroupVoxelizationEnabled(Groom, GroupIndex);
		float32 HairWidthCm = GroomAudit::GetGroupHairWidth(Groom, GroupIndex);
		float32 ShadowDensity = GroomAudit::GetGroupShadowDensityScale(Groom, GroupIndex);

		if (bVoxelized)
		{
			VoxelizedGroups += 1;
		}

		if (HairWidthCm < MinSafeHairWidthCm || HairWidthCm > MaxSafeHairWidthCm || ShadowDensity > MaxShadowDensityScale)
		{
			FJsonObject Entry;
			Entry.SetStringField("groomPath", Groom.GetPathName());
			Entry.SetNumberField("groupIndex", GroupIndex);
			Entry.SetBoolField("voxelizationEnabled", bVoxelized);
			Entry.SetNumberField("hairWidthCm", HairWidthCm);
			Entry.SetNumberField("shadowDensityScale", ShadowDensity);
			RenderAnomalies.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedGroups", InspectedGroups);
Report.SetNumberField("voxelizedGroups", VoxelizedGroups);
Report.SetNumberField("anomalyCount", RenderAnomalies.Num());
Report.SetArrayField("renderAnomalies", RenderAnomalies);

if (RenderAnomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Groom rendering audit flagged {} groups with extreme hair width or shadow density settings.", RenderAnomalies.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} groom groups ({} voxelized) within hair width and shadow density limits.", InspectedGroups, VoxelizedGroups);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
