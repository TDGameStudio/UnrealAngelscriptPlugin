/**
 * @version v1
 * @summary Audits HLODLayer and bIncludeInHLOD assignments on static mesh actors to catch large architecture missing HLOD or tiny props bloating HLOD builds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-layer-assignments-by-actor-class
 */
/**
 * @begin check-hlod-layer-assignments-by-actor-class
 * @summary Inspects AStaticMeshActor bounds alongside Reflection::GetEditorPropertyText for HLODLayer and bIncludeInHLOD to flag oversized exclusions and tiny prop inclusions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for HLOD assignment audit.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

const float64 LargeStructureRadiusCm = 1200.0;
const float64 SmallPropRadiusCm = 120.0;
FJsonArray LargeMissingHlod;
FJsonArray SmallIncludedInHlod;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr || MeshActor.IsHidden())
	{
		continue;
	}

	UStaticMeshComponent MeshComp = MeshActor.StaticMeshComponent;
	if (MeshComp == nullptr)
	{
		continue;
	}

	float64 RadiusCm = MeshComp.GetBoundsRadius();
	FString ActorPath = MeshActor.GetPathName();

	FString IncludeText;
	FString HlodLayerText;
	CodeMode::Reflection::GetPropertyText(ActorPath, "bIncludeInHLOD", IncludeText);
	CodeMode::Reflection::GetPropertyText(ActorPath, "HLODLayer", HlodLayerText);

	bool bIncluded = (IncludeText == "True" || IncludeText == "true");
	bool bHasLayer = !HlodLayerText.IsEmpty() && HlodLayerText != "None";

	if (RadiusCm >= LargeStructureRadiusCm && (!bIncluded || !bHasLayer))
	{
		FJsonObject Item;
		Item.SetStringField("label", MeshActor.GetActorNameOrLabel());
		Item.SetNumberField("boundsRadiusCm", RadiusCm);
		Item.SetStringField("hlodLayer", HlodLayerText);
		LargeMissingHlod.AddObject(Item);
	}
	else if (RadiusCm <= SmallPropRadiusCm && bIncluded)
	{
		FJsonObject Item;
		Item.SetStringField("label", MeshActor.GetActorNameOrLabel());
		Item.SetNumberField("boundsRadiusCm", RadiusCm);
		Item.SetStringField("hlodLayer", HlodLayerText);
		SmallIncludedInHlod.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("inspectedStaticMeshActors", MeshActors.Num());
Report.SetNumberField("largeMissingHlodCount", LargeMissingHlod.Num());
Report.SetNumberField("smallIncludedInHlodCount", SmallIncludedInHlod.Num());
Report.SetArrayField("largeMissingHlod", LargeMissingHlod);
Report.SetArrayField("smallIncludedInHlod", SmallIncludedInHlod);

UE_LOGFMT(LogAngelscript, Log, "HLOD audit inspected {} mesh actors: {} large actors missing HLOD, {} small props bloating HLOD.", MeshActors.Num(), LargeMissingHlod.Num(), SmallIncludedInHlod.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
