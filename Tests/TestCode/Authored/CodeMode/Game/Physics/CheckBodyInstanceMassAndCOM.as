/**
 * @version v1
 * @summary Audits FBodyInstance center-of-mass nudges, mass overrides, and inertia scales for physically implausible configurations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * check-body-instance-mass-and-com
 */
/**
 * @begin check-body-instance-mass-and-com
 * @summary Detects simulating FBodyInstance setups whose COMNudge pushes the center of mass outside the component bounds or whose inertia scale is non-positive.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FBodyInstance COM and mass scale audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedBodies = 0;
int32 InvalidSetupCount = 0;
FJsonArray InvalidBodies;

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
		FBodyInstance Body = Prim.GetBodyInstance();
		float64 BoundsRadius = FMath::Max(Prim.GetBoundsRadius(), 1.0);
		float64 ComNudgeLen = Body.COMNudge.Size();
		bool bComOutsideBounds = ComNudgeLen > (BoundsRadius * 1.5);
		bool bBadInertiaScale = Body.InertiaTensorScale.X <= 0.0 || Body.InertiaTensorScale.Y <= 0.0 || Body.InertiaTensorScale.Z <= 0.0;
		bool bBadMassScale = Body.MassScale <= 0.0f || Body.MassScale > 1000.0f;

		if (bComOutsideBounds || bBadInertiaScale || bBadMassScale)
		{
			InvalidSetupCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetNumberField("comNudgeLengthCm", ComNudgeLen);
			Item.SetNumberField("boundsRadiusCm", BoundsRadius);
			Item.SetNumberField("massScale", Body.MassScale);
			Item.SetBoolField("comOutsideBounds", bComOutsideBounds);
			Item.SetBoolField("invalidInertiaScale", bBadInertiaScale);
			InvalidBodies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedBodies", AuditedBodies);
Report.SetNumberField("invalidSetupCount", InvalidSetupCount);
Report.SetArrayField("invalidBodies", InvalidBodies);

if (InvalidSetupCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} rigid bodies with invalid COMNudge, MassScale, or InertiaTensorScale.", InvalidSetupCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "COM and mass scale audit passed for {} simulating bodies.", AuditedBodies);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
