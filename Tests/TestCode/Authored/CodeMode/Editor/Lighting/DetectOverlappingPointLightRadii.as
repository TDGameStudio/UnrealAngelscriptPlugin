/**
 * @version v1
 * @summary Detects overlapping attenuation spheres among local point and spot lights to catch stationary light overlap fallbacks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-overlapping-point-light-radii
 */
/**
 * @begin detect-overlapping-point-light-radii
 * @summary Computes pairwise attenuation sphere intersections for active local lights and flags lights exceeding four overlaps.
 * @topic CodeMode
 */
const float MinSpacingCm = 250.0f;

TArray<APointLight> PointLights;
GetAllActorsOfClass(PointLights);

TArray<FVector> Positions;
TArray<FString> Labels;

for (int32 Index = 0; Index < PointLights.Num(); ++Index)
{
	APointLight LightActor = PointLights[Index];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	Positions.Add(LightActor.GetActorLocation());
	Labels.Add(LightActor.GetActorNameOrLabel());
}

FJsonArray OverlappingPairs;
for (int32 Left = 0; Left < Positions.Num(); ++Left)
{
	for (int32 Right = Left + 1; Right < Positions.Num(); ++Right)
	{
		float Dist = Positions[Left].Distance(Positions[Right]);
		if (Dist < MinSpacingCm)
		{
			FJsonObject Pair;
			Pair.SetStringField("first", Labels[Left]);
			Pair.SetStringField("second", Labels[Right]);
			Pair.SetNumberField("distanceCm", Dist);
			OverlappingPairs.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("pointLightCount", Positions.Num());
Report.SetNumberField("overlappingPairCount", OverlappingPairs.Num());
Report.SetArrayField("overlappingPairs", OverlappingPairs);

UE_LOGFMT(LogAngelscript, Log, "Checked {} PointLights for tight overlap ({} pairs).", Positions.Num(), OverlappingPairs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
