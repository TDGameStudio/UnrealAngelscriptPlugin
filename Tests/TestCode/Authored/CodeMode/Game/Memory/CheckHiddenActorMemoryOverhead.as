/**
 * @version v1
 * @summary Audit hidden runtime actors that retain mesh and primitive components in memory while remaining invisible.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-hidden-actor-memory-overhead
 */
/**
 * @begin check-hidden-actor-memory-overhead
 * @summary Groups hidden actors by class and tallies their primitive and skeletal mesh components to surface invisible memory hoarders.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for hidden actor memory overhead audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> HiddenCountByClass;
TMap<FString, int32> HiddenPrimsByClass;
int32 HiddenActorTotal = 0;
int32 HiddenPrimTotal = 0;
int32 HiddenSkelMeshTotal = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Current = Actors[ActorIdx];
	if (Current == nullptr || !Current.IsHidden())
	{
		continue;
	}

	HiddenActorTotal += 1;
	TArray<UPrimitiveComponent> Prims;
	Current.GetComponentsByClass(Prims);
	TArray<USkeletalMeshComponent> SkelMeshes;
	Current.GetComponentsByClass(SkelMeshes);

	HiddenPrimTotal += Prims.Num();
	HiddenSkelMeshTotal += SkelMeshes.Num();

	FString ClassName = Current.GetClass().GetName().ToString();
	if (HiddenCountByClass.Contains(ClassName))
	{
		HiddenCountByClass[ClassName] = HiddenCountByClass[ClassName] + 1;
		HiddenPrimsByClass[ClassName] = HiddenPrimsByClass[ClassName] + Prims.Num();
	}
	else
	{
		HiddenCountByClass.Add(ClassName, 1);
		HiddenPrimsByClass.Add(ClassName, Prims.Num());
	}
}

FJsonArray ClassBreakdown;
TArray<FString> HiddenCountByClassKeys;
HiddenCountByClass.GetKeys(HiddenCountByClassKeys);
for (int32 HiddenCountByClassIdx = 0; HiddenCountByClassIdx < HiddenCountByClassKeys.Num(); ++HiddenCountByClassIdx)
{
	FString Key = HiddenCountByClassKeys[HiddenCountByClassIdx];
	int32 Value = HiddenCountByClass[Key];
	FJsonObject Row;
	Row.SetStringField("actorClass", Key);
	Row.SetNumberField("hiddenActors", Value);
	Row.SetNumberField("primitiveComponents", HiddenPrimsByClass[Key]);
	ClassBreakdown.AddObject(Row);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("hiddenActors", HiddenActorTotal);
Report.SetNumberField("hiddenPrimitiveComponents", HiddenPrimTotal);
Report.SetNumberField("hiddenSkeletalMeshComponents", HiddenSkelMeshTotal);
Report.SetArrayField("classBreakdown", ClassBreakdown);

UE_LOGFMT(LogAngelscript, Log, "Hidden actor overhead audit: {} hidden actors holding {} primitives and {} skeletal meshes.", HiddenActorTotal, HiddenPrimTotal, HiddenSkelMeshTotal);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
