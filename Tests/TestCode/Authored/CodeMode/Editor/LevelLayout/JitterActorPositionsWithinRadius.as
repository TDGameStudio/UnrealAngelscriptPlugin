/**
 * @version v1
 * @summary Applies deterministic horizontal XY jitter within a bounded disc to tagged clutter props to break up grid regularity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * jitter-actor-positions-within-radius
 */
/**
 * @begin jitter-actor-positions-within-radius
 * @summary Offsets each ClutterProp actor by a random polar displacement inside a 35 cm radius while keeping elevation fixed.
 * @topic CodeMode
 */
TArray<AActor> ClutterProps;
GetAllActorsOfClassWithTag(FName("ClutterProp"), ClutterProps);

int32 Seed = 4096;
float32 MaxRadiusCm = 35.0f;
FRandomStream Stream(Seed);

int32 JitteredCount = 0;
float64 TotalDisplacementCm = 0.0;

for (int32 Index = 0; Index < ClutterProps.Num(); ++Index)
{
	AActor Prop = ClutterProps[Index];
	if (Prop == nullptr)
	{
		continue;
	}

	float64 AngleRad = Stream.RandRange(float64(0.0f), float64(6.2831853f));
	float64 Radius = FMath::Sqrt(Stream.GetFraction()) * MaxRadiusCm;
	FVector Offset(FMath::Cos(AngleRad) * Radius, FMath::Sin(AngleRad) * Radius, 0.0);

	FVector OldLoc = Prop.GetActorLocation();
	FVector NewLoc = OldLoc + Offset;

	Prop.Modify();
	{ USceneComponent _Root = Prop.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(NewLoc, false, _Sweep, true); } }
	JitteredCount += 1;
	TotalDisplacementCm += Radius;
}

float64 AverageShiftCm = JitteredCount > 0 ? (TotalDisplacementCm / float64(JitteredCount)) : 0.0;

FJsonObject Report;
Report.SetNumberField("seed", Seed);
Report.SetNumberField("maxRadiusCm", MaxRadiusCm);
Report.SetNumberField("jitteredCount", JitteredCount);
Report.SetNumberField("averageShiftCm", AverageShiftCm);

UE_LOGFMT(LogAngelscript, Log, "Applied XY jitter to {} clutter props (average shift {} cm).", JitteredCount, AverageShiftCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
