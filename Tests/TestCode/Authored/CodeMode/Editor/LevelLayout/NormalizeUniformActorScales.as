/**
 * @version v1
 * @summary Normalizes non-uniformly scaled static mesh actors to an average uniform scale to avoid skewed collision and lighting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * normalize-uniform-actor-scales
 */
/**
 * @begin normalize-uniform-actor-scales
 * @summary Scans AStaticMeshActor instances for axis scale ratios exceeding 5 percent and replaces them with a uniform average scale.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

float64 RatioTolerance = 1.05;
int32 NormalizedCount = 0;
int32 AlreadyUniformCount = 0;
FJsonArray NormalizedActors;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Scale = Actor.GetActorScale3D();
	float64 AbsX = FMath::Abs(Scale.X);
	float64 AbsY = FMath::Abs(Scale.Y);
	float64 AbsZ = FMath::Abs(Scale.Z);
	float64 MaxAxis = FMath::Max(AbsX, FMath::Max(AbsY, AbsZ));
	float64 MinAxis = FMath::Min(AbsX, FMath::Min(AbsY, AbsZ));

	if (MinAxis <= 0.0001 || (MaxAxis / MinAxis) <= RatioTolerance)
	{
		AlreadyUniformCount += 1;
		continue;
	}

	float64 UniformScale = (AbsX + AbsY + AbsZ) / 3.0;
	Actor.Modify();
	Actor.SetActorScale3D(FVector(UniformScale, UniformScale, UniformScale));
	NormalizedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("previousRatio", MaxAxis / MinAxis);
	Entry.SetNumberField("uniformScale", UniformScale);
	NormalizedActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedMeshActors", MeshActors.Num());
Report.SetNumberField("normalizedCount", NormalizedCount);
Report.SetNumberField("alreadyUniformCount", AlreadyUniformCount);
Report.SetArrayField("normalizedActors", NormalizedActors);

UE_LOGFMT(LogAngelscript, Log, "Normalized {} non-uniformly scaled static mesh actors out of {} scanned.", NormalizedCount, MeshActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
