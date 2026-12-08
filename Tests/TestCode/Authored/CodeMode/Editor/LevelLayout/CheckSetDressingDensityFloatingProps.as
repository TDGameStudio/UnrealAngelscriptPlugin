/**
 * @version v1
 * @summary Audits SetDressing props for floating vertical gaps above floors and excessive local prop crowding density.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * check-set-dressing-density-floating-props
 */
/**
 * @begin check-set-dressing-density-floating-props
 * @summary Traces downward from each SetDressing actor bounding box bottom to flag floating props and checks pairwise spacing to report overcrowded prop hotspots.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> DressingProps;
GetAllActorsOfClassWithTag(FName("SetDressing"), DressingProps);

float64 MaxAllowedFloatGapCm = 8.0;
float64 CrowdRadiusCm = 120.0;
int32 MaxNeighborsInRadius = 6;

TArray<FVector> PropPositions;
TArray<FString> PropLabels;
int32 FloatingPropCount = 0;
int32 CrowdedPropCount = 0;
FJsonArray FloatingEntries;
FJsonArray CrowdedEntries;

for (int32 Idx = 0; Idx < DressingProps.Num(); ++Idx)
{
	AActor Prop = DressingProps[Idx];
	if (Prop == nullptr || Prop.IsHidden())
	{
		continue;
	}

	FVector BoundsOrigin;
	FVector BoundsExtent;
	Prop.GetActorBounds(true, BoundsOrigin, BoundsExtent);
	PropPositions.Add(BoundsOrigin);
	PropLabels.Add(Prop.GetActorNameOrLabel());

	// Skip ceiling-mounted fixtures from floor-gap check
	if (Prop.ActorHasTag(FName("InteriorCeilingLight")) || Prop.ActorHasTag(FName("WallConduit")))
	{
		continue;
	}

	FVector BottomProbe(BoundsOrigin.X, BoundsOrigin.Y, BoundsOrigin.Z - BoundsExtent.Z + 2.0);
	FVector TraceEnd = BottomProbe - FVector(0.0, 0.0, 120.0);

	TArray<AActor> IgnoreSelf;
	IgnoreSelf.Add(Prop);
	FHitResult FloorHit;
	bool bHit = World.LineTraceSingleByChannel(FloorHit, BottomProbe, TraceEnd, ECollisionChannel::ECC_Visibility);

	float64 GapCm = bHit ? FMath::Max(0.0, FloorHit.Distance - 2.0) : 120.0;
	if (GapCm > MaxAllowedFloatGapCm)
	{
		FloatingPropCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("actor", Prop.GetActorNameOrLabel());
		Entry.SetNumberField("floatGapCm", GapCm);
		Entry.SetBoolField("noSurfaceBelow", !bHit);
		FloatingEntries.AddObject(Entry);
	}
}

// Local density audit across all active SetDressing props
for (int32 I = 0; I < PropPositions.Num(); ++I)
{
	int32 NeighborCount = 0;
	for (int32 J = 0; J < PropPositions.Num(); ++J)
	{
		if (I == J)
		{
			continue;
		}
		if (PropPositions[I].Distance(PropPositions[J]) <= CrowdRadiusCm)
		{
			NeighborCount += 1;
		}
	}

	if (NeighborCount > MaxNeighborsInRadius)
	{
		CrowdedPropCount += 1;
		FJsonObject CrowdEntry;
		CrowdEntry.SetStringField("actor", PropLabels[I]);
		CrowdEntry.SetNumberField("neighborsWithinRadius", NeighborCount);
		CrowdedEntries.AddObject(CrowdEntry);
	}
}

if (FloatingPropCount > 0 || CrowdedPropCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Set-dressing QA flagged {} floating props (> {} cm) and {} overcrowded hotspots.", FloatingPropCount, MaxAllowedFloatGapCm, CrowdedPropCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Set-dressing QA passed for {} props with zero floating or density violations.", PropPositions.Num());
}

FJsonObject Report;
Report.SetNumberField("auditedPropCount", PropPositions.Num());
Report.SetNumberField("floatingPropCount", FloatingPropCount);
Report.SetNumberField("crowdedPropCount", CrowdedPropCount);
Report.SetArrayField("floatingProps", FloatingEntries);
Report.SetArrayField("crowdedProps", CrowdedEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
