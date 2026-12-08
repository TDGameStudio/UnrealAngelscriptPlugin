/**
 * @version v1
 * @summary Validates MetaHuman UDNAAsset file versions, RigLogic behavior layer completeness, and source DNA path hygiene.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MetaHumanRigLogic
 *
 * check-mh-dna-asset-calibration-and-version
 */
/**
 * @begin check-mh-dna-asset-calibration-and-version
 * @summary Inspects all project UDNAAsset files for outdated DNA schema versions, missing behavior layers, or empty source file provenance.
 * @topic CodeMode
 */
int32 MinDnaFormatGeneration = 2;

TArray<FAssetData> DnaAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/RigLogicModule"), FName("DNAAsset")), DnaAssets);

FJsonArray InvalidDnaAssets;
int32 InspectedCount = 0;

for (int32 Index = 0; Index < DnaAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", DnaAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UDNAAsset Dna = Cast<UDNAAsset>(DnaAssets[Index].GetAsset());
	if (Dna == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	int32 FormatGeneration = MetaHumanAudit::GetDnaFileFormatGeneration(Dna);
	bool bHasBehaviorLayer = MetaHumanAudit::HasDnaBehaviorLayer(Dna);
	bool bHasGeometryLayer = MetaHumanAudit::HasDnaGeometryLayer(Dna);
	FString DnaFileName = MetaHumanAudit::GetDnaSourceFileName(Dna);

	if (FormatGeneration < MinDnaFormatGeneration || !bHasBehaviorLayer || !bHasGeometryLayer || DnaFileName.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("dnaPath", Dna.GetPathName());
		Entry.SetNumberField("formatGeneration", FormatGeneration);
		Entry.SetBoolField("hasBehaviorLayer", bHasBehaviorLayer);
		Entry.SetBoolField("hasGeometryLayer", bHasGeometryLayer);
		Entry.SetStringField("sourceDnaFileName", DnaFileName);
		InvalidDnaAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedDnaAssets", InspectedCount);
Report.SetNumberField("minDnaFormatGeneration", MinDnaFormatGeneration);
Report.SetNumberField("invalidDnaCount", InvalidDnaAssets.Num());
Report.SetArrayField("invalidDnaAssets", InvalidDnaAssets);

if (InvalidDnaAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DNA calibration audit found {} UDNAAsset files with outdated versions or missing RigLogic layers.", InvalidDnaAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UDNAAsset files pass DNA generation and RigLogic layer completeness checks.", InspectedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
