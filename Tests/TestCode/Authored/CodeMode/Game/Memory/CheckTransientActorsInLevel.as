/**
 * @version v1
 * @summary Audit actors residing in the persistent level for unexpected transient flags or transient package outers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-transient-actors-in-level
 */
/**
 * @begin check-transient-actors-in-level
 * @summary Inspects world actors for IsTransient() status and groups transient runtime spawns by class to detect leaked scratch actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for transient actor audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> TransientByClass;
FJsonArray TransientSamples;
int32 TransientActorCount = 0;
int32 TransientOuterCount = 0;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	bool bActorTransient = Actor.IsTransient();
	UObject OuterObj = Actor.GetOuter();
	bool bOuterTransient = OuterObj != nullptr && OuterObj.IsTransient();

	if (bActorTransient || bOuterTransient)
	{
		if (bActorTransient)
		{
			TransientActorCount += 1;
		}
		if (bOuterTransient)
		{
			TransientOuterCount += 1;
		}

		FString ClassName = Actor.GetClass().GetName().ToString();
		if (TransientByClass.Contains(ClassName))
		{
			TransientByClass[ClassName] = TransientByClass[ClassName] + 1;
		}
		else
		{
			TransientByClass.Add(ClassName, 1);
		}

		if (TransientSamples.Num() < 32)
		{
			FJsonObject Sample;
			Sample.SetStringField("name", Actor.GetActorNameOrLabel());
			Sample.SetStringField("class", ClassName);
			Sample.SetBoolField("actorTransient", bActorTransient);
			Sample.SetBoolField("outerTransient", bOuterTransient);
			Sample.SetStringField("outerPath", OuterObj != nullptr ? OuterObj.GetPathName() : "None");
			TransientSamples.AddObject(Sample);
		}
	}
}

FJsonArray ClassBreakdown;
TArray<FString> TransientByClassKeys;
TransientByClass.GetKeys(TransientByClassKeys);
for (int32 TransientByClassIdx = 0; TransientByClassIdx < TransientByClassKeys.Num(); ++TransientByClassIdx)
{
	FString Key = TransientByClassKeys[TransientByClassIdx];
	int32 Value = TransientByClass[Key];
	FJsonObject Bucket;
	Bucket.SetStringField("className", Key);
	Bucket.SetNumberField("count", Value);
	ClassBreakdown.AddObject(Bucket);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("transientActorCount", TransientActorCount);
Report.SetNumberField("transientOuterCount", TransientOuterCount);
Report.SetArrayField("classBreakdown", ClassBreakdown);
Report.SetArrayField("samples", TransientSamples);

UE_LOGFMT(LogAngelscript, Log, "Transient actor audit: {} transient actors and {} transient outers across {} actors.", TransientActorCount, TransientOuterCount, Actors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
