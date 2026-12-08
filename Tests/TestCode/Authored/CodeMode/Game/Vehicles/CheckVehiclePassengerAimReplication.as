/**
 * @version v1
 * @summary Audits multi-seat vehicle turret attachments and passenger weapon replication ownership chains for stale owners or NaN aim offsets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Networking
 * @topic Cap:RuntimeDeepDebug
 *
 * check-vehicle-passenger-aim-replication
 */
/**
 * @begin check-vehicle-passenger-aim-replication
 * @summary Inspects mounted turret and passenger weapon actors on multi-seat vehicles to validate NetOwner chain, RPC readiness, and finite replicated aim pitch/yaw.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vehicle passenger weapon replication audit.");
}

TArray<FVehicleTurretNetSnapshot> Turrets;
NetDebug::GetVehicleTurretReplicationStates(World, Turrets);

FJsonArray Anomalies;
int32 OccupiedTurrets = 0;

for (int32 i = 0; i < Turrets.Num(); ++i)
{
	FVehicleTurretNetSnapshot Turret = Turrets[i];
	if (Turret.bHasGunner)
	{
		OccupiedTurrets += 1;
	}

	bool bGunnerOwnerMismatch = (Turret.bHasGunner && !Turret.bNetOwnerMatchesGunnerConnection);
	bool bEmptyTurretKeepsOwner = (!Turret.bHasGunner && Turret.bHasAssignedNetOwner);
	bool bNonFiniteAim = (!FMath::IsFinite(Turret.ReplicatedAimPitchDeg) || !FMath::IsFinite(Turret.ReplicatedAimYawDeg));
	bool bAimOutOfLimits = (Turret.ReplicatedAimPitchDeg < -95.0f || Turret.ReplicatedAimPitchDeg > 95.0f);

	if (bGunnerOwnerMismatch || bEmptyTurretKeepsOwner || bNonFiniteAim || bAimOutOfLimits)
	{
		FJsonObject Entry;
		Entry.SetStringField("vehicle", Turret.VehicleLabel);
		Entry.SetStringField("turretActor", Turret.TurretActorLabel);
		Entry.SetStringField("gunner", Turret.GunnerLabel);
		Entry.SetNumberField("aimPitchDeg", Turret.ReplicatedAimPitchDeg);
		Entry.SetNumberField("aimYawDeg", Turret.ReplicatedAimYawDeg);
		Entry.SetBoolField("gunnerOwnerMismatch", bGunnerOwnerMismatch);
		Entry.SetBoolField("emptyTurretKeepsOwner", bEmptyTurretKeepsOwner);
		Entry.SetBoolField("nonFiniteAim", bNonFiniteAim);
		Entry.SetBoolField("aimOutOfLimits", bAimOutOfLimits);
		Anomalies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("turretsAudited", Turrets.Num());
Report.SetNumberField("occupiedTurrets", OccupiedTurrets);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Vehicle turret replication audit found {} ownership or aim-offset anomalies across {} turrets.", Anomalies.Num(), Turrets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Vehicle passenger weapon and turret replication audit passed across {} turrets.", Turrets.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
