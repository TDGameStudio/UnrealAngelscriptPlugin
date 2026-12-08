/**
 * @version v1
 * @summary Converts movable or stationary architectural static mesh actors to Static mobility for baked lighting and HLOD eligibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-set-mobility-static-on-level-geometry
 */
/**
 * @begin batch-set-mobility-static-on-level-geometry
 * @summary Inspects StaticMeshComponents on LevelArchitecture actors and switches non-static components to EComponentMobility::Static.
 * @topic CodeMode
 */
TArray<AActor> ArchitectureActors;
GetAllActorsOfClassWithTag(FName("LevelArchitecture"), ArchitectureActors);

int32 ConvertedCount = 0;
int32 AlreadyStaticCount = 0;
FJsonArray ConvertedActors;

for (int32 Index = 0; Index < ArchitectureActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(ArchitectureActors[Index]);
	if (MeshActor == nullptr)
	{
		continue;
	}

	UStaticMeshComponent MeshComp = MeshActor.GetStaticMeshComponent();
	if (MeshComp == nullptr)
	{
		continue;
	}

	if (MeshComp.Mobility == EComponentMobility::Static)
	{
		AlreadyStaticCount += 1;
		continue;
	}

	MeshComp.Modify();
	MeshComp.SetMobility(EComponentMobility::Static);
	ConvertedCount += 1;
	ConvertedActors.AddString(MeshActor.GetActorNameOrLabel());
}

FJsonObject Report;
Report.SetNumberField("scannedArchitectureActors", ArchitectureActors.Num());
Report.SetNumberField("convertedToStatic", ConvertedCount);
Report.SetNumberField("alreadyStatic", AlreadyStaticCount);
Report.SetArrayField("convertedActors", ConvertedActors);

UE_LOGFMT(LogAngelscript, Log, "Converted {} architectural static meshes to Static mobility ({} already static).", ConvertedCount, AlreadyStaticCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
