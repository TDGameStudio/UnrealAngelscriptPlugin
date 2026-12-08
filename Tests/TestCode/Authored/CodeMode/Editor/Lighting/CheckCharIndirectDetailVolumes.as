/**
 * @version v1
 * @summary Audits LightmassCharacterIndirectDetailVolume bounds against importance volume coverage and volumetric memory bloat.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-char-indirect-detail-volumes
 */
/**
 * @begin check-char-indirect-detail-volumes
 * @summary Checks each LightmassCharacterIndirectDetailVolume for placement outside LightmassImportanceVolumes and flags oversized detail footprints.
 * @topic CodeMode
 */
TArray<ALightmassCharacterIndirectDetailVolume> DetailVolumes;
GetAllActorsOfClass(DetailVolumes);

TArray<ALightmassImportanceVolume> ImportanceVolumes;
GetAllActorsOfClass(ImportanceVolumes);

TArray<FVector> ImpOrigins;
TArray<FVector> ImpExtents;
for (int32 Index = 0; Index < ImportanceVolumes.Num(); ++Index)
{
	ALightmassImportanceVolume Vol = ImportanceVolumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}
	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	ImpOrigins.Add(Origin);
	ImpExtents.Add(Extent);
}

const float MaxDetailVolumeCubicMeters = 50000.0f;
int32 OutsideImportanceCount = 0;
int32 OversizedCount = 0;
float TotalDetailCubicMeters = 0.0f;
FJsonArray FlaggedVolumes;

for (int32 Index = 0; Index < DetailVolumes.Num(); ++Index)
{
	ALightmassCharacterIndirectDetailVolume DetailVol = DetailVolumes[Index];
	if (DetailVol == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	DetailVol.GetActorBounds(false, Origin, Extent);
	float CubicMeters = (Extent.X * 0.02f) * (Extent.Y * 0.02f) * (Extent.Z * 0.02f);
	TotalDetailCubicMeters += CubicMeters;

	bool bInsideAnyImportance = false;
	for (int32 ImpIdx = 0; ImpIdx < ImpOrigins.Num(); ++ImpIdx)
	{
		FVector Delta = Origin - ImpOrigins[ImpIdx];
		if (FMath::Abs(Delta.X) <= ImpExtents[ImpIdx].X &&
			FMath::Abs(Delta.Y) <= ImpExtents[ImpIdx].Y &&
			FMath::Abs(Delta.Z) <= ImpExtents[ImpIdx].Z)
		{
			bInsideAnyImportance = true;
			break;
		}
	}

	bool bOversized = CubicMeters > MaxDetailVolumeCubicMeters;
	if (!bInsideAnyImportance)
	{
		OutsideImportanceCount += 1;
	}
	if (bOversized)
	{
		OversizedCount += 1;
	}

	if (!bInsideAnyImportance || bOversized)
	{
		FJsonObject Item;
		Item.SetStringField("volume", DetailVol.GetActorNameOrLabel());
		Item.SetNumberField("cubicMeters", CubicMeters);
		Item.SetBoolField("outsideImportanceVolume", !bInsideAnyImportance);
		Item.SetBoolField("oversized", bOversized);
		FlaggedVolumes.AddObject(Item);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} character indirect detail volumes (total {} m3, {} flagged).", DetailVolumes.Num(), TotalDetailCubicMeters, FlaggedVolumes.Num());

FJsonObject Report;
Report.SetNumberField("detailVolumeCount", DetailVolumes.Num());
Report.SetNumberField("totalDetailCubicMeters", TotalDetailCubicMeters);
Report.SetNumberField("outsideImportanceCount", OutsideImportanceCount);
Report.SetNumberField("oversizedCount", OversizedCount);
Report.SetArrayField("flaggedVolumes", FlaggedVolumes);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
