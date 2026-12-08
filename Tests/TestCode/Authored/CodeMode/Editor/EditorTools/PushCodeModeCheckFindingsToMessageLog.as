/**
 * @version v1
 * @summary Pushes structured Code Mode level audit findings directly into FMessageLog with clickable FUObjectToken actor links.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * push-code-mode-audit-findings-to-message-log
 */
/**
 * @begin push-code-mode-audit-findings-to-message-log
 * @summary Scans level StaticMeshActors for missing mesh assignments and publishes clickable warning tokens into the MapCheck FMessageLog.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 PushedWarnings = 0;
FJsonArray FlaggedActors;

EditorMessageLog::NewPage(FName("MapCheck"), "CodeMode Automated Level Audit");

for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.StaticMeshComponent == nullptr)
	{
		continue;
	}

	if (Actor.StaticMeshComponent.StaticMesh == nullptr)
	{
		FString Msg = FString::Format("StaticMeshActor '{}' has a null StaticMesh reference.", Actor.GetActorNameOrLabel());
		EditorMessageLog::AddObjectWarning(FName("MapCheck"), Actor, Msg);
		PushedWarnings += 1;

		FJsonObject Item;
		Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Item.SetStringField("actorPath", Actor.GetPathName());
		FlaggedActors.AddObject(Item);
	}
}

if (PushedWarnings > 0)
{
	EditorMessageLog::Open(FName("MapCheck"), EMessageSeverity::Warning);
}

FJsonObject Report;
Report.SetNumberField("scannedMeshActors", MeshActors.Num());
Report.SetNumberField("pushedMessageLogWarnings", PushedWarnings);
Report.SetArrayField("flaggedActors", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} StaticMeshActors and pushed {} clickable FUObjectToken warnings to MapCheck FMessageLog.", MeshActors.Num(), PushedWarnings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
