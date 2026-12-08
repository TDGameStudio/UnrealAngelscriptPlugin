/**
 * @version v1
 * @summary Sorts tagged zone actors into NE, NW, SE, and SW World Outliner folders based on their XY world quadrant.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-assign-outliner-folders-by-quad
 */
/**
 * @begin batch-assign-outliner-folders-by-quad
 * @summary Evaluates each ZoneProp actor's XY position relative to the world origin and assigns it to its matching compass quadrant folder.
 * @topic CodeMode
 */
TArray<AActor> ZoneProps;
GetAllActorsOfClassWithTag(FName("ZoneProp"), ZoneProps);

int32 NorthEastCount = 0;
int32 NorthWestCount = 0;
int32 SouthEastCount = 0;
int32 SouthWestCount = 0;

for (int32 Index = 0; Index < ZoneProps.Num(); ++Index)
{
	AActor Prop = ZoneProps[Index];
	if (Prop == nullptr)
	{
		continue;
	}

	FVector Loc = Prop.GetActorLocation();
	FName QuadrantFolder = FName("Zones/NorthEast");

	if (Loc.X >= 0.0 && Loc.Y >= 0.0)
	{
		QuadrantFolder = FName("Zones/NorthEast");
		NorthEastCount += 1;
	}
	else if (Loc.X < 0.0 && Loc.Y >= 0.0)
	{
		QuadrantFolder = FName("Zones/NorthWest");
		NorthWestCount += 1;
	}
	else if (Loc.X >= 0.0 && Loc.Y < 0.0)
	{
		QuadrantFolder = FName("Zones/SouthEast");
		SouthEastCount += 1;
	}
	else
	{
		QuadrantFolder = FName("Zones/SouthWest");
		SouthWestCount += 1;
	}

	Prop.Modify();
	Prop.Tags.Add(QuadrantFolder);
}

FJsonObject Report;
Report.SetNumberField("totalProcessed", ZoneProps.Num());
Report.SetNumberField("northEast", NorthEastCount);
Report.SetNumberField("northWest", NorthWestCount);
Report.SetNumberField("southEast", SouthEastCount);
Report.SetNumberField("southWest", SouthWestCount);

UE_LOGFMT(LogAngelscript, Log, "Assigned {} ZoneProp actors into spatial quadrant folders (NE:{}, NW:{}, SE:{}, SW:{}).", ZoneProps.Num(), NorthEastCount, NorthWestCount, SouthEastCount, SouthWestCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
