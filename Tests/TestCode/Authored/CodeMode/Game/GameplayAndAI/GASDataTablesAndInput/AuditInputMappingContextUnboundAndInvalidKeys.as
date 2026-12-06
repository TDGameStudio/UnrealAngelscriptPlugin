/**
 * @version v1
 * @summary Audits UInputMappingContext assets for null actions, invalid keys, empty contexts, and duplicate action-key pairs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:EnhancedInput
 *
 * audit-input-mapping-context-unbound-and-invalid-keys
 */
/**
 * @begin audit-input-mapping-context-unbound-and-invalid-keys
 * @summary Iterates all UInputMappingContext assets using GetMappingCount and GetMapping to flag null actions, invalid keys, and exact duplicate mappings.
 * @topic CodeMode
 */
TArray<FAssetData> ContextAssets;
AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/EnhancedInput", n"InputMappingContext"), ContextAssets);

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
		bool bNullAction = (Mapping.Action == nullptr);
		bool bInvalidKey = !Mapping.Key.IsValid();

		if (bNullAction || bInvalidKey)
		{
			FJsonObject InvalidItem;
			InvalidItem.SetStringField("context", ContextPath);
			InvalidItem.SetNumberField("mappingIndex", m);
			InvalidItem.SetBoolField("nullAction", bNullAction);
			InvalidItem.SetBoolField("invalidKey", bInvalidKey);
			InvalidItem.SetStringField("action", bNullAction ? "None" : Mapping.Action.GetName());
			InvalidItem.SetStringField("key", Mapping.Key.GetKeyName().ToString());
			InvalidMappings.AddObject(InvalidItem);
			continue;
		}

		FString PairKey = f"{Mapping.Action.GetPathName()}|{Mapping.Key.GetKeyName().ToString()}";
		if (SeenActionKeyPairs.Contains(PairKey))
		{
			FJsonObject DupItem;
			DupItem.SetStringField("context", ContextPath);
			DupItem.SetStringField("action", Mapping.Action.GetName());
			DupItem.SetStringField("key", Mapping.Key.GetKeyName().ToString());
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

Log(f"EnhancedInput IMC audit: {ScannedContexts} contexts ({TotalMappings} mappings); {EmptyContexts.Num()} empty, {InvalidMappings.Num()} invalid, {DuplicatePairs.Num()} exact duplicates.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
