/**
 * @version v1
 * @summary Aggregates UEditorValidatorSubsystem errors and warnings across content domains grouped by top-level folder owner and validator class.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * aggregate-validator-diagnostics-by-rule-and-owner
 */
/**
 * @begin aggregate-validator-diagnostics-by-rule-and-owner
 * @summary Runs DataValidation across multiple content folders and tallies FDataValidationContext diagnostics by domain folder and validator rule name.
 * @topic CodeMode
 */
UEditorValidatorSubsystem ValidatorSubsystem = UEditorValidatorSubsystem::Get();
if (ValidatorSubsystem == nullptr)
{
	Throw("UEditorValidatorSubsystem is unavailable.");
}

TArray<FName> Domains;
Domains.Add(FName("/Game/Characters"));
Domains.Add(FName("/Game/Weapons"));
Domains.Add(FName("/Game/Environments"));
Domains.Add(FName("/Game/UI"));

TMap<FString, int32> ErrorsByDomain;
TMap<FString, int32> WarningsByDomain;
TMap<FString, int32> HitsByValidatorClass;
int32 TotalAssetsAudited = 0;

for (int32 DomIdx = 0; DomIdx < Domains.Num(); ++DomIdx)
{
	FName DomainPath = Domains[DomIdx];
	FString DomainKey = FString::Format("{}", DomainPath);
	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPath(DomainPath, Assets, true);

	int32 DomainErrors = 0;
	int32 DomainWarnings = 0;

	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		TotalAssetsAudited += 1;
		TArray<FString> TriggeredValidators;
		int32 ErrCount = 0;
		int32 WarnCount = 0;
		ValidatorSubsystem.RunDetailedAssetValidation(Assets[AssetIdx], ErrCount, WarnCount, TriggeredValidators);

		DomainErrors += ErrCount;
		DomainWarnings += WarnCount;

		for (int32 ValIdx = 0; ValIdx < TriggeredValidators.Num(); ++ValIdx)
		{
			FString ValName = TriggeredValidators[ValIdx];
			int32 PrevHits = 0;
			HitsByValidatorClass.Find(ValName, PrevHits);
			HitsByValidatorClass.Add(ValName, PrevHits + 1);
		}
	}

	ErrorsByDomain.Add(DomainKey, DomainErrors);
	WarningsByDomain.Add(DomainKey, DomainWarnings);
}

FJsonObject DomainStats;
for (auto& __Pair : ErrorsByDomain)
{
	auto DomName = __Pair.Key;
	auto ErrTotal = __Pair.Value;
	int32 WarnTotal = 0;
	WarningsByDomain.Find(DomName, WarnTotal);
	FJsonObject Entry;
	Entry.SetNumberField("errors", ErrTotal);
	Entry.SetNumberField("warnings", WarnTotal);
	DomainStats.SetObjectField(DomName, Entry);
}

FJsonObject ValidatorHistogram;
for (auto& __Pair : HitsByValidatorClass)
{
	auto ValClass = __Pair.Key;
	auto HitCount = __Pair.Value;
	ValidatorHistogram.SetNumberField(ValClass, HitCount);
}

FJsonObject Report;
Report.SetNumberField("domainsAudited", Domains.Num());
Report.SetNumberField("totalAssetsAudited", TotalAssetsAudited);
Report.SetObjectField("diagnosticsByDomain", DomainStats);
Report.SetObjectField("hitsByValidatorClass", ValidatorHistogram);

UE_LOGFMT(LogAngelscript, Log, "Aggregated validator diagnostics across {} content domains ({} assets).", Domains.Num(), TotalAssetsAudited);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
