/**
 * @version v1
 * @summary Editor FScopedTransaction Undo/Redo mutation snippet and transaction-free ReadOnly query snippet.
 * @topic CodeMode
 * @topic CodeModeEditor
 *
 * editor-mutate-actor-and-root-component
 * editor-readonly-actor-query
 */
/**
 * @begin editor-mutate-actor-and-root-component
 * @summary Mutate snippet calling Modify() on tagged actors and their root USceneComponent before changing scale and relative location for one-step FScopedTransaction Undo/Redo.
 * @topic CodeMode
 */
TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("CodeModeUndoTarget"), Targets);

int32 ModifiedActors = 0;
int32 ModifiedRoots = 0;

for (int32 Index = 0; Index < Targets.Num(); ++Index)
{
	AActor Target = Targets[Index];
	if (Target == nullptr)
	{
		continue;
	}

	CodeMode::Modify(Target);
	Target.SetActorScale3D(FVector(3.0, 3.0, 3.0));
	ModifiedActors += 1;

	TArray<USceneComponent> SceneComponents;
	Target.GetComponentsByClass(SceneComponents);
	if (SceneComponents.Num() > 0 && SceneComponents[0] != nullptr)
	{
		USceneComponent RootComp = SceneComponents[0];
		CodeMode::Modify(RootComp);
		RootComp.SetRelativeLocation(FVector(250.0, 125.0, 40.0));
		ModifiedRoots += 1;
	}
}

UE_LOGFMT(LogAngelscript, Log, "Recorded editor transaction changes for {} actors and {} root components.", ModifiedActors, ModifiedRoots);
CodeMode::SetResultJson("{" + FString::Format("\"modifiedActors\":{},\"modifiedRoots\":{}", ModifiedActors, ModifiedRoots) + "}");
/** @end */
/**
 * @begin editor-readonly-actor-query
 * @summary ReadOnly snippet inspecting tagged editor actors and their root locations without calling Modify() or creating any editor transaction.
 * @topic CodeMode
 */
TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("CodeModeUndoTarget"), Targets);

int32 InspectedActors = 0;
for (int32 Index = 0; Index < Targets.Num(); ++Index)
{
	AActor Target = Targets[Index];
	if (Target == nullptr)
	{
		continue;
	}

	FVector Location = Target.GetActorLocation();
	InspectedActors += 1;
	UE_LOGFMT(LogAngelscript, Log, "Inspected {}@{},{},{}", Target.GetName(), Location.X, Location.Y, Location.Z);
}

UE_LOGFMT(LogAngelscript, Log, "Read-only editor query inspected {} actors with zero transactions.", InspectedActors);
CodeMode::SetResultJson("{" + FString::Format("\"inspectedActors\":{}", InspectedActors) + "}");
/** @end */
