/**
 * @version v1
 * @summary Validate NS_, NE_, and LS_ naming prefixes for NiagaraSystem, NiagaraEmitter, and LevelSequence assets across VFX and Cinematics folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-niagara-and-level-sequence-naming
 */
/**
 * @begin check-niagara-and-level-sequence-naming
 * @summary Query NiagaraSystem, NiagaraEmitter, and LevelSequence assets and report any missing NS_, NE_, or LS_ prefixes.
 * @topic CodeMode
 */
FTopLevelAssetPath NiagaraSystemPath("/Script/Niagara.NiagaraSystem");
FTopLevelAssetPath NiagaraEmitterPath("/Script/Niagara.NiagaraEmitter");
FTopLevelAssetPath LevelSequencePath("/Script/LevelSequence.LevelSequence");

FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(n"/Game/VFX");
Filter.PackagePaths.Add(n"/Game/Cinematics");
Filter.ClassPaths.Add(NiagaraSystemPath);
Filter.ClassPaths.Add(NiagaraEmitterPath);
Filter.ClassPaths.Add(LevelSequencePath);

TArray<FAssetData> Assets;
IAssetRegistry::GetAssets(Filter, Assets, true);

FJsonArray Violations;
int32 CompliantCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	FString Name = f"{Asset.AssetName}";
	FString RequiredPrefix = "NS_";

	if (Asset.AssetClassPath == NiagaraEmitterPath)
	{
		RequiredPrefix = "NE_";
	}
	else if (Asset.AssetClassPath == LevelSequencePath)
	{
		RequiredPrefix = "LS_";
	}

	if (Name.StartsWith(RequiredPrefix))
	{
		CompliantCount += 1;
	}
	else
	{
		FJsonObject Item;
		Item.SetStringField("objectPath", Asset.GetObjectPathString());
		Item.SetStringField("requiredPrefix", RequiredPrefix);
		Item.SetStringField("assetClass", Asset.AssetClassPath.ToString());
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", Assets.Num());
Report.SetNumberField("compliantCount", CompliantCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

Log(f"VFX and Cinematics prefix audit: {CompliantCount} valid, {Violations.Num()} non-compliant.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
