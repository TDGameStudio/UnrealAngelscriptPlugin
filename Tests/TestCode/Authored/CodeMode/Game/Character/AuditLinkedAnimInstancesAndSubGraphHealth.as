/**
 * @version v1
 * @summary Inspect linked animation instances and anim layer sub-graphs on live characters via Clang auto-bind to detect unbound or duplicated layers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * audit-linked-anim-instances-and-sub-graph-health
 */
/**
 * @begin audit-linked-anim-instances-and-sub-graph-health
 * @summary Queries USkeletalMeshComponent linked anim instances and layer bindings to flag uninitialized, orphaned, or duplicate linked anim graphs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for linked anim instance audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
int32 TotalLinkedInstances = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.Mesh == nullptr)
	{
		continue;
	}

	TArray<UAnimInstance> LinkedInstances;
	AnimDebug::GetLinkedAnimInstances(Char.Mesh, LinkedInstances);
	TotalLinkedInstances += LinkedInstances.Num();

	TMap<FString, int32> LayerClassCounts;
	for (int32 LinkIdx = 0; LinkIdx < LinkedInstances.Num(); ++LinkIdx)
	{
		UAnimInstance Linked = LinkedInstances[LinkIdx];
		if (Linked == nullptr)
		{
			FJsonObject NullItem;
			NullItem.SetStringField("actor", Char.GetActorNameOrLabel());
			NullItem.SetStringField("issue", "NullEntryInLinkedAnimInstances");
			Issues.AddObject(NullItem);
			continue;
		}

		FString ClassName = Linked.GetClass().GetName();
		if (LayerClassCounts.Contains(ClassName))
		{
			LayerClassCounts[ClassName] = LayerClassCounts[ClassName] + 1;
		}
		else
		{
			LayerClassCounts.Add(ClassName, 1);
		}

		if (Linked.GetOwningComponent() != Char.Mesh)
		{
			FJsonObject OwnerMismatch;
			OwnerMismatch.SetStringField("actor", Char.GetActorNameOrLabel());
			OwnerMismatch.SetStringField("linkedClass", ClassName);
			OwnerMismatch.SetStringField("issue", "LinkedAnimInstanceOwningComponentMismatch");
			Issues.AddObject(OwnerMismatch);
		}
	}

	for (auto Key, auto Value : LayerClassCounts)
	{
		if (Value > 1)
		{
			FJsonObject Dup;
			Dup.SetStringField("actor", Char.GetActorNameOrLabel());
			Dup.SetStringField("linkedClass", Key);
			Dup.SetNumberField("duplicateCount", Value);
			Dup.SetStringField("issue", "DuplicateLinkedAnimLayerInstance");
			Issues.AddObject(Dup);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("totalLinkedInstances", TotalLinkedInstances);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Linked anim instance audit checked {TotalLinkedInstances} linked graphs across {Characters.Num()} characters ({Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
