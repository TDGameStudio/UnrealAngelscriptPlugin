/**
 * @version v1
 * @summary Audits ULevel MapBuildDataRegistry entries to detect unbuilt static meshes and stale lighting GUIDs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LightingBake
 *
 * check-unbuilt-lighting-build-data
 */
/**
 * @begin check-unbuilt-lighting-build-data
 * @summary Cross-checks static primitive MapBuildDataId GUIDs against the persistent level UMapBuildDataRegistry to locate unbuilt lighting objects.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for MapBuildDataRegistry audit.");
}

ULevel PersistentLevel = World.GetPersistentLevel();
UMapBuildDataRegistry BuildData = LightingBake::GetLevelMapBuildData(PersistentLevel);
bool bHasRegistry = BuildData != nullptr;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 StaticActorsTotal = 0;
int32 BuiltCount = 0;
int32 MissingBuildDataCount = 0;
int32 UnbuiltLightCount = LightingBake::GetNumUnbuiltLightingObjects(World);
FJsonArray UnbuiltActors;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.StaticMeshComponent == nullptr)
	{
		continue;
	}
	if (Actor.StaticMeshComponent.Mobility != EComponentMobility::Static)
	{
		continue;
	}

	StaticActorsTotal += 1;
	bool bHasValidLightmap = bHasRegistry && LightingBake::HasValidMeshMapBuildData(BuildData, Actor.StaticMeshComponent);
	if (bHasValidLightmap)
	{
		BuiltCount += 1;
	}
	else
	{
		MissingBuildDataCount += 1;
		if (UnbuiltActors.Num() < 40)
		{
			UnbuiltActors.AddString(Actor.GetActorNameOrLabel());
		}
	}
}

if (MissingBuildDataCount > 0 || UnbuiltLightCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Lighting build data incomplete: {}/{} static meshes missing lightmaps, {} unbuilt objects.", MissingBuildDataCount, StaticActorsTotal, UnbuiltLightCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} static meshes have valid baked MapBuildData entries.", StaticActorsTotal);
}

FJsonObject Report;
Report.SetBoolField("hasMapBuildDataRegistry", bHasRegistry);
Report.SetNumberField("staticActorsTotal", StaticActorsTotal);
Report.SetNumberField("builtCount", BuiltCount);
Report.SetNumberField("missingBuildDataCount", MissingBuildDataCount);
Report.SetNumberField("unbuiltLightingObjectCount", UnbuiltLightCount);
Report.SetArrayField("unbuiltActors", UnbuiltActors);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
