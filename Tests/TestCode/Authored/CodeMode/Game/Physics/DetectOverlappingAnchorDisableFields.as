/**
 * @version v1
 * @summary Detects spatially overlapping Chaos FieldSystem actors whose volumes collide and risk conflicting anchor versus strain field evaluation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-overlapping-anchor-and-disable-field-volumes
 */
/**
 * @begin detect-overlapping-anchor-and-disable-field-volumes
 * @summary Compares bounding boxes across all active UFieldSystemComponent actors to report pairwise spatial overlaps between field volumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for overlapping FieldSystem volume detection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

TArray<FString> FieldNames;
TArray<FVector> FieldOrigins;
TArray<FVector> FieldExtents;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UFieldSystemComponent> FieldComps;
	Actor.GetComponentsByClass(FieldComps);
	for (int32 CompIdx = 0; CompIdx < FieldComps.Num(); ++CompIdx)
	{
		UFieldSystemComponent FieldComp = FieldComps[CompIdx];
		if (FieldComp == nullptr)
		{
			continue;
		}

		FieldNames.Add(FString::Format("{}:{}", Actor.GetActorNameOrLabel(), FieldComp.GetName()));
		FieldOrigins.Add(FieldComp.GetBoundsOrigin());
		FieldExtents.Add(FieldComp.GetBoundsExtent());
	}
}

int32 OverlapPairs = 0;
FJsonArray Pairs;

for (int32 I = 0; I < FieldOrigins.Num(); ++I)
{
	for (int32 J = I + 1; J < FieldOrigins.Num(); ++J)
	{
		FVector Delta = FieldOrigins[I] - FieldOrigins[J];
		FVector SumExtent = FieldExtents[I] + FieldExtents[J];
		bool bOverlapX = FMath::Abs(Delta.X) <= SumExtent.X;
		bool bOverlapY = FMath::Abs(Delta.Y) <= SumExtent.Y;
		bool bOverlapZ = FMath::Abs(Delta.Z) <= SumExtent.Z;

		if (bOverlapX && bOverlapY && bOverlapZ)
		{
			OverlapPairs++;
			FJsonObject Pair;
			Pair.SetStringField("fieldA", FieldNames[I]);
			Pair.SetStringField("fieldB", FieldNames[J]);
			Pair.SetNumberField("centerDistanceCm", Delta.Size());
			Pairs.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalFieldVolumes", FieldOrigins.Num());
Report.SetNumberField("overlappingPairs", OverlapPairs);
Report.SetArrayField("pairs", Pairs);

if (OverlapPairs > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} overlapping FieldSystem volume pairs across {} field components.", OverlapPairs, FieldOrigins.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No overlapping FieldSystem volumes detected across {} components.", FieldOrigins.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
