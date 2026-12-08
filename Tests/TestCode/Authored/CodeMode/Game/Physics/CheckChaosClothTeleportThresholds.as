/**
 * @version v1
 * @summary Audits Chaos Cloth teleport distance and rotation reset thresholds to prevent stretched garments after fast-travel or root-motion snaps.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * check-chaos-cloth-teleport-thresholds
 */
/**
 * @begin check-chaos-cloth-teleport-thresholds
 * @summary Inspects TeleportDistanceThreshold, TeleportRotationThreshold, and recent teleport spike counts on cloth-enabled skeletal meshes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth teleport reset threshold audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCloth = 0;
int32 BadTeleportConfigCount = 0;
FJsonArray FlaggedComponents;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelMeshes;
	Actor.GetComponentsByClass(SkelMeshes);
	for (int32 CompIdx = 0; CompIdx < SkelMeshes.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelMeshes[CompIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		FChaosClothTeleportConfig TpCfg = ChaosClothDebug::GetTeleportConfig(Skel);
		if (!TpCfg.bHasActiveCloth)
		{
			continue;
		}

		AuditedCloth++;
		bool bDisabledDistanceReset = TpCfg.TeleportDistanceThreshold <= 0.0f;
		bool bTooTightReset = TpCfg.TeleportDistanceThreshold > 0.0f && TpCfg.TeleportDistanceThreshold < 50.0f;
		bool bExcessiveResets = TpCfg.ResetsInLastSecond >= 3;

		if (bDisabledDistanceReset || bTooTightReset || bExcessiveResets)
		{
			BadTeleportConfigCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("teleportDistanceThreshold", TpCfg.TeleportDistanceThreshold);
			Item.SetNumberField("teleportRotationThreshold", TpCfg.TeleportRotationThreshold);
			Item.SetNumberField("resetsInLastSecond", TpCfg.ResetsInLastSecond);
			FlaggedComponents.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedClothMeshes", AuditedCloth);
Report.SetNumberField("badTeleportConfigCount", BadTeleportConfigCount);
Report.SetArrayField("flaggedComponents", FlaggedComponents);

if (BadTeleportConfigCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Cloth meshes with disabled, overly tight, or thrashing teleport reset thresholds.", BadTeleportConfigCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated Chaos Cloth teleport reset thresholds across {} active cloth meshes.", AuditedCloth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
