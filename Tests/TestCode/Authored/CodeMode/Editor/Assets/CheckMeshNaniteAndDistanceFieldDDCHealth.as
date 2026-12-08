/**
 * @version v1
 * @summary Verifies DDC key availability for Nanite assemblies and Mesh Distance Field builds on hero static meshes to detect post-upgrade invalidation cascades.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DerivedDataCache
 *
 * check-mesh-nanite-and-distance-field-ddc-health
 */
/**
 * @begin check-mesh-nanite-and-distance-field-ddc-health
 * @summary Probes Nanite cluster DDC keys and Mesh Distance Field DDC keys for /Game/Environment static meshes and flags cold builds likely to block level loading.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

FJsonArray ColdMeshEntries;
int32 AuditedMeshes = 0;
int32 ColdNaniteCount = 0;
int32 ColdDistanceFieldCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("StaticMesh"))
	{
		continue;
	}

	UStaticMesh Mesh = cast<UStaticMesh>(Assets[Index].GetAsset());
	if (Mesh == nullptr)
	{
		continue;
	}
	AuditedMeshes += 1;

	bool bNaniteWarm = true;
	bool bDFWarm = true;

	if (Mesh.IsNaniteEnabled())
	{
		FString NaniteKey;
		if (DDCAudit::GetStaticMeshNaniteDDCKey(Mesh, NaniteKey))
		{
			bNaniteWarm = DDCAudit::CachedDataProbablyExists(NaniteKey);
		}
	}

	if (Mesh.bGenerateMeshDistanceField)
	{
		FString DFKey;
		if (DDCAudit::GetStaticMeshDistanceFieldDDCKey(Mesh, DFKey))
		{
			bDFWarm = DDCAudit::CachedDataProbablyExists(DFKey);
		}
	}

	if (!bNaniteWarm)
	{
		ColdNaniteCount += 1;
	}
	if (!bDFWarm)
	{
		ColdDistanceFieldCount += 1;
	}

	if (!bNaniteWarm || !bDFWarm)
	{
		FJsonObject Item;
		Item.SetStringField("meshPath", Mesh.GetPathName());
		Item.SetBoolField("naniteWarm", bNaniteWarm);
		Item.SetBoolField("distanceFieldWarm", bDFWarm);
		ColdMeshEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedStaticMeshes", AuditedMeshes);
Report.SetNumberField("coldNaniteBuilds", ColdNaniteCount);
Report.SetNumberField("coldDistanceFieldBuilds", ColdDistanceFieldCount);
Report.SetNumberField("affectedMeshCount", ColdMeshEntries.Num());
Report.SetArrayField("affectedMeshes", ColdMeshEntries);

if (ColdMeshEntries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "StaticMesh DDC audit found {} cold Nanite builds and {} cold Distance Field builds.", ColdNaniteCount, ColdDistanceFieldCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} environment static meshes have warm Nanite and Distance Field DDC entries.", AuditedMeshes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
