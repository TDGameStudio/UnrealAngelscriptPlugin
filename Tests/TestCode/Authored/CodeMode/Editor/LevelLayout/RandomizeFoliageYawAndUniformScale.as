/**
 * @version v1
 * @summary Applies deterministic random yaw and uniform scale variation to tagged scatter props for organic set dressing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * randomize-foliage-yaw-and-uniform-scale
 */
/**
 * @begin randomize-foliage-yaw-and-uniform-scale
 * @summary Uses a seeded FRandomStream to assign reproducible yaw angles and uniform scale multipliers to ScatterProp actors.
 * @topic CodeMode
 */
TArray<AActor> ScatterProps;
GetAllActorsOfClassWithTag(FName("ScatterProp"), ScatterProps);

int32 SeedValue = 1337;
float32 MinScale = 0.85f;
float32 MaxScale = 1.25f;
FRandomStream Stream(SeedValue);

int32 RandomizedCount = 0;
FJsonArray Samples;

for (int32 Index = 0; Index < ScatterProps.Num(); ++Index)
{
	AActor Prop = ScatterProps[Index];
	if (Prop == nullptr)
	{
		continue;
	}

	float32 RandomYaw = Stream.RandRange(float64(0.0f), float64(360.0f));
	float32 UniformScale = Stream.RandRange(float64(MinScale), float64(MaxScale));

	FRotator CurrentRot = Prop.GetActorRotation();
	FRotator NewRot(CurrentRot.Pitch, RandomYaw, CurrentRot.Roll);

	Prop.Modify();
	{ USceneComponent _Root = Prop.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldRotation(NewRot, false, _Sweep, true); } }
	Prop.SetActorScale3D(FVector(UniformScale, UniformScale, UniformScale));
	RandomizedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Prop.GetActorNameOrLabel());
	Entry.SetNumberField("yawDeg", RandomYaw);
	Entry.SetNumberField("uniformScale", UniformScale);
	Samples.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("seed", SeedValue);
Report.SetNumberField("randomizedCount", RandomizedCount);
Report.SetNumberField("minScale", MinScale);
Report.SetNumberField("maxScale", MaxScale);
Report.SetArrayField("randomizedProps", Samples);

UE_LOGFMT(LogAngelscript, Log, "Randomized yaw and uniform scale on {} ScatterProp actors using seed {}.", RandomizedCount, SeedValue);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
