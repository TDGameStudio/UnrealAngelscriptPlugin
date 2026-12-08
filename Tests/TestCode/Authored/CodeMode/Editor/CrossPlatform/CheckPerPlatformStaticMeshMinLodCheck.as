/**
 * @version v1
 * @summary Validates PerPlatform StaticMesh MinLOD overrides so Mobile and Switch platforms skip dense LOD0 geometry on meshes exceeding 25,000 triangles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-per-platform-static-mesh-min-lod-check
 */
/**
 * @begin check-per-platform-static-mesh-min-lod-check
 * @summary Checks high-poly StaticMeshes under /Game/Environment for MinLOD >= 1 on Mobile and Switch platform groups and sufficient LOD chain depth.
 * @topic CodeMode
 */
TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), MeshAssets, true);

const int32 HighPolyLod0Threshold = 25000;
int32 HighPolyMeshesChecked = 0;
int32 MissingMobileMinLod = 0;
int32 MissingSwitchMinLod = 0;
int32 InsufficientLodChain = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	FAssetData Asset = MeshAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("StaticMesh"))
	{
		continue;
	}

	UStaticMesh Mesh = Cast<UStaticMesh>(Asset.GetAsset());
	if (Mesh == nullptr)
	{
		continue;
	}

	int32 LodCount = Mesh.GetNumLODs();
	int32 Lod0Tris = MeshAudit::GetLodTriangleCount(Mesh, 0);
	if (Lod0Tris <= HighPolyLod0Threshold)
	{
		continue;
	}

	HighPolyMeshesChecked += 1;
	int32 MobileMinLod = PlatformOverrideAudit::GetPerPlatformInt(Mesh, "MinLOD", "Mobile");
	int32 SwitchMinLod = PlatformOverrideAudit::GetPerPlatformInt(Mesh, "MinLOD", "Switch");

	bool bTooFewLods = LodCount < 3;
	bool bBadMobile = MobileMinLod < 1;
	bool bBadSwitch = SwitchMinLod < 1;

	if (bTooFewLods)
	{
		InsufficientLodChain += 1;
	}
	if (bBadMobile)
	{
		MissingMobileMinLod += 1;
	}
	if (bBadSwitch)
	{
		MissingSwitchMinLod += 1;
	}

	if (bTooFewLods || bBadMobile || bBadSwitch)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("lod0Triangles", Lod0Tris);
		Hit.SetNumberField("numLods", LodCount);
		Hit.SetNumberField("mobileMinLod", MobileMinLod);
		Hit.SetNumberField("switchMinLod", SwitchMinLod);
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("highPolyMeshesChecked", HighPolyMeshesChecked);
Report.SetNumberField("missingMobileMinLodCount", MissingMobileMinLod);
Report.SetNumberField("missingSwitchMinLodCount", MissingSwitchMinLod);
Report.SetNumberField("insufficientLodChainCount", InsufficientLodChain);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "StaticMesh MinLOD audit flagged {} high-poly meshes lacking Mobile/Switch MinLOD overrides or adequate LOD chains.", Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "StaticMesh MinLOD audit passed across {} high-poly meshes.", HighPolyMeshesChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
