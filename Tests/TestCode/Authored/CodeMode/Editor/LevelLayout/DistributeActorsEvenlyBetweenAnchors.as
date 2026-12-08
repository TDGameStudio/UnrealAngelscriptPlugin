/**
 * @version v1
 * @summary Distributes selected actors evenly along their dominant spread axis between the two outermost endpoint anchors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * distribute-actors-evenly-between-anchors
 */
/**
 * @begin distribute-actors-evenly-between-anchors
 * @summary Sorts selected actors along the axis of widest spread and linearly interpolates intermediate positions between the two extreme actors.
 * @topic CodeMode
 */

TArray<AActor> Selected = CodeMode::Editor::GetSelectedActors();
FJsonObject Report;

if (Selected.Num() < 3)
{
	UE_LOGFMT(LogAngelscript, Warning, "Select at least three actors to distribute evenly between anchors.");
	Report.SetNumberField("selectedCount", Selected.Num());
	Report.SetNumberField("distributedCount", 0);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
else
{
	FVector MinBounds = Selected[0].GetActorLocation();
	FVector MaxBounds = MinBounds;
	for (int32 Index = 1; Index < Selected.Num(); ++Index)
	{
		if (Selected[Index] == nullptr)
		{
			continue;
		}
		FVector Loc = Selected[Index].GetActorLocation();
		MinBounds.X = FMath::Min(MinBounds.X, Loc.X);
		MinBounds.Y = FMath::Min(MinBounds.Y, Loc.Y);
		MinBounds.Z = FMath::Min(MinBounds.Z, Loc.Z);
		MaxBounds.X = FMath::Max(MaxBounds.X, Loc.X);
		MaxBounds.Y = FMath::Max(MaxBounds.Y, Loc.Y);
		MaxBounds.Z = FMath::Max(MaxBounds.Z, Loc.Z);
	}

	FVector Span = MaxBounds - MinBounds;
	int32 DominantAxis = 0;
	FString AxisLabel = "X";
	if (Span.Y >= Span.X && Span.Y >= Span.Z)
	{
		DominantAxis = 1;
		AxisLabel = "Y";
	}
	else if (Span.Z > Span.X && Span.Z > Span.Y)
	{
		DominantAxis = 2;
		AxisLabel = "Z";
	}

	TArray<AActor> Ordered;
	for (int32 Index = 0; Index < Selected.Num(); ++Index)
	{
		if (Selected[Index] != nullptr)
		{
			Ordered.Add(Selected[Index]);
		}
	}

	for (int32 Outer = 0; Outer < Ordered.Num() - 1; ++Outer)
	{
		for (int32 Inner = 0; Inner < Ordered.Num() - 1 - Outer; ++Inner)
		{
			FVector LocA = Ordered[Inner].GetActorLocation();
			FVector LocB = Ordered[Inner + 1].GetActorLocation();
			float64 ValA = DominantAxis == 0 ? LocA.X : (DominantAxis == 1 ? LocA.Y : LocA.Z);
			float64 ValB = DominantAxis == 0 ? LocB.X : (DominantAxis == 1 ? LocB.Y : LocB.Z);
			if (ValA > ValB)
			{
				AActor Temp = Ordered[Inner];
				Ordered[Inner] = Ordered[Inner + 1];
				Ordered[Inner + 1] = Temp;
			}
		}
	}

	FVector StartPos = Ordered[0].GetActorLocation();
	FVector EndPos = Ordered[Ordered.Num() - 1].GetActorLocation();
	int32 Steps = Ordered.Num() - 1;
	int32 MovedCount = 0;

	for (int32 Index = 1; Index < Ordered.Num() - 1; ++Index)
	{
		float64 Alpha = float64(Index) / float64(Steps);
		FVector TargetPos = FMath::Lerp(StartPos, EndPos, Alpha);
		Ordered[Index].Modify();
		{ USceneComponent _Root = Ordered[Index].GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(TargetPos, false, _Sweep, true); } }
		MovedCount += 1;
	}

	Report.SetStringField("dominantAxis", AxisLabel);
	Report.SetStringField("startAnchor", Ordered[0].GetActorNameOrLabel());
	Report.SetStringField("endAnchor", Ordered[Ordered.Num() - 1].GetActorNameOrLabel());
	Report.SetNumberField("distributedCount", MovedCount);

	UE_LOGFMT(LogAngelscript, Log, "Distributed {} actors evenly along the {} axis between endpoints.", MovedCount, AxisLabel);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
