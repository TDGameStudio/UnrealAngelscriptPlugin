/**
 * @version v1
 * @summary Audits LightmassImportanceVolume presence and counts active lights placed outside all importance volume bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-lightmass-imp-volume-coverage
 */
/**
 * @begin validate-lightmass-imp-volume-coverage
 * @summary Verifies at least one LightmassImportanceVolume exists and tests each active local light position against importance bounds.
 * @topic CodeMode
 */
TArray<ALightmassImportanceVolume> ImportanceVolumes;
GetAllActorsOfClass(ImportanceVolumes);

TArray<FVector> VolOrigins;
TArray<FVector> VolExtents;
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
	VolOrigins.Add(Origin);
	VolExtents.Add(Extent);
}

TArray<ALight> AllLights;
GetAllActorsOfClass(AllLights);

int32 InsideCount = 0;
int32 OutsideCount = 0;
FJsonArray OutsideLights;

for (int32 LightIdx = 0; LightIdx < AllLights.Num(); ++LightIdx)
{
	ALight LightActor = AllLights[LightIdx];
	if (LightActor == nullptr || LightActor.IsHidden() || Cast<ADirectionalLight>(LightActor) != nullptr || Cast<ASkyLight>(LightActor) != nullptr)
	{
		continue;
	}

	FVector Pos = LightActor.GetActorLocation();
	bool bInsideAny = false;
	for (int32 VolIdx = 0; VolIdx < VolOrigins.Num(); ++VolIdx)
	{
		FVector Delta = Pos - VolOrigins[VolIdx];
		if (FMath::Abs(Delta.X) <= VolExtents[VolIdx].X &&
			FMath::Abs(Delta.Y) <= VolExtents[VolIdx].Y &&
			FMath::Abs(Delta.Z) <= VolExtents[VolIdx].Z)
		{
			bInsideAny = true;
			break;
		}
	}

	if (bInsideAny)
	{
		InsideCount += 1;
	}
	else
	{
		OutsideCount += 1;
		OutsideLights.AddString(LightActor.GetActorNameOrLabel());
	}
}

bool bMissingVolume = ImportanceVolumes.Num() == 0;
if (bMissingVolume)
{
	UE_LOGFMT(LogAngelscript, Warning, "Level contains zero LightmassImportanceVolume actors; indirect lighting cache density may be degraded.");
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Found {} LightmassImportanceVolumes covering {} local lights ({} outside).", ImportanceVolumes.Num(), InsideCount, OutsideCount);
}

FJsonObject Report;
Report.SetNumberField("importanceVolumeCount", ImportanceVolumes.Num());
Report.SetBoolField("missingImportanceVolume", bMissingVolume);
Report.SetNumberField("localLightsInside", InsideCount);
Report.SetNumberField("localLightsOutside", OutsideCount);
Report.SetArrayField("outsideLights", OutsideLights);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
