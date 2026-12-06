/**
 * @version v1
 * @summary Audits Actor Blueprint CDOs for risky SpawnCollisionHandlingMethod defaults on projectile and pickup assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:BlueprintClass
 *
 * audit-blueprint-cdo-spawn-collision-handling
 */
/**
 * @begin audit-blueprint-cdo-spawn-collision-handling
 * @summary Inspects SpawnCollisionHandlingMethod on Actor Blueprint CDOs under Projectiles and Pickups to flag DontSpawnIfColliding pitfalls.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
AssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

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
	ESpawnActorCollisionHandlingMethod Method = ActorCDO.SpawnCollisionHandlingMethod;
	if (Method == ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding || Method == ESpawnActorCollisionHandlingMethod::Undefined)
	{
		FJsonObject Item;
		Item.SetStringField("classPath", ClassPath);
		Item.SetNumberField("spawnCollisionMethodEnum", int32(Method));
		RiskyCDOs.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTargetCDOs", ScannedTargetCDOs);
Report.SetNumberField("riskyCount", RiskyCDOs.Num());
Report.SetArrayField("riskyCDOs", RiskyCDOs);

Log(f"Scanned {ScannedTargetCDOs} projectile/pickup Blueprint CDOs; found {RiskyCDOs.Num()} risky SpawnCollisionHandlingMethod defaults.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
