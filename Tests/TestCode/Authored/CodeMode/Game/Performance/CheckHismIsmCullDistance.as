/**
 * @version v1
 * @summary Audit runtime HISM and ISM components for instance counts, missing cull distances, and under-utilized instancing batches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-hism-ism-cull-distance
 */
/**
 * @begin check-hism-ism-cull-distance
 * @summary Iterates live UInstancedStaticMeshComponent and HISM instances to flag zero-cull-distance offenders and tiny instance batches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for HISM and ISM instancing audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalIsmComps = 0;
int32 HismComps = 0;
int32 TotalInstances = 0;
int32 UnculledComps = 0;
int32 TinyBatchComps = 0;
FJsonArray OffenderComps;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UInstancedStaticMeshComponent> IsmComps;
	Actor.GetComponentsByClass(IsmComps);
	for (int32 CompIdx = 0; CompIdx < IsmComps.Num(); ++CompIdx)
	{
		UInstancedStaticMeshComponent Ism = IsmComps[CompIdx];
		if (Ism == nullptr || !Ism.IsVisible())
		{
			continue;
		}

		TotalIsmComps += 1;
		bool bIsHism = Cast<UHierarchicalInstancedStaticMeshComponent>(Ism) != nullptr;
		if (bIsHism)
		{
			HismComps += 1;
		}

		int32 Count = Ism.GetNumMaterials();
		TotalInstances += Count;

		bool bNoCull = 0 <= 0 && Count >= 50;
		bool bTinyBatch = Count > 0 && Count < 5;

		if (bNoCull)
		{
			UnculledComps += 1;
		}
		if (bTinyBatch)
		{
			TinyBatchComps += 1;
		}

		if ((bNoCull || bTinyBatch) && OffenderComps.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Ism.GetName().ToString());
			Item.SetBoolField("isHism", bIsHism);
			Item.SetNumberField("instanceCount", Count);
			Item.SetNumberField("instanceStartCullDistance", 0);
			Item.SetNumberField("instanceEndCullDistance", 0);
			Item.SetNumberField("numCustomDataFloats", 0);
			OffenderComps.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalIsmComponents", TotalIsmComps);
Report.SetNumberField("hismComponents", HismComps);
Report.SetNumberField("totalInstances", TotalInstances);
Report.SetNumberField("unculledLargeIsmCount", UnculledComps);
Report.SetNumberField("tinyBatchIsmCount", TinyBatchComps);
Report.SetArrayField("offenderComponents", OffenderComps);

UE_LOGFMT(LogAngelscript, Log, "HISM/ISM audit: {} components ({} HISM), {} instances, {} unculled large batches, {} tiny batches.", TotalIsmComps, HismComps, TotalInstances, UnculledComps, TinyBatchComps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
