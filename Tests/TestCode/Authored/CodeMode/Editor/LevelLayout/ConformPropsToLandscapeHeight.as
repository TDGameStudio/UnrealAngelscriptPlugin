/**
 * @version v1
 * @summary Conforms tagged terrain props to the active landscape surface elevation with a configurable embed depth.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * conform-props-to-landscape-height
 */
/**
 * @begin conform-props-to-landscape-height
 * @summary Queries ALandscapeProxy::GetHeightAtLocation for each TerrainProp actor and embeds it slightly into the terrain to prevent floating edges.
 * @topic CodeMode
 */
TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);

TArray<AActor> TerrainProps;
GetAllActorsOfClassWithTag(n"TerrainProp", TerrainProps);

float64 EmbedDepthCm = 4.0;
int32 ConformedCount = 0;
int32 OutOfBoundsCount = 0;
FJsonArray UpdatedProps;

if (Landscapes.Num() == 0)
{
	Warning("No ALandscapeProxy found in the current world; skipping landscape height conform.");
}
else
{
	ALandscapeProxy PrimaryLandscape = Landscapes[0];
	for (int32 Index = 0; Index < TerrainProps.Num(); ++Index)
	{
		AActor Prop = TerrainProps[Index];
		if (Prop == nullptr || PrimaryLandscape == nullptr)
		{
			continue;
		}

		FVector Location = Prop.GetActorLocation();
		TOptional<float32> SampledHeight = PrimaryLandscape.GetHeightAtLocation(Location);
		if (!SampledHeight.IsSet())
		{
			OutOfBoundsCount += 1;
			continue;
		}

		float64 TargetZ = SampledHeight.GetValue() - EmbedDepthCm;
		FVector AdjustedLocation(Location.X, Location.Y, TargetZ);
		Prop.Modify();
		Prop.SetActorLocation(AdjustedLocation);
		ConformedCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("actor", Prop.GetActorNameOrLabel());
		Entry.SetNumberField("previousZ", Location.Z);
		Entry.SetNumberField("conformedZ", TargetZ);
		UpdatedProps.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("landscapeCount", Landscapes.Num());
Report.SetNumberField("propCount", TerrainProps.Num());
Report.SetNumberField("conformedCount", ConformedCount);
Report.SetNumberField("outOfBoundsCount", OutOfBoundsCount);
Report.SetNumberField("embedDepthCm", EmbedDepthCm);
Report.SetArrayField("updatedProps", UpdatedProps);

Log(f"Conformed {ConformedCount} terrain props to landscape height ({OutOfBoundsCount} outside landscape bounds).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
