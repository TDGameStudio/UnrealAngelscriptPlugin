/**
 * @version v1
 * @summary Audits UPrimitiveComponent defaults on Actor Blueprint CDOs for wasteful overlap events paired with NoCollision profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BlueprintClass
 *
 * check-bpcdo-collision-and-overlap-defaults
 */
/**
 * @begin check-bpcdo-collision-and-overlap-defaults
 * @summary Inspects CDO-owned UPrimitiveComponents across Actor Blueprints to detect GenerateOverlapEvents mismatches against CollisionEnabled settings.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray Mismatches;
int32 CheckedComponents = 0;

for (int32 ActorIndex = 0; ActorIndex < ActorCDOs.Num(); ++ActorIndex)
{
	AActor ActorCDO = Cast<AActor>(ActorCDOs[ActorIndex]);
	if (ActorCDO == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> PrimComps;
	ActorCDO.GetComponentsByClass(PrimComps);

	for (int32 CompIndex = 0; CompIndex < PrimComps.Num(); ++CompIndex)
	{
		UPrimitiveComponent Prim = PrimComps[CompIndex];
		if (Prim == nullptr)
		{
			continue;
		}

		CheckedComponents += 1;
		bool bGenOverlaps = Prim.GetGenerateOverlapEvents();
		ECollisionEnabled CollisionMode = Prim.GetCollisionEnabled();
		FName ProfileName = Prim.GetCollisionProfileName();

		bool bOverlapWithNoCollision = bGenOverlaps && CollisionMode == ECollisionEnabled::NoCollision;
		bool bOverlapOnBlockAll = bGenOverlaps && ProfileName == FName("BlockAll");

		if (bOverlapWithNoCollision || bOverlapOnBlockAll)
		{
			FJsonObject Issue;
			Issue.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
			Issue.SetStringField("componentName", Prim.GetName().ToString());
			Issue.SetStringField("collisionProfile", ProfileName.ToString());
			Issue.SetBoolField("overlapWithNoCollision", bOverlapWithNoCollision);
			Issue.SetBoolField("overlapOnBlockAll", bOverlapOnBlockAll);
			Mismatches.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprintCDOs", ActorCDOs.Num());
Report.SetNumberField("checkedPrimitiveComponents", CheckedComponents);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Checked {} CDO primitive components across {} Blueprints; found {} overlap/collision mismatches.", CheckedComponents, ActorCDOs.Num(), Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
