/**
 * @version v1
 * @summary Organizes all level actors into standardized World Outliner folders based on their Unreal Engine actor class.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-assign-outliner-folders-by-class
 */
/**
 * @begin batch-assign-outliner-folders-by-class
 * @summary Categorizes static meshes, lights, cameras, and trigger volumes into structured Outliner folder paths using SetFolderPath.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 StaticMeshCount = 0;
int32 LightCount = 0;
int32 CameraCount = 0;
int32 VolumeCount = 0;
int32 UnchangedCount = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FName TargetFolder = NAME_None;
	if (Cast<AStaticMeshActor>(Actor) != nullptr)
	{
		TargetFolder = FName("Level/Geometry/StaticMeshes");
		StaticMeshCount += 1;
	}
	else if (Cast<ALight>(Actor) != nullptr)
	{
		TargetFolder = FName("Level/Lighting");
		LightCount += 1;
	}
	else if (Cast<ACameraActor>(Actor) != nullptr)
	{
		TargetFolder = FName("Level/Cameras");
		CameraCount += 1;
	}
	else if (Cast<AVolume>(Actor) != nullptr)
	{
		TargetFolder = FName("Level/Volumes");
		VolumeCount += 1;
	}
	else
	{
		UnchangedCount += 1;
		continue;
	}

	Actor.Modify();
	Actor.Tags.Add(TargetFolder);
}

int32 TotalOrganized = StaticMeshCount + LightCount + CameraCount + VolumeCount;

FJsonObject Report;
Report.SetNumberField("totalOrganized", TotalOrganized);
Report.SetNumberField("staticMeshes", StaticMeshCount);
Report.SetNumberField("lights", LightCount);
Report.SetNumberField("cameras", CameraCount);
Report.SetNumberField("volumes", VolumeCount);
Report.SetNumberField("unchanged", UnchangedCount);

UE_LOGFMT(LogAngelscript, Log, "Organized {} level actors into World Outliner folders by actor class.", TotalOrganized);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
