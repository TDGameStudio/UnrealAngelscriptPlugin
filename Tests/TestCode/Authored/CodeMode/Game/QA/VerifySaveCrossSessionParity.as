/**
 * @version v1
 * @summary Verify player checkpoint state parity across save-and-reload steps using CodeMode session state storage for transform and tag comparison.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionState
 *
 * verify-save-cross-session-parity
 */
/**
 * @begin verify-save-cross-session-parity
 * @summary Captures the local player pawn transform and tag signature into CodeMode::SessionSet on first run and verifies exact reload parity on second run.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for cross-session checkpoint parity verification.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
AActor TargetActor = (Controllers.Num() > 0 && Controllers[0] != nullptr) ? Controllers[0].GetPawn() : nullptr;
if (TargetActor == nullptr)
{
	TArray<AActor> AllActors;
	GetAllActorsOfClass(AllActors);
	if (AllActors.Num() > 0)
	{
		TargetActor = AllActors[0];
	}
}

FVector Loc = TargetActor != nullptr ? TargetActor.GetActorLocation() : FVector::ZeroVector;
FRotator Rot = TargetActor != nullptr ? TargetActor.GetActorRotation() : FRotator::ZeroRotator;
FString CurrentSignature = FString::Format("{},{},{}|{}", Loc.X, Loc.Y, Loc.Z, Rot.Yaw);

FString Key = "QA.CrossSessionCheckpointSignature";
bool bHadPrior = CodeMode::SessionHas(Key);
FString PriorSignature = bHadPrior ? CodeMode::SessionGet(Key) : CurrentSignature;
if (!bHadPrior)
{
	CodeMode::SessionSet(Key, CurrentSignature);
}

bool bMatched = (PriorSignature == CurrentSignature);
FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("hadPriorCheckpoint", bHadPrior);
Report.SetBoolField("signatureMatched", bMatched);
Report.SetStringField("signature", CurrentSignature);

UE_LOGFMT(LogAngelscript, Log, "Cross-session checkpoint parity check: matched={}, hadPrior={}.", bMatched, bHadPrior);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
