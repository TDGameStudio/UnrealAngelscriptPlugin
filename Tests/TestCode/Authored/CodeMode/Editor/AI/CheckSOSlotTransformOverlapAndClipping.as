/**
 * @version v1
 * @summary Audits USmartObjectDefinition slot transforms for pairwise agent-radius overlaps and negative-Z ground clipping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjectInspect
 *
 * check-so-slot-transform-overlap-and-clipping
 */
/**
 * @begin check-so-slot-transform-overlap-and-clipping
 * @summary Inspects FSmartObjectSlotDefinition offsets across all USmartObjectDefinition assets under /Game to flag slots closer than 65cm or sunken below -5cm Z.
 * @topic CodeMode
 */
float32 MinSlotSeparationCm = 65.0f;
float32 MinAllowedSlotZCm = -5.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedDefs = 0;
int32 OverlapPairCount = 0;
int32 GroundClipCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("SmartObjectDefinition"))
	{
		continue;
	}

	USmartObjectDefinition Def = Cast<USmartObjectDefinition>(Assets[Index].GetAsset());
	if (Def == nullptr)
	{
		continue;
	}

	ScannedDefs += 1;
	TArray<FVector> SlotOffsets;
	SmartObjectAudit::GetSlotLocalOffsets(Def, SlotOffsets);

	for (int32 SIdx = 0; SIdx < SlotOffsets.Num(); ++SIdx)
	{
		if (SlotOffsets[SIdx].Z < MinAllowedSlotZCm)
		{
			GroundClipCount += 1;
			FJsonObject Item;
			Item.SetStringField("definitionPath", Def.GetPathName());
			Item.SetNumberField("slotIndex", SIdx);
			Item.SetNumberField("offsetZ", SlotOffsets[SIdx].Z);
			Item.SetStringField("issue", "GroundClippingNegativeZ");
			Issues.AddObject(Item);
		}

		for (int32 OtherIdx = SIdx + 1; OtherIdx < SlotOffsets.Num(); ++OtherIdx)
		{
			float32 Dist = SlotOffsets[SIdx].Distance(SlotOffsets[OtherIdx]);
			if (Dist < MinSlotSeparationCm)
			{
				OverlapPairCount += 1;
				FJsonObject Item;
				Item.SetStringField("definitionPath", Def.GetPathName());
				Item.SetNumberField("slotIndexA", SIdx);
				Item.SetNumberField("slotIndexB", OtherIdx);
				Item.SetNumberField("distanceCm", Dist);
				Item.SetStringField("issue", "SlotTransformOverlap");
				Issues.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDefinitions", ScannedDefs);
Report.SetNumberField("minSlotSeparationCm", MinSlotSeparationCm);
Report.SetNumberField("minAllowedSlotZCm", MinAllowedSlotZCm);
Report.SetNumberField("overlapPairCount", OverlapPairCount);
Report.SetNumberField("groundClipCount", GroundClipCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} overlapping SmartObject slot pairs and {} ground-clipped slots across {} definitions.", OverlapPairCount, GroundClipCount, ScannedDefs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} USmartObjectDefinition assets have clean slot spacing and non-clipping Z offsets.", ScannedDefs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
