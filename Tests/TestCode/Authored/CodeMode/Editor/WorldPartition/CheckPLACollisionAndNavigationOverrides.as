/**
 * @version v1
 * @summary Audits collision profiles, overlap events, and navigation-affecting flags on ISM components inside APackedLevelActor assemblies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-pla-collision-and-navigation-overrides
 */
/**
 * @begin check-pla-collision-and-navigation-overrides
 * @summary Scans APackedLevelActor ISM components for unnecessary overlap events, physics simulation flags, or missing navigation flags on walkable architecture.
 * @topic CodeMode
 */
TArray<APackedLevelActor> PackedActors;
GetAllActorsOfClass(PackedActors);

int32 AuditedIsms = 0;
int32 OverlapFlaggedCount = 0;
int32 NavDisabledBlockingCount = 0;
FJsonArray OverrideIssues;

for (int32 ActorIdx = 0; ActorIdx < PackedActors.Num(); ++ActorIdx)
{
	APackedLevelActor Pack = PackedActors[ActorIdx];
	if (Pack == nullptr)
	{
		continue;
	}

	TArray<UInstancedStaticMeshComponent> IsmComps;
	Pack.GetComponentsByClass(IsmComps);

	for (int32 CompIdx = 0; CompIdx < IsmComps.Num(); ++CompIdx)
	{
		UInstancedStaticMeshComponent Ism = IsmComps[CompIdx];
		if (Ism == nullptr)
		{
			continue;
		}

		AuditedIsms += 1;
		bool bOverlaps = Ism.GetGenerateOverlapEvents();
		bool bBlocks = Ism.GetCollisionEnabled() != ECollisionEnabled::NoCollision;
		bool bAffectsNav = Ism.CanEverAffectNavigation();
		FName Profile = Ism.GetCollisionProfileName();

		bool bFlagOverlap = bOverlaps;
		bool bFlagMissingNav = bBlocks && !bAffectsNav && Profile == FName("BlockAll");

		if (bFlagOverlap)
		{
			OverlapFlaggedCount += 1;
		}
		if (bFlagMissingNav)
		{
			NavDisabledBlockingCount += 1;
		}

		if (bFlagOverlap || bFlagMissingNav)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Pack.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Ism.GetName()));
			Entry.SetStringField("collisionProfile", FString::Format("{}", Profile));
			Entry.SetNumberField("materialCount", Ism.GetNumMaterials());
			Entry.SetBoolField("generatesOverlapEvents", bOverlaps);
			Entry.SetBoolField("missingNavigationFlag", bFlagMissingNav);
			OverrideIssues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("packedActorCount", PackedActors.Num());
Report.SetNumberField("auditedIsmComponents", AuditedIsms);
Report.SetNumberField("overlapEnabledIsmCount", OverlapFlaggedCount);
Report.SetNumberField("blockingWithoutNavCount", NavDisabledBlockingCount);
Report.SetArrayField("overrideIssues", OverrideIssues);

if (OverrideIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} PackedLevelActor ISM components ({} overlap-enabled, {} BlockAll without nav).", OverrideIssues.Num(), OverlapFlaggedCount, NavDisabledBlockingCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} PackedLevelActor ISM components with clean collision and navigation settings.", AuditedIsms);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
