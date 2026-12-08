/**
 * @version v1
 * @summary Diffs the Editor world context against the primary PIE world context to measure runtime-spawned actors and editor-only stripped actors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * diff-editor-vs-pie-world-actor-delta
 */
/**
 * @begin diff-editor-vs-pie-world-actor-delta
 * @summary Compares actor counts and class breakdowns between the Editor FWorldContext and primary PIE FWorldContext via GEngine->GetWorldContexts().
 * @topic CodeMode
 */
TArray<FWorldContext> Contexts = Engine::GetWorldContexts();
UWorld EditorWorld = nullptr;
UWorld PieWorld = nullptr;

for (int32 Index = 0; Index < Contexts.Num(); ++Index)
{
	FWorldContext Ctx = Contexts[Index];
	if (Ctx.World() == nullptr)
	{
		continue;
	}

	if (Ctx.WorldType == EWorldType::Editor && EditorWorld == nullptr)
	{
		EditorWorld = Ctx.World();
	}
	else if (Ctx.WorldType == EWorldType::PIE && PieWorld == nullptr)
	{
		PieWorld = Ctx.World();
	}
}

if (EditorWorld == nullptr || PieWorld == nullptr)
{
	Throw("Both an active Editor world and at least one PIE world are required to compute actor deltas.");
}

int32 EditorActors = EditorWorld.GetActorCount();
int32 PieActors = PieWorld.GetActorCount();
int32 NetDelta = PieActors - EditorActors;

int32 EditorStaticMeshes = Engine::CountActorsOfClassInWorld(EditorWorld, AStaticMeshActor::StaticClass());
int32 PieStaticMeshes = Engine::CountActorsOfClassInWorld(PieWorld, AStaticMeshActor::StaticClass());
int32 PiePawns = Engine::CountActorsOfClassInWorld(PieWorld, APawn::StaticClass());
int32 PieControllers = Engine::CountActorsOfClassInWorld(PieWorld, APlayerController::StaticClass());

FJsonObject Report;
Report.SetStringField("editorWorld", EditorWorld.GetName());
Report.SetStringField("pieWorld", PieWorld.GetName());
Report.SetNumberField("editorActorCount", EditorActors);
Report.SetNumberField("pieActorCount", PieActors);
Report.SetNumberField("actorCountDelta", NetDelta);
Report.SetNumberField("editorStaticMeshes", EditorStaticMeshes);
Report.SetNumberField("pieStaticMeshes", PieStaticMeshes);
Report.SetNumberField("pieRuntimePawns", PiePawns);
Report.SetNumberField("pieRuntimeControllers", PieControllers);

UE_LOGFMT(LogAngelscript, Log, "Editor vs PIE delta: {} editor actors -> {} PIE actors (delta {}, runtime pawns={}).", EditorActors, PieActors, NetDelta, PiePawns);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
