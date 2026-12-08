/**
 * @version v1
 * @summary Flags tiny static mesh clutter props that remain included in HLOD generation and bloat proxy meshes without distant visibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-exclude-small-props-policy
 */
/**
 * @begin check-hlod-exclude-small-props-policy
 * @summary Scans AStaticMeshActor instances with bounding sphere radius under 75 cm that still have bIncludeInHLOD enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for small-prop HLOD exclusion audit.");
}

const float64 SmallPropRadiusThresholdCm = 75.0;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 SmallPropsInspected = 0;
FJsonArray BloatProps;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.GetStaticMeshComponent() == nullptr)
	{
		continue;
	}

	float64 BoundsRadius = Actor.GetStaticMeshComponent().GetBoundsRadius();
	if (BoundsRadius <= 0.0 || BoundsRadius >= SmallPropRadiusThresholdCm)
	{
		continue;
	}

	SmallPropsInspected += 1;
	if (Actor.IsHLODRelevant() && Actor.GetStaticMeshComponent().bEnableAutoLODGeneration)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("boundsRadiusCm", BoundsRadius);
		Entry.SetStringField("meshName", Actor.GetStaticMeshComponent().GetStaticMesh() != nullptr ? Actor.GetStaticMeshComponent().GetStaticMesh().GetName() : "None");
		BloatProps.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("smallPropRadiusThresholdCm", SmallPropRadiusThresholdCm);
Report.SetNumberField("smallPropsInspected", SmallPropsInspected);
Report.SetNumberField("includedSmallPropCount", BloatProps.Num());
Report.SetArrayField("includedSmallProps", BloatProps);

if (BloatProps.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} tiny props under {} cm radius still included in HLOD generation.", BloatProps.Num(), SmallPropRadiusThresholdCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} small static mesh props; all are excluded from HLOD generation.", SmallPropsInspected);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
