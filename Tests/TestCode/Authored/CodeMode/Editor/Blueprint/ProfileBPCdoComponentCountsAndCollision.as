/**
 * @version v1
 * @summary Audits Actor Blueprint CDO primitive components for excessive component counts and unnecessary overlap event generation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * profile-bp-cdo-component-counts-and-collision
 */
/**
 * @begin profile-bp-cdo-component-counts-and-collision
 * @summary Inspects UPrimitiveComponent subobjects on Actor Blueprint CDOs to flag bloated component counts and widespread GenerateOverlapEvents defaults.
 * @topic CodeMode
 */
TArray<UObject> BlueprintCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), BlueprintCDOs);

FJsonArray FlaggedActors;
int32 AuditedCDOs = 0;
int32 TotalPrimitiveComponents = 0;
int32 OverlapEnabledComponents = 0;

for (int32 Index = 0; Index < BlueprintCDOs.Num(); ++Index)
{
	AActor ActorCDO = Cast<AActor>(BlueprintCDOs[Index]);
	if (ActorCDO == nullptr)
	{
		continue;
	}

	AuditedCDOs += 1;
	TArray<UPrimitiveComponent> PrimComps;
	ActorCDO.GetComponentsByClass(PrimComps);
	TotalPrimitiveComponents += PrimComps.Num();

	int32 OverlapCount = 0;
	int32 PhysicsSimCount = 0;
	for (int32 CompIdx = 0; CompIdx < PrimComps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Comp = PrimComps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}
		if (Comp.GetGenerateOverlapEvents())
		{
			OverlapCount += 1;
			OverlapEnabledComponents += 1;
		}
		if (Comp.IsSimulatingPhysics())
		{
			PhysicsSimCount += 1;
		}
	}

	if (PrimComps.Num() >= 10 || OverlapCount >= 4)
	{
		FJsonObject Entry;
		Entry.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
		Entry.SetNumberField("primitiveComponentCount", PrimComps.Num());
		Entry.SetNumberField("overlapEnabledCount", OverlapCount);
		Entry.SetNumberField("physicsSimulatingCount", PhysicsSimCount);
		FlaggedActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedActorCDOs", AuditedCDOs);
Report.SetNumberField("totalPrimitiveComponents", TotalPrimitiveComponents);
Report.SetNumberField("overlapEnabledComponents", OverlapEnabledComponents);
Report.SetNumberField("flaggedActorCount", FlaggedActors.Num());
Report.SetArrayField("flaggedActors", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "Audited {} primitive components across {} Actor CDOs: {} have overlaps enabled.", TotalPrimitiveComponents, AuditedCDOs, OverlapEnabledComponents);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
