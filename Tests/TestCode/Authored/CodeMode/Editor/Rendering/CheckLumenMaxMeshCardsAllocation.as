/**
 * @version v1
 * @summary Audits MaxLumenMeshCards budgets on static meshes to prevent Surface Cache atlas waste on tiny props and under-coverage on complex architecture.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-lumen-max-mesh-cards-allocation
 */
/**
 * @begin check-lumen-max-mesh-cards-allocation
 * @summary Inspects UStaticMesh MaxLumenMeshCards against bounding radius to flag tiny props with excessive card limits and large structures with too few.
 * @topic CodeMode
 */
float32 TinyPropRadiusCm = 35.0f;
int32 MaxCardsForTinyProp = 6;
float32 LargeStructureRadiusCm = 600.0f;
int32 MinCardsForLargeStructure = 12;

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StaticMesh")), MeshAssets);

FJsonArray OverallocatedProps;
FJsonArray UnderallocatedStructures;
int32 InspectedCount = 0;
int32 TotalCardBudget = 0;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", MeshAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UStaticMesh StaticMesh = Cast<UStaticMesh>(MeshAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	int32 MaxCards = MeshAudit::GetMaxLumenMeshCards(StaticMesh);
	float32 RadiusCm = StaticMesh.GetBounds().SphereRadius;
	TotalCardBudget += MaxCards;

	if (RadiusCm > 0.0f && RadiusCm <= TinyPropRadiusCm && MaxCards > MaxCardsForTinyProp)
	{
		FJsonObject Entry;
		Entry.SetStringField("meshPath", StaticMesh.GetPathName());
		Entry.SetNumberField("boundsRadiusCm", RadiusCm);
		Entry.SetNumberField("maxLumenMeshCards", MaxCards);
		OverallocatedProps.AddObject(Entry);
	}
	else if (RadiusCm >= LargeStructureRadiusCm && MaxCards < MinCardsForLargeStructure)
	{
		FJsonObject Entry;
		Entry.SetStringField("meshPath", StaticMesh.GetPathName());
		Entry.SetNumberField("boundsRadiusCm", RadiusCm);
		Entry.SetNumberField("maxLumenMeshCards", MaxCards);
		UnderallocatedStructures.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedStaticMeshes", InspectedCount);
Report.SetNumberField("aggregateMaxCardBudget", TotalCardBudget);
Report.SetNumberField("overallocatedPropCount", OverallocatedProps.Num());
Report.SetNumberField("underallocatedStructureCount", UnderallocatedStructures.Num());
Report.SetArrayField("overallocatedProps", OverallocatedProps);
Report.SetArrayField("underallocatedStructures", UnderallocatedStructures);

if (OverallocatedProps.Num() > 0 || UnderallocatedStructures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Lumen card audit found {} overallocated tiny props and {} underallocated structures.", OverallocatedProps.Num(), UnderallocatedStructures.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} static meshes fit Lumen MaxLumenMeshCards allocation budgets.", InspectedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
