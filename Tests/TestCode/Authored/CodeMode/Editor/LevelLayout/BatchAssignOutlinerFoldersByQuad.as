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
GetAllActorsOfClassWithTag(n"ZoneProp", ZoneProps);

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
	FName QuadrantFolder = n"Zones/NorthEast";

	if (Loc.X >= 0.0 && Loc.Y >= 0.0)
	{
		QuadrantFolder = n"Zones/NorthEast";
		NorthEastCount += 1;
	}
	else if (Loc.X < 0.0 && Loc.Y >= 0.0)
	{
		QuadrantFolder = n"Zones/NorthWest";
		NorthWestCount += 1;
	}
	else if (Loc.X >= 0.0 && Loc.Y < 0.0)
	{
		QuadrantFolder = n"Zones/SouthEast";
		SouthEastCount += 1;
	}
	else
	{
		QuadrantFolder = n"Zones/SouthWest";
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

Log(f"Assigned {ZoneProps.Num()} ZoneProp actors into spatial quadrant folders (NE:{NorthEastCount}, NW:{NorthWestCount}, SE:{SouthEastCount}, SW:{SouthWestCount}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
