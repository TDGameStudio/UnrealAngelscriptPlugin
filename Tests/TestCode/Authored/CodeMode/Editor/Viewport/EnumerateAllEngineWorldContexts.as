/**
 * @version v1
 * @summary Enumerates every active FWorldContext in GEngine to audit Editor, PIE Server, PIE Client, and Preview worlds simultaneously.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * enumerate-all-engine-world-contexts
 */
/**
 * @begin enumerate-all-engine-world-contexts
 * @summary Iterates GEngine->GetWorldContexts() and reports PIEInstance, WorldType, NetMode, RunAsDedicated flag, and actor count per context.
 * @topic CodeMode
 */
TArray<FWorldContext> WorldContexts = Engine::GetWorldContexts();
if (WorldContexts.Num() == 0)
{
	Throw("GEngine returned zero active FWorldContext entries.");
}

FJsonArray ContextList;
int32 PieWorldCount = 0;
int32 EditorWorldCount = 0;
int32 DedicatedCount = 0;

for (int32 Index = 0; Index < WorldContexts.Num(); ++Index)
{
	FWorldContext Ctx = WorldContexts[Index];
	UWorld CtxWorld = Ctx.World();
	bool bHasWorld = CtxWorld != nullptr;

	if (Ctx.WorldType == EWorldType::PIE)
	{
		PieWorldCount += 1;
	}
	else if (Ctx.WorldType == EWorldType::Editor)
	{
		EditorWorldCount += 1;
	}

	if (Ctx.RunAsDedicated)
	{
		DedicatedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetNumberField("contextIndex", Index);
	Entry.SetStringField("contextHandle", Ctx.ContextHandle.ToString());
	Entry.SetNumberField("pieInstance", Ctx.PIEInstance);
	Entry.SetNumberField("worldType", int32(Ctx.WorldType));
	Entry.SetBoolField("runAsDedicated", Ctx.RunAsDedicated);
	Entry.SetBoolField("hasValidWorld", bHasWorld);
	Entry.SetStringField("worldName", bHasWorld ? CtxWorld.GetName() : "None");
	Entry.SetNumberField("actorCount", bHasWorld ? CtxWorld.GetActorCount() : 0);
	ContextList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalWorldContexts", WorldContexts.Num());
Report.SetNumberField("editorWorlds", EditorWorldCount);
Report.SetNumberField("pieWorlds", PieWorldCount);
Report.SetNumberField("dedicatedServerWorlds", DedicatedCount);
Report.SetArrayField("contexts", ContextList);

UE_LOGFMT(LogAngelscript, Log, "Enumerated {} engine world context(s): {} Editor, {} PIE ({} dedicated).", WorldContexts.Num(), EditorWorldCount, PieWorldCount, DedicatedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
