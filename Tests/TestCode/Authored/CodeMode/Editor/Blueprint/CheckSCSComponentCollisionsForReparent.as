/**
 * @version v1
 * @summary Detects SCS component name collisions against AngelScript DefaultComponent properties before reparenting Blueprints.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-scs-component-collisions-for-reparent
 */
/**
 * @begin check-scs-component-collisions-for-reparent
 * @summary Inspects BlueprintAudit::GetSCSNodes across /Game/Gameplay and compares SCS variable names against a target AngelScript class CDO's components.
 * @topic CodeMode
 */
FString TargetASClassName = CodeMode::SessionHas("ReparentTargetASClass")
	? CodeMode::SessionGet("ReparentTargetASClass")
	: "ASGameplayCharacterBase";

TSet<FString> TargetASComponentNames;
TArray<UClass> ActorClasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), ActorClasses);

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls != nullptr && Cls.GetName() == TargetASClassName)
	{
		AActor CDO = Cast<AActor>(Cls.GetDefaultObject(false));
		if (CDO != nullptr)
		{
			TArray<UActorComponent> DefaultComps;
			CDO.GetComponentsByClass(DefaultComps);
			for (int32 CIdx = 0; CIdx < DefaultComps.Num(); ++CIdx)
			{
				if (DefaultComps[CIdx] != nullptr)
				{
					TargetASComponentNames.Add(DefaultComps[CIdx].GetName());
				}
			}
		}
		break;
	}
}

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

FJsonArray Collisions;
int32 AuditedBlueprints = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	AuditedBlueprints += 1;
	TArray<FBlueprintSCSNodeInfo> SCSNodes;
	BlueprintAudit::GetSCSNodes(BP, SCSNodes);

	for (int32 SIdx = 0; SIdx < SCSNodes.Num(); ++SIdx)
	{
		FString CompName = SCSNodes[SIdx].VariableName;
		if (TargetASComponentNames.Contains(CompName))
		{
			FJsonObject Collision;
			Collision.SetStringField("blueprintPath", Asset.PackageName.ToString());
			Collision.SetStringField("scsVariableName", CompName);
			Collision.SetStringField("componentClass", SCSNodes[SIdx].ComponentClassName);
			Collisions.AddObject(Collision);
		}
	}
}

FJsonObject Report;
Report.SetStringField("targetASClass", TargetASClassName);
Report.SetNumberField("targetASDefaultComponentCount", TargetASComponentNames.Num());
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("collisionCount", Collisions.Num());
Report.SetArrayField("collisions", Collisions);

if (Collisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} SCS component name collisions against {} across {} Blueprints.", Collisions.Num(), TargetASClassName, AuditedBlueprints);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No SCS component collisions found against {} across {} Blueprints.", TargetASClassName, AuditedBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
