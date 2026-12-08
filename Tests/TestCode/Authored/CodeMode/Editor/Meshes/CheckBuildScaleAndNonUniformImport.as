/**
 * @version v1
 * @summary Detects static meshes with baked negative or non-uniform BuildScale3D transforms in SourceModel(0) that corrupt physics cooking and Lumen surface cards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-build-scale-and-non-uniform-import
 */
/**
 * @begin check-build-scale-and-non-uniform-import
 * @summary Inspects FMeshBuildSettings::BuildScale3D across static meshes for negative axes, extreme scale multipliers, or non-uniform axis ratios.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Offenders;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr || StaticMesh.GetNumSourceModels() == 0)
	{
		continue;
	}

	AuditedCount += 1;
	FVector BuildScale = StaticMesh.GetSourceModel(0).BuildSettings.BuildScale3D;

	bool bHasNegative = BuildScale.X < 0.0 || BuildScale.Y < 0.0 || BuildScale.Z < 0.0;
	float AbsX = FMath::Abs(BuildScale.X);
	float AbsY = FMath::Abs(BuildScale.Y);
	float AbsZ = FMath::Abs(BuildScale.Z);
	float MaxAxis = FMath::Max(AbsX, FMath::Max(AbsY, AbsZ));
	float MinAxis = FMath::Min(AbsX, FMath::Min(AbsY, AbsZ));
	bool bNonUniform = MinAxis <= 0.0001 || (MaxAxis / MinAxis) > 1.05;
	bool bExtremeScale = MaxAxis > 10.0 || MinAxis < 0.1;

	if (bHasNegative || bNonUniform || bExtremeScale)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetStringField("buildScale3D", FString::Format("({}, {}, {})", BuildScale.X, BuildScale.Y, BuildScale.Z));
		Item.SetBoolField("hasNegativeAxis", bHasNegative);
		Item.SetBoolField("isNonUniform", bNonUniform);
		Item.SetBoolField("isExtremeScale", bExtremeScale);
		Offenders.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Audited {} static mesh BuildScale3D transforms; flagged {} negative, non-uniform, or extreme import scales.", AuditedCount, Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
