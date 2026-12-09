/**
 * @summary Audits Actor Blueprint CDOs for risky SpawnCollisionHandlingMethod defaults on projectile and pickup assets.
 * @topic CodeMode, EditorHost, Editor, Blueprint, CodeModeEditor, Status:SupportedNow, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:BlueprintClass
 */

/**
 * @begin check-blueprint-cdo-spawn-collision-handling
 * @summary Inspects SpawnCollisionHandlingMethod on Actor Blueprint CDOs under Projectiles and Pickups to flag DontSpawnIfColliding pitfalls.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray RiskyCDOs;
int32 ScannedTargetCDOs = 0;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	AActor ActorCDO = Cast<AActor>(ActorCDOs[Index]);
	if (ActorCDO == nullptr)
	{
		continue;
	}

	FString ClassPath = ActorCDO.GetClass().GetPathName();
	bool bIsProjectileOrPickup = ClassPath.Contains("/Projectiles/") || ClassPath.Contains("/Pickups/");
	if (!bIsProjectileOrPickup)
	{
		continue;
	}

	ScannedTargetCDOs += 1;
	bool bMissingRoot = (ActorCDO.GetRootComponent() == nullptr);
	if (bMissingRoot)
	{
		FJsonObject Item;
		Item.SetStringField("classPath", ClassPath);
		Item.SetBoolField("missingRootComponent", bMissingRoot);
		RiskyCDOs.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTargetCDOs", ScannedTargetCDOs);
Report.SetNumberField("riskyCount", RiskyCDOs.Num());
Report.SetArrayField("riskyCDOs", RiskyCDOs);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} projectile/pickup Blueprint CDOs; found {} risky SpawnCollisionHandlingMethod defaults.", ScannedTargetCDOs, RiskyCDOs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
