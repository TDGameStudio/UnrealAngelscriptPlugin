/**
 * @version v1
 * @summary Audits UGroomAsset LODs configured for Hair Cards or Meshes fallback geometry to ensure valid card and mesh assets exist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GroomInspect
 *
 * check-groom-cards-and-meshes-fallback-coverage
 */
/**
 * @begin check-groom-cards-and-meshes-fallback-coverage
 * @summary Checks hair groups that transition to Cards or Meshes at lower LODs for missing card geometry, empty mesh slots, or zero-triangle fallbacks.
 * @topic CodeMode
 */
TArray<FAssetData> GroomAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/HairStrandsCore"), FName("GroomAsset")), GroomAssets);

FJsonArray MissingFallbacks;
int32 InspectedGrooms = 0;
int32 StrandsOnlyGrooms = 0;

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

	InspectedGrooms += 1;
	int32 GroupCount = GroomAudit::GetHairGroupCount(Groom);
	bool bHasAnyFallback = false;

	for (int32 GroupIndex = 0; GroupIndex < GroupCount; ++GroupIndex)
	{
		int32 LodCount = GroomAudit::GetGroupLodCount(Groom, GroupIndex);
		for (int32 LodIndex = 0; LodIndex < LodCount; ++LodIndex)
		{
			FString GeometryType = GroomAudit::GetLodGeometryTypeName(Groom, GroupIndex, LodIndex);
			if (GeometryType == "Cards")
			{
				bHasAnyFallback = true;
				int32 CardTriCount = GroomAudit::GetGroupCardsTriangleCount(Groom, GroupIndex, LodIndex);
				if (CardTriCount <= 0)
				{
					FJsonObject Entry;
					Entry.SetStringField("groomPath", Groom.GetPathName());
					Entry.SetNumberField("groupIndex", GroupIndex);
					Entry.SetNumberField("lodIndex", LodIndex);
					Entry.SetStringField("geometryType", GeometryType);
					Entry.SetStringField("issue", "MissingOrEmptyCardGeometry");
					MissingFallbacks.AddObject(Entry);
				}
			}
			else if (GeometryType == "Meshes")
			{
				bHasAnyFallback = true;
				int32 MeshTriCount = GroomAudit::GetGroupMeshesTriangleCount(Groom, GroupIndex, LodIndex);
				if (MeshTriCount <= 0)
				{
					FJsonObject Entry;
					Entry.SetStringField("groomPath", Groom.GetPathName());
					Entry.SetNumberField("groupIndex", GroupIndex);
					Entry.SetNumberField("lodIndex", LodIndex);
					Entry.SetStringField("geometryType", GeometryType);
					Entry.SetStringField("issue", "MissingOrEmptyMeshFallback");
					MissingFallbacks.AddObject(Entry);
				}
			}
		}
	}

	if (!bHasAnyFallback)
	{
		StrandsOnlyGrooms += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedGrooms", InspectedGrooms);
Report.SetNumberField("strandsOnlyGrooms", StrandsOnlyGrooms);
Report.SetNumberField("brokenFallbackCount", MissingFallbacks.Num());
Report.SetArrayField("missingFallbacks", MissingFallbacks);

if (MissingFallbacks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Groom fallback audit found {} LOD slots referencing empty Cards or Meshes geometry.", MissingFallbacks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} grooms ({} strands-only) with valid Cards and Meshes fallback data.", InspectedGrooms, StrandsOnlyGrooms);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
