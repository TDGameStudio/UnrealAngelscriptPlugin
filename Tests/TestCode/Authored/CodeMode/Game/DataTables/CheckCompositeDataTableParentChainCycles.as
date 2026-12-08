/**
 * @version v1
 * @summary Audits UCompositeDataTable parent chains for null entries, duplicate parents, cyclic inheritance, and row-override shadowing.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTables
 *
 * check-composite-data-table-parent-chain-cycles
 */
/**
 * @begin check-composite-data-table-parent-chain-cycles
 * @summary Traverses UCompositeDataTable parent table arrays to flag null parent slots, duplicate references, cycles, and shadowed row counts.
 * @topic CodeMode
 */
TArray<FAssetData> CompositeAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("CompositeDataTable")), CompositeAssets);

FJsonArray ChainAnomalies;
FJsonArray OverrideSummaries;
int32 ScannedComposites = 0;

for (int32 i = 0; i < CompositeAssets.Num(); ++i)
{
	UCompositeDataTable Composite = Cast<UCompositeDataTable>(CompositeAssets[i].GetAsset());
	if (Composite == nullptr)
	{
		continue;
	}

	ScannedComposites++;
	FString CompositePath = Composite.GetPathName();
	TArray<UDataTable> Parents = Composite.GetParentTables();
	TSet<FString> SeenParentPaths;
	TMap<FName, FString> RowOriginTable;
	int32 ShadowedRowCount = 0;

	for (int32 p = 0; p < Parents.Num(); ++p)
	{
		UDataTable Parent = Parents[p];
		if (Parent == nullptr)
		{
			FJsonObject NullSlot;
			NullSlot.SetStringField("compositeTable", CompositePath);
			NullSlot.SetNumberField("slotIndex", p);
			NullSlot.SetStringField("issue", "NullParentEntry");
			ChainAnomalies.AddObject(NullSlot);
			continue;
		}

		FString ParentPath = Parent.GetPathName();
		if (ParentPath == CompositePath)
		{
			FJsonObject SelfCycle;
			SelfCycle.SetStringField("compositeTable", CompositePath);
			SelfCycle.SetStringField("parentTable", ParentPath);
			SelfCycle.SetStringField("issue", "SelfReferenceCycle");
			ChainAnomalies.AddObject(SelfCycle);
			continue;
		}

		if (SeenParentPaths.Contains(ParentPath))
		{
			FJsonObject DupParent;
			DupParent.SetStringField("compositeTable", CompositePath);
			DupParent.SetStringField("parentTable", ParentPath);
			DupParent.SetStringField("issue", "DuplicateParentTable");
			ChainAnomalies.AddObject(DupParent);
			continue;
		}
		SeenParentPaths.Add(ParentPath);

		TArray<FName> ParentRows = Parent.GetRowNames();
		for (int32 r = 0; r < ParentRows.Num(); ++r)
		{
			FName RowKey = ParentRows[r];
			if (RowOriginTable.Contains(RowKey))
			{
				ShadowedRowCount++;
				RowOriginTable[RowKey] = ParentPath;
			}
			else
			{
				RowOriginTable.Add(RowKey, ParentPath);
			}
		}
	}

	FJsonObject Summary;
	Summary.SetStringField("compositeTable", CompositePath);
	Summary.SetNumberField("parentCount", Parents.Num());
	Summary.SetNumberField("effectiveRowCount", Composite.GetRowNames().Num());
	Summary.SetNumberField("shadowedRowCount", ShadowedRowCount);
	OverrideSummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetNumberField("scannedCompositeTables", ScannedComposites);
Report.SetNumberField("anomalyCount", ChainAnomalies.Num());
Report.SetArrayField("anomalies", ChainAnomalies);
Report.SetArrayField("overrideSummaries", OverrideSummaries);

UE_LOGFMT(LogAngelscript, Log, "CompositeDataTable audit: {} composites inspected, {} parent-chain anomalies detected.", ScannedComposites, ChainAnomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
