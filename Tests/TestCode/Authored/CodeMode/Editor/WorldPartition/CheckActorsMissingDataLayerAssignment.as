/**
 * @version v1
 * @summary Checks loaded scene actors that are not assigned to any DataLayer tag group in an open-world map.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actors-missing-data-layer
 */
/**
 * @begin check-actors-missing-data-layer
 * @summary Iterates loaded AStaticMeshActor instances and checks for DataLayer:* tags to report uncategorized actors.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for DataLayer assignment check.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray UnassignedActors;
int32 AssignedCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	bool bHasLayerTag = false;
	for (int32 TagIdx = 0; TagIdx < Actor.Tags.Num(); ++TagIdx)
	{
		if (Actor.Tags[TagIdx].ToString().StartsWith("DataLayer:"))
		{
			bHasLayerTag = true;
			break;
		}
	}

	if (bHasLayerTag)
	{
		AssignedCount += 1;
	}
	else
	{
		UnassignedActors.AddString(Actor.GetActorNameOrLabel());
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("totalStaticMeshActors", MeshActors.Num());
Report.SetNumberField("assignedCount", AssignedCount);
Report.SetNumberField("unassignedCount", UnassignedActors.Num());
Report.SetArrayField("unassignedActors", UnassignedActors);

UE_LOGFMT(LogAngelscript, Log, "Checked {} StaticMeshActors: {} assigned to DataLayers, {} unassigned.", MeshActors.Num(), AssignedCount, UnassignedActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
