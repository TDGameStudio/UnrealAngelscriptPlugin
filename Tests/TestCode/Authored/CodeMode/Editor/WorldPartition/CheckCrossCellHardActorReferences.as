/**
 * @version v1
 * @summary Detects hard actor-to-actor references crossing distant World Partition streaming cells that force-load unrelated map regions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-cross-cell-hard-actor-references
 */
/**
 * @begin check-cross-cell-hard-actor-references
 * @summary Cross-checks OFPA package hard dependencies via 3-arg IAssetRegistry::GetDependencies against actor world positions to flag cross-cell hard references.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for cross-cell hard actor reference audit.");
}

const float64 MaxSafeHardRefDistanceCm = 25600.0;

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

TMap<FName, FVector> CenterByPackage;
TMap<FName, FString> LabelByPackage;
for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	CenterByPackage.Add(Desc.ActorPackage, Desc.Bounds.GetCenter());
	LabelByPackage.Add(Desc.ActorPackage, FString::Format("{}", Desc.ActorLabel));
}

FAssetRegistryDependencyOptions HardOnlyOptions;
HardOnlyOptions.bIncludeHardPackageReferences = true;
HardOnlyOptions.bIncludeSoftPackageReferences = false;
HardOnlyOptions.bIncludeSearchableNames = false;
HardOnlyOptions.bIncludeHardManagementReferences = false;
HardOnlyOptions.bIncludeSoftManagementReferences = false;

int32 HardEdgesChecked = 0;
FJsonArray CrossCellViolations;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc SourceDesc = ActorDescs[Index];
	FVector SourceCenter = SourceDesc.Bounds.GetCenter();

	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(SourceDesc.ActorPackage, HardOnlyOptions, Dependencies);

	for (int32 DepIdx = 0; DepIdx < Dependencies.Num(); ++DepIdx)
	{
		FName TargetPkg = Dependencies[DepIdx];
		FVector TargetCenter;
		if (!CenterByPackage.Find(TargetPkg, TargetCenter))
		{
			continue;
		}

		HardEdgesChecked += 1;
		float64 DistCm = SourceCenter.Distance(TargetCenter);
		if (DistCm > MaxSafeHardRefDistanceCm)
		{
			FString TargetLabel = FString::Format("{}", TargetPkg);
			LabelByPackage.Find(TargetPkg, TargetLabel);

			FJsonObject Entry;
			Entry.SetStringField("sourceActor", FString::Format("{}", SourceDesc.ActorLabel));
			Entry.SetStringField("targetActor", TargetLabel);
			Entry.SetNumberField("distanceCm", DistCm);
			Entry.SetStringField("sourceGrid", FString::Format("{}", SourceDesc.RuntimeGrid));
			CrossCellViolations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("maxSafeHardRefDistanceCm", MaxSafeHardRefDistanceCm);
Report.SetNumberField("actorToActorHardEdgesChecked", HardEdgesChecked);
Report.SetNumberField("crossCellViolationCount", CrossCellViolations.Num());
Report.SetArrayField("crossCellViolations", CrossCellViolations);

if (CrossCellViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} cross-cell hard actor references exceeding {} cm.", CrossCellViolations.Num(), MaxSafeHardRefDistanceCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} actor-to-actor hard references with zero distant cross-cell links.", HardEdgesChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
