/**
 * @version v1
 * @summary Detects heavy asset literals baked directly into K2Node default object pins instead of soft object references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-hard-object-reference-literals-in-nodes
 */
/**
 * @begin detect-hard-object-reference-literals-in-nodes
 * @summary Scans K2Node default object pin literals for StaticMesh, SkeletalMesh, SoundWave, and NiagaraSystem hard references.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

TArray<FString> HeavyAssetClasses;
HeavyAssetClasses.Add("StaticMesh");
HeavyAssetClasses.Add("SkeletalMesh");
HeavyAssetClasses.Add("SoundWave");
HeavyAssetClasses.Add("SoundCue");
HeavyAssetClasses.Add("NiagaraSystem");
HeavyAssetClasses.Add("Texture2D");

FJsonArray HardPinLiterals;
int32 AuditedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintPinObjectRef> PinRefs = BlueprintAudit::GetDefaultObjectPinReferences(PackagePath);

	for (int32 RefIdx = 0; RefIdx < PinRefs.Num(); ++RefIdx)
	{
		FBlueprintPinObjectRef PinRef = PinRefs[RefIdx];
		if (PinRef.bIsSoftReference || !HeavyAssetClasses.Contains(PinRef.ReferencedAssetClass))
		{
			continue;
		}

		FJsonObject Finding;
		Finding.SetStringField("package", PackagePath);
		Finding.SetStringField("graph", PinRef.GraphName);
		Finding.SetStringField("nodeTitle", PinRef.NodeTitle);
		Finding.SetStringField("pinName", PinRef.PinName);
		Finding.SetStringField("referencedAssetClass", PinRef.ReferencedAssetClass);
		Finding.SetStringField("referencedAssetPath", PinRef.ReferencedAssetPath);
		HardPinLiterals.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("hardPinLiteralCount", HardPinLiterals.Num());
Report.SetArrayField("hardPinLiterals", HardPinLiterals);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints and detected {} heavy hard-referenced asset literals on K2Node pins.", AuditedBlueprints, HardPinLiterals.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
