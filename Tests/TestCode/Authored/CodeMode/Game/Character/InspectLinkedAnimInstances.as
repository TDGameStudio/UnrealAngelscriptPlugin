/**
 * @version v1
 * @summary Inspect linked animation instances and anim layer sub-graphs on live characters to detect unbound or duplicated layers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 *
 * inspect-linked-anim-instances
 */
/**
 * @begin inspect-linked-anim-instances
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
	if (Char == nullptr)
	{
		continue;
	}

	USkeletalMeshComponent Skel = Cast<USkeletalMeshComponent>(Char.GetComponentByClass(USkeletalMeshComponent::StaticClass()));
	if (Skel == nullptr)
	{
		continue;
	}

	const TArray<UAnimInstance>& LinkedInstances = Skel.GetLinkedAnimInstances();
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

		FString ClassName = FString::Format("{}", Linked.GetClass().GetName());
		if (LayerClassCounts.Contains(ClassName))
		{
			LayerClassCounts[ClassName] = LayerClassCounts[ClassName] + 1;
		}
		else
		{
			LayerClassCounts.Add(ClassName, 1);
		}

		if (Linked.GetOwningComponent() != Skel)
		{
			FJsonObject OwnerMismatch;
			OwnerMismatch.SetStringField("actor", Char.GetActorNameOrLabel());
			OwnerMismatch.SetStringField("linkedClass", ClassName);
			OwnerMismatch.SetStringField("issue", "LinkedAnimInstanceOwningComponentMismatch");
			Issues.AddObject(OwnerMismatch);
		}
	}

	TArray<FString> LayerKeys;
	LayerClassCounts.GetKeys(LayerKeys);
	for (int32 KeyIdx = 0; KeyIdx < LayerKeys.Num(); ++KeyIdx)
	{
		FString Key = LayerKeys[KeyIdx];
		int32 Value = LayerClassCounts[Key];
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
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("totalLinkedInstances", TotalLinkedInstances);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Linked anim instance audit checked {} linked graphs across {} characters ({} issues).", TotalLinkedInstances, Characters.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
