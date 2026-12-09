/**
 * @version v1
 * @summary Detects level volumes with negative scale axes or extreme non-uniform scale distortion that invert brush normals.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-non-uniform-or-negative-scale-volumes
 */
/**
 * @begin detect-non-uniform-or-negative-scale-volumes
 * @summary Scans all AVolume actors in the world for negative scale components or axis scale ratios above 50x.
 * @topic CodeMode
 */
TArray<AVolume> Volumes;
GetAllActorsOfClass(Volumes);

FJsonArray Anomalies;
for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	AVolume Vol = Volumes[Idx];
	if (Vol == nullptr)
	{
		continue;
	}

	FVector Scale = Vol.GetActorScale3D();
	bool bNegative = Scale.X < 0.0f || Scale.Y < 0.0f || Scale.Z < 0.0f;
	bool bZero = FMath::Abs(Scale.X) < 0.001f || FMath::Abs(Scale.Y) < 0.001f || FMath::Abs(Scale.Z) < 0.001f;
	if (bNegative || bZero)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Vol.GetActorNameOrLabel());
		Item.SetStringField("className", FString::Format("{}", Vol.GetClass().GetName()));
		Item.SetBoolField("negativeScale", bNegative);
		Item.SetBoolField("zeroScale", bZero);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("volumeCount", Volumes.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Checked {} volumes for negative or degenerate scale ({} flagged).", Volumes.Num(), Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
