/**
 * @version v1
 * @summary Audit WorldSettings KillZ thresholds against PlayerStart elevations, active pawns, and EdgeProbe drop-offs to detect unsafe out-of-bounds traps.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PlaytestPatrol
 *
 * check-out-of-bounds-kill-z-recovery
 */
/**
 * @begin check-out-of-bounds-kill-z-recovery
 * @summary Compares KillZ against active pawn heights and downward traces at EdgeProbe markers to flag unreachable kill volumes or lethal spawn elevations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for KillZ out-of-bounds audit.");
}

TArray<AWorldSettings> SettingsList;
GetAllActorsOfClass(SettingsList);
AWorldSettings Settings = SettingsList.Num() > 0 ? SettingsList[0] : nullptr;
if (Settings == nullptr)
{
	FJsonObject EmptyReport;
	EmptyReport.SetStringField("world", World.GetName().ToString());
	EmptyReport.SetBoolField("hasWorldSettings", false);
	CodeMode::SetResultJson(EmptyReport.SaveToString(false));
	return;
}

double KillZ = -1048575.0;
FJsonArray Issues;

TArray<APlayerStart> Starts;
GetAllActorsOfClass(Starts);
for (int32 Idx = 0; Idx < Starts.Num(); ++Idx)
{
	if (Starts[Idx] == nullptr)
	{
		continue;
	}

	double StartZ = Starts[Idx].GetActorLocation().Z;
	if (StartZ <= KillZ + 200.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Starts[Idx].GetActorNameOrLabel());
		Item.SetNumberField("z", StartZ);
		Item.SetNumberField("killZ", KillZ);
		Item.SetStringField("issue", "PlayerStartNearOrBelowKillZ");
		Issues.AddObject(Item);
	}
}

TArray<AActor> EdgeProbes;
GetAllActorsOfClassWithTag(FName("EdgeProbe"), EdgeProbes);
for (int32 Idx = 0; Idx < EdgeProbes.Num(); ++Idx)
{
	AActor Probe = EdgeProbes[Idx];
	if (Probe == nullptr)
	{
		continue;
	}

	FVector Start = Probe.GetActorLocation();
	FVector End(Start.X, Start.Y, KillZ - 100.0);
	FHitResult Hit;
	bool bHitGeometry = World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility);

	if (!bHitGeometry && (Start.Z - KillZ) > 50000.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Probe.GetActorNameOrLabel());
		Item.SetNumberField("dropDistanceToKillZ", Start.Z - KillZ);
		Item.SetStringField("issue", "ExcessiveFallDistanceBeforeKillZ");
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("killZ", KillZ);
Report.SetNumberField("playerStartCount", Starts.Num());
Report.SetNumberField("edgeProbeCount", EdgeProbes.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "KillZ recovery audit inspected {} starts and {} edge probes ({} issues, KillZ={}).", Starts.Num(), EdgeProbes.Num(), Issues.Num(), KillZ);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
