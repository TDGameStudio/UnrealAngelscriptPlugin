/**
 * @version v1
 * @summary Samples downward traces along tagged ramp actors to flag surface segments exceeding the walkable slope angle.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-steep-slope-nav-hazards-on-ramps
 */
/**
 * @begin detect-steep-slope-nav-hazards-on-ramps
 * @summary Traces five longitudinal sample points along each RampSurface actor and flags normals steeper than 45 degrees.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for ramp slope hazard audit.");
}

TArray<AActor> Ramps;
GetAllActorsOfClassWithTag(FName("RampSurface"), Ramps);

const float64 MinWalkableCosine = 0.7071;
const int32 SampleCount = 5;
int32 SamplesTaken = 0;
int32 SteepSamples = 0;
FJsonArray Hazards;

for (int32 Index = 0; Index < Ramps.Num(); ++Index)
{
	AActor Ramp = Ramps[Index];
	if (Ramp == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Ramp.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	FVector Origin = Prims[0].GetBoundsOrigin();
	FVector Extent = Prims[0].GetBoundsExtent();
	FVector Forward = Ramp.GetActorRotation().Vector().GetSafeNormal();
	float64 Span = Extent.X > Extent.Y ? Extent.X : Extent.Y;

	for (int32 S = 0; S < SampleCount; ++S)
	{
		float64 Alpha = (float64(S) / float64(SampleCount - 1)) * 2.0 - 1.0;
		FVector SampleXY = Origin + Forward * (Alpha * Span * 0.8);
		FVector Start = FVector(SampleXY.X, SampleXY.Y, Origin.Z + Extent.Z + 120.0);
		FVector End = FVector(SampleXY.X, SampleXY.Y, Origin.Z - Extent.Z - 120.0);

		FCollisionQueryParams Params;
		FHitResult Hit;
		if (!World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_WorldStatic, Params))
		{
			continue;
		}

		SamplesTaken += 1;
		float64 UpCosine = (Hit.ImpactNormal.GetSafeNormal()).DotProduct(FVector::UpVector);
		if (UpCosine < MinWalkableCosine)
		{
			SteepSamples += 1;
			FJsonObject Hazard;
			Hazard.SetStringField("ramp", Ramp.GetActorNameOrLabel());
			Hazard.SetNumberField("sampleIndex", S);
			Hazard.SetNumberField("upCosine", UpCosine);
			Hazards.AddObject(Hazard);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("rampsAudited", Ramps.Num());
Report.SetNumberField("samplesTaken", SamplesTaken);
Report.SetNumberField("steepSamples", SteepSamples);
Report.SetArrayField("hazards", Hazards);

UE_LOGFMT(LogAngelscript, Log, "Ramp slope audit sampled {} points across {} ramps: {} exceed 45 degrees.", SamplesTaken, Ramps.Num(), SteepSamples);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
