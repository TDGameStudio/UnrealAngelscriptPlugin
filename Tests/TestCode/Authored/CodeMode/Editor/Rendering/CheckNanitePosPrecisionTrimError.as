/**
 * @version v1
 * @summary Audits Nanite PositionPrecision and TrimRelativeError settings to prevent streaming cluster bloat and quantization cracks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-nanite-pos-precision-trim-error
 */
/**
 * @begin check-nanite-pos-precision-trim-error
 * @summary Inspects FMeshNaniteSettings PositionPrecision and TrimRelativeError across /Game Nanite meshes and flags extreme manual overrides.
 * @topic CodeMode
 */
int32 ExcessivePrecisionStep = 4;
int32 CoarsePrecisionStep = -4;

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StaticMesh")), MeshAssets);

FJsonArray PrecisionAnomalies;
int32 NaniteMeshCount = 0;
int32 CustomTrimCount = 0;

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

	FMeshNaniteAuditInfo NaniteInfo = MeshAudit::GetNaniteSettings(StaticMesh);
	if (!NaniteInfo.bEnabled)
	{
		continue;
	}

	NaniteMeshCount += 1;
	if (NaniteInfo.TrimRelativeError > 0.0f)
	{
		CustomTrimCount += 1;
	}

	bool bTooFine = NaniteInfo.PositionPrecision >= ExcessivePrecisionStep;
	bool bTooCoarse = NaniteInfo.PositionPrecision <= CoarsePrecisionStep && NaniteInfo.PositionPrecision != -2147483648;
	bool bAggressiveTrim = NaniteInfo.TrimRelativeError > 0.1f;

	if (bTooFine || bTooCoarse || bAggressiveTrim)
	{
		FJsonObject Entry;
		Entry.SetStringField("meshPath", StaticMesh.GetPathName());
		Entry.SetNumberField("positionPrecision", NaniteInfo.PositionPrecision);
		Entry.SetNumberField("trimRelativeError", NaniteInfo.TrimRelativeError);
		Entry.SetNumberField("boundsRadiusCm", StaticMesh.GetBounds().SphereRadius);
		PrecisionAnomalies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("naniteMeshesInspected", NaniteMeshCount);
Report.SetNumberField("meshesWithCustomTrimError", CustomTrimCount);
Report.SetNumberField("precisionAnomalyCount", PrecisionAnomalies.Num());
Report.SetArrayField("precisionAnomalies", PrecisionAnomalies);

if (PrecisionAnomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Nanite meshes with extreme PositionPrecision or TrimRelativeError overrides.", PrecisionAnomalies.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Nanite meshes use healthy PositionPrecision and TrimRelativeError settings.", NaniteMeshCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
