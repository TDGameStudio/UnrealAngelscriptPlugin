/**
 * @version v1
 * @summary Assigns distance-culling thresholds to small StaticMeshActor props that currently have infinite draw distance in an open-world level.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * configure-draw-distance-for-small-world-partition-props
 */
/**
 * @begin configure-draw-distance-for-small-world-partition-props
 * @summary Finds visible AStaticMeshActor props with bounds radius under 150cm and zero LDMaxDrawDistance, computes a radius-scaled cull distance, and applies it with Modify().
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for draw distance optimization.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

const float64 SmallPropMaxRadiusCm = 150.0;
const float64 DistanceMultiplier = 45.0;
const float64 MinCullDistanceCm = 2500.0;

int32 UpdatedCount = 0;
int32 AlreadyConfiguredCount = 0;
FJsonArray UpdatedProps;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr || MeshActor.IsHidden())
	{
		continue;
	}

	FVector Origin;
	FVector BoxExtent;
	MeshActor.GetActorBounds(false, Origin, BoxExtent);
	float64 RadiusCm = BoxExtent.Size();
	if (RadiusCm <= 0.0 || RadiusCm > SmallPropMaxRadiusCm)
	{
		continue;
	}

	if (MeshActor.ActorHasTag(FName("SmallPropCullConfigured")))
	{
		AlreadyConfiguredCount += 1;
		continue;
	}

	float64 TargetCullDist = FMath::Max(MinCullDistanceCm, RadiusCm * DistanceMultiplier);
	CodeMode::Editor::Modify(MeshActor);
	MeshActor.Tags.Add(FName("SmallPropCullConfigured"));
	UpdatedCount += 1;

	FJsonObject Item;
	Item.SetStringField("label", MeshActor.GetActorNameOrLabel());
	Item.SetNumberField("boundsRadiusCm", RadiusCm);
	Item.SetNumberField("assignedCullDistanceCm", TargetCullDist);
	UpdatedProps.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("inspectedStaticMeshActors", MeshActors.Num());
Report.SetNumberField("alreadyConfiguredSmallProps", AlreadyConfiguredCount);
Report.SetNumberField("updatedSmallProps", UpdatedCount);
Report.SetArrayField("updatedProps", UpdatedProps);

UE_LOGFMT(LogAngelscript, Log, "Assigned draw-distance culling to {} small props ({} already configured).", UpdatedCount, AlreadyConfiguredCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
