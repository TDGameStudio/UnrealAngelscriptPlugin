/**
 * @version v1
 * @summary Audits replicated level actors for excessive NetUpdateFrequency, missing NetCullDistanceSquared, and accidentally replicated static props.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actor-net-cull-replication
 */
/**
 * @begin check-actor-net-cull-replication
 * @summary Evaluates GetIsReplicated, GetNetUpdateFrequency, and GetNetCullDistanceSquared across world actors to flag network bandwidth waste.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for actor replication hygiene audit.");
}

const float32 HighUpdateRateHz = 60.0f;
const float32 HugeCullDistanceSq = 400000000.0f;

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 ReplicatedTotal = 0;
int32 HighFrequencyPropCount = 0;
int32 ExcessiveCullDistanceCount = 0;
int32 ReplicatedStaticMeshCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || Actor.GetLocalRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	ReplicatedTotal += 1;
	FJsonArray Issues;

	float32 UpdateFreq = Actor.GetNetUpdateFrequency();
	float32 CullDistSq = Actor.GetNetCullDistanceSquared();

	if (Cast<APawn>(Actor) == nullptr && Cast<AController>(Actor) == nullptr && UpdateFreq > HighUpdateRateHz)
	{
		HighFrequencyPropCount += 1;
		Issues.AddString("high-net-update-frequency");
	}

	if (CullDistSq <= 0.0f || CullDistSq > HugeCullDistanceSq)
	{
		ExcessiveCullDistanceCount += 1;
		Issues.AddString("extreme-or-zero-net-cull-distance");
	}

	if (Cast<AStaticMeshActor>(Actor) != nullptr)
	{
		ReplicatedStaticMeshCount += 1;
		Issues.AddString("replicated-static-mesh-actor");
	}

	if (Issues.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
		Item.SetNumberField("netUpdateFrequency", UpdateFreq);
		Item.SetNumberField("netCullDistanceSquared", CullDistSq);
		Item.SetArrayField("issues", Issues);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("replicatedActorTotal", ReplicatedTotal);
Report.SetNumberField("highFrequencyPropCount", HighFrequencyPropCount);
Report.SetNumberField("excessiveCullDistanceCount", ExcessiveCullDistanceCount);
Report.SetNumberField("replicatedStaticMeshCount", ReplicatedStaticMeshCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Replication hygiene audit: {} replicated actors, {} bandwidth or config warnings.", ReplicatedTotal, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
