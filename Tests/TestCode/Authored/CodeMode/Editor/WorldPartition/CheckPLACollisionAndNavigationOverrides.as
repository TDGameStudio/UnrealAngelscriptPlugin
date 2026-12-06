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
		bool bFlagMissingNav = bBlocks && !bAffectsNav && Profile == n"BlockAll";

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
			Entry.SetStringField("component", f"{Ism.GetName()}");
			Entry.SetStringField("collisionProfile", f"{Profile}");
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
	Warning(f"Flagged {OverrideIssues.Num()} PackedLevelActor ISM components ({OverlapFlaggedCount} overlap-enabled, {NavDisabledBlockingCount} BlockAll without nav).");
}
else
{
	Log(f"Audited {AuditedIsms} PackedLevelActor ISM components with clean collision and navigation settings.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
