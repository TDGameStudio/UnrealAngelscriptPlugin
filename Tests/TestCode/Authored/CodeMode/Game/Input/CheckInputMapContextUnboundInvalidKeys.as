/**
 * @version v1
 * @summary Audits UInputMappingContext assets for null actions, invalid keys, empty contexts, and duplicate action-key pairs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EnhancedInput
 *
 * check-input-map-context-unbound-invalid-keys
 */
/**
 * @begin check-input-map-context-unbound-invalid-keys
 * @summary Iterates all UInputMappingContext assets using GetMappingCount and GetMapping to flag null actions, invalid keys, and exact duplicate mappings.
 * @topic CodeMode
 */
TArray<FAssetData> ContextAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/EnhancedInput"), FName("InputMappingContext")), ContextAssets);

FJsonArray EmptyContexts;
FJsonArray InvalidMappings;
FJsonArray DuplicatePairs;
int32 ScannedContexts = 0;
int32 TotalMappings = 0;

for (int32 i = 0; i < ContextAssets.Num(); ++i)
{
	UInputMappingContext Context = Cast<UInputMappingContext>(ContextAssets[i].GetAsset());
	if (Context == nullptr)
	{
		continue;
	}

	ScannedContexts++;
	FString ContextPath = Context.GetPathName();
	int32 Count = Context.GetMappingCount();
	TotalMappings += Count;

	if (Count == 0)
	{
		EmptyContexts.AddString(ContextPath);
		continue;
	}

	TSet<FString> SeenActionKeyPairs;
	for (int32 m = 0; m < Count; ++m)
	{
		FEnhancedActionKeyMapping Mapping = Context.GetMapping(m);
		const UInputAction Action = Mapping.GetAction();
		FKey MappedKey = Mapping.GetKey();
		bool bNullAction = (Action == nullptr);
		bool bInvalidKey = !MappedKey.IsValid();

		if (bNullAction || bInvalidKey)
		{
			FJsonObject InvalidItem;
			InvalidItem.SetStringField("context", ContextPath);
			InvalidItem.SetNumberField("mappingIndex", m);
			InvalidItem.SetBoolField("nullAction", bNullAction);
			InvalidItem.SetBoolField("invalidKey", bInvalidKey);
			InvalidItem.SetStringField("action", bNullAction ? "None" : Action.GetName().ToString());
			InvalidItem.SetStringField("key", MappedKey.GetKeyName().ToString());
			InvalidMappings.AddObject(InvalidItem);
			continue;
		}

		FString PairKey = FString::Format("{}|{}", Action.GetPathName(), MappedKey.GetKeyName().ToString());
		if (SeenActionKeyPairs.Contains(PairKey))
		{
			FJsonObject DupItem;
			DupItem.SetStringField("context", ContextPath);
			DupItem.SetStringField("action", Action.GetName().ToString());
			DupItem.SetStringField("key", MappedKey.GetKeyName().ToString());
			DuplicatePairs.AddObject(DupItem);
		}
		else
		{
			SeenActionKeyPairs.Add(PairKey);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedContexts", ScannedContexts);
Report.SetNumberField("totalMappings", TotalMappings);
Report.SetNumberField("emptyContextCount", EmptyContexts.Num());
Report.SetNumberField("invalidMappingCount", InvalidMappings.Num());
Report.SetNumberField("duplicatePairCount", DuplicatePairs.Num());
Report.SetArrayField("emptyContexts", EmptyContexts);
Report.SetArrayField("invalidMappings", InvalidMappings);
Report.SetArrayField("duplicatePairs", DuplicatePairs);

UE_LOGFMT(LogAngelscript, Log, "EnhancedInput IMC audit: {} contexts ({} mappings); {} empty, {} invalid, {} exact duplicates.", ScannedContexts, TotalMappings, EmptyContexts.Num(), InvalidMappings.Num(), DuplicatePairs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
