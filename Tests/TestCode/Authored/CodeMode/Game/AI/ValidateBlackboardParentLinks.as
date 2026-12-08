/**
 * @version v1
 * @summary Audits BlackboardData parent inheritance chains and instance-synced key definitions for shadowed names via Clang C++ internals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-blackboard-parent-links
 */
/**
 * @begin validate-blackboard-parent-links
 * @summary Inspects UBlackboardData assets bound to runtime AIControllers for duplicate shadowed key names and synced-key mismatches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Blackboard schema audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

TSet<FString> VisitedAssets;
FJsonArray SchemaIssues;
int32 UniqueAssetsAudited = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr || AI.GetBlackboardComponent() == nullptr)
	{
		continue;
	}

	UBlackboardData Asset = AI.GetBlackboardComponent().GetBlackboardAsset();
	if (Asset == nullptr)
	{
		continue;
	}

	FString AssetPath = Asset.GetPathName();
	if (VisitedAssets.Contains(AssetPath))
	{
		continue;
	}

	VisitedAssets.Add(AssetPath);
	UniqueAssetsAudited += 1;

	FBlackboardSchemaAudit Audit = Blackboard::InspectAssetSchema(Asset);
	if (Audit.ShadowedKeyCount > 0 || Audit.InvalidTypeKeyCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", AssetPath);
		Entry.SetNumberField("totalKeys", Audit.TotalKeyCount);
		Entry.SetNumberField("syncedKeys", Audit.SyncedKeyCount);
		Entry.SetNumberField("shadowedKeys", Audit.ShadowedKeyCount);
		Entry.SetNumberField("invalidTypeKeys", Audit.InvalidTypeKeyCount);
		Entry.SetNumberField("parentChainDepth", Audit.ParentChainDepth);
		SchemaIssues.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "BlackboardData {} has {} shadowed keys and {} invalid types.", AssetPath, Audit.ShadowedKeyCount, Audit.InvalidTypeKeyCount);
	}
}

FJsonObject Report;
Report.SetNumberField("uniqueBlackboardAssets", UniqueAssetsAudited);
Report.SetNumberField("assetsWithIssues", SchemaIssues.Num());
Report.SetArrayField("schemaIssues", SchemaIssues);

UE_LOGFMT(LogAngelscript, Log, "Blackboard schema audit: {} assets with issues out of {} unique BlackboardData assets.", SchemaIssues.Num(), UniqueAssetsAudited);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
