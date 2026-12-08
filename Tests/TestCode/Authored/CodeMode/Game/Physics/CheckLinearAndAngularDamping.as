/**
 * @version v1
 * @summary Audits linear and angular damping values on simulating primitives to identify jitter-prone or over-damped rigid bodies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-linear-and-angular-damping
 */
/**
 * @begin check-linear-and-angular-damping
 * @summary Scans simulating primitive components for negative, zero, or excessively high linear and angular damping settings grouped by collision profile.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for damping anomaly audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

TMap<FName, int32> AnomaliesByProfile;
int32 AuditedBodies = 0;
int32 AnomalyCount = 0;
FJsonArray Anomalies;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		AuditedBodies++;
		float32 LinDamp = Prim.GetLinearDamping();
		float32 AngDamp = Prim.GetAngularDamping();

		bool bInvalidNegative = LinDamp < 0.0f || AngDamp < 0.0f;
		bool bZeroDamping = LinDamp == 0.0f && AngDamp == 0.0f;
		bool bExcessiveDamping = LinDamp > 10.0f || AngDamp > 10.0f;

		if (bInvalidNegative || bZeroDamping || bExcessiveDamping)
		{
			AnomalyCount++;
			FName Profile = Prim.GetCollisionProfileName();
			int32 Prev = 0;
			AnomaliesByProfile.Find(Profile, Prev);
			AnomaliesByProfile.Add(Profile, Prev + 1);

			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Entry.SetStringField("profile", FString::Format("{}", Profile));
			Entry.SetNumberField("linearDamping", LinDamp);
			Entry.SetNumberField("angularDamping", AngDamp);
			Entry.SetBoolField("negative", bInvalidNegative);
			Entry.SetBoolField("zeroBoth", bZeroDamping);
			Entry.SetBoolField("excessive", bExcessiveDamping);
			Anomalies.AddObject(Entry);
		}
	}
}

FJsonObject ProfileBreakdown;
TArray<FName> AnomaliesByProfileKeys;
AnomaliesByProfile.GetKeys(AnomaliesByProfileKeys);
for (int32 MapIdx = 0; MapIdx < AnomaliesByProfileKeys.Num(); ++MapIdx)
{
	FName Key = AnomaliesByProfileKeys[MapIdx];
	int32 Value = AnomaliesByProfile[Key];
	ProfileBreakdown.SetNumberField(FString::Format("{}", Key), Value);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedBodies", AuditedBodies);
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetObjectField("anomaliesByProfile", ProfileBreakdown);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Damping audit scanned {} simulating bodies and flagged {} anomalies.", AuditedBodies, AnomalyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
