/**
 * @version v1
 * @summary Detects Blueprint CDOs overriding oversized inline array or map properties that should be moved into DataAssets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * detect-bpcdo-struct-array-override-bloat
 */
/**
 * @begin detect-bpcdo-struct-array-override-bloat
 * @summary Inspects serialized CDO property JSON sizes to flag Blueprints storing bloated inline container data directly on the CDO.
 * @topic CodeMode
 */
const int32 MaxCDOJsonBytes = 32768;

TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray BloatedCDOs;
TArray<FString> AllCategories;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	UObject CDO = ActorCDOs[Index];
	if (CDO == nullptr)
	{
		continue;
	}

	FString DumpJson;
	if (!Reflection::DumpObjectPropertiesToJson(CDO, AllCategories, true, DumpJson))
	{
		continue;
	}

	int32 ByteLength = DumpJson.Len();
	if (ByteLength > MaxCDOJsonBytes)
	{
		FJsonObject Item;
		Item.SetStringField("classPath", CDO.GetClass().GetPathName());
		Item.SetNumberField("overrideJsonBytes", ByteLength);
		BloatedCDOs.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprintCDOs", ActorCDOs.Num());
Report.SetNumberField("maxAllowedJsonBytes", MaxCDOJsonBytes);
Report.SetNumberField("bloatedCDOCount", BloatedCDOs.Num());
Report.SetArrayField("bloatedCDOs", BloatedCDOs);

if (BloatedCDOs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Blueprint CDOs exceeding {} bytes of serialized property overrides.", BloatedCDOs.Num(), MaxCDOJsonBytes);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Blueprint CDOs stayed within the {}-byte override budget.", ActorCDOs.Num(), MaxCDOJsonBytes);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
