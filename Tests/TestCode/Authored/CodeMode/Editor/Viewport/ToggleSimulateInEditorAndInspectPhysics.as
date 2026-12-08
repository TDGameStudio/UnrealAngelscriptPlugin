/**
 * @version v1
 * @summary Transitions the editor into Simulate In Editor mode when idle and audits how many primitive components are actively simulating physics.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * toggle-simulate-in-editor-and-inspect-physics
 */
/**
 * @begin toggle-simulate-in-editor-and-inspect-physics
 * @summary Checks GEditor->IsSimulatingInEditor, requests an SIE session if not running, and counts simulating UPrimitiveComponent instances.
 * @topic CodeMode
 */
bool bWasSimulating = EditorPie::IsSimulatingInEditor();
bool bRequestedSie = false;

if (!bWasSimulating && !EditorPie::IsPlaySessionInProgress())
{
	FRequestPlaySessionParams Params;
	Params.WorldType = EPlaySessionWorldType::SimulateInEditor;
	EditorPie::RequestPlaySession(Params);
	bRequestedSie = true;
}

UWorld World = GetCurrentWorld();
int32 SimulatingComponents = 0;
int32 TotalPrimitives = 0;

if (World != nullptr)
{
	TArray<AActor> Actors;
	GetAllActorsOfClass(Actors);

	for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
	{
		AActor Current = Actors[ActorIdx];
		if (Current == nullptr)
		{
			continue;
		}

		TArray<UPrimitiveComponent> Prims;
		Current.GetComponentsByClass(Prims);
		for (int32 CompIdx = 0; CompIdx < Prims.Num(); ++CompIdx)
		{
			UPrimitiveComponent Prim = Prims[CompIdx];
			if (Prim == nullptr)
			{
				continue;
			}

			TotalPrimitives += 1;
			if (Prim.IsSimulatingPhysics())
			{
				SimulatingComponents += 1;
			}
		}
	}
}

FJsonObject Report;
Report.SetBoolField("wasSimulatingInEditor", bWasSimulating);
Report.SetBoolField("requestedSieSession", bRequestedSie);
Report.SetNumberField("totalPrimitiveComponents", TotalPrimitives);
Report.SetNumberField("simulatingPhysicsComponents", SimulatingComponents);

UE_LOGFMT(LogAngelscript, Log, "SIE audit: wasSimulating={}, requestedSie={}, simulatingBodies={}/{}.", bWasSimulating, bRequestedSie, SimulatingComponents, TotalPrimitives);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
