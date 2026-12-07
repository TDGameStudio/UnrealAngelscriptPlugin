/**
 * @version v1
 * @summary Detects shader permutation explosions by counting static switch parameters on master materials and active switch combinations across instances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * detect-static-switch-permutation-explosion
 */
/**
 * @begin detect-static-switch-permutation-explosion
 * @summary Counts static switch and static component mask nodes per UMaterial to compute theoretical 2^N permutation counts and flag bloated masters.
 * @topic CodeMode
 */
int32 MaxSafeStaticSwitches = 8;
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"Material"), Materials);

FJsonArray PermutationBombs;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Materials.Num(); ++Index)
{
	FString PackageStr = f"{Materials[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterial Material = Cast<UMaterial>(Materials[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FMaterialPermutationReport PermReport = MaterialAudit::AnalyzeStaticSwitchPermutations(Material);
	int32 SwitchCount = PermReport.StaticSwitchParameterCount + PermReport.StaticComponentMaskCount;

	if (SwitchCount > MaxSafeStaticSwitches)
	{
		int32 ClampedExponent = FMath::Min(SwitchCount, 24);
		int32 TheoreticalPermutations = 1 << ClampedExponent;

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("staticSwitchCount", PermReport.StaticSwitchParameterCount);
		Entry.SetNumberField("staticMaskCount", PermReport.StaticComponentMaskCount);
		Entry.SetNumberField("theoreticalPermutations", TheoreticalPermutations);
		Entry.SetNumberField("compiledShaderMaps", PermReport.ActiveShaderMapCount);
		PermutationBombs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("maxSafeStaticSwitches", MaxSafeStaticSwitches);
Report.SetNumberField("auditedMasters", AuditedCount);
Report.SetNumberField("flaggedMasters", PermutationBombs.Num());
Report.SetArrayField("permutationBombs", PermutationBombs);

if (PermutationBombs.Num() > 0)
{
	Warning(f"Detected {PermutationBombs.Num()} master materials with more than {MaxSafeStaticSwitches} static switches risking shader permutation explosion.");
}
else
{
	Log(f"All {AuditedCount} master materials stay within {MaxSafeStaticSwitches} static switches.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
