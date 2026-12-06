/**
 * @version v1
 * @summary Parses DefaultEngine.ini for GameInstance, GameMode, and default map paths and verifies every referenced asset resolves in AssetRegistry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * validate-default-game-ini-game-instance-and-modes
 */
/**
 * @begin validate-default-game-ini-game-instance-and-modes
 * @summary Extracts GameInstanceClass, GlobalDefaultGameMode, GameDefaultMap, and ServerDefaultMap from DefaultEngine.ini and validates asset existence.
 * @topic CodeMode
 */
FString EngineIniPath = FPaths::ProjectConfigDir() + "DefaultEngine.ini";
FString IniText;
bool bLoaded = FFileHelper::LoadFileToString(IniText, EngineIniPath);

TArray<FString> TargetKeys;
TargetKeys.Add("GameInstanceClass");
TargetKeys.Add("GlobalDefaultGameMode");
TargetKeys.Add("GameDefaultMap");
TargetKeys.Add("ServerDefaultMap");
TargetKeys.Add("TransitionMap");

TMap<FString, FString> ExtractedValues;
if (bLoaded)
{
	TArray<FString> Lines;
	IniText.ParseIntoArrayLines(Lines, true);
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		FString Line = Lines[i].TrimStartAndEnd();
		if (Line.IsEmpty() || Line.StartsWith(";") || Line.StartsWith("["))
		{
			continue;
		}
		int32 EqIdx = Line.Find("=");
		if (EqIdx <= 0)
		{
			continue;
		}
		FString Key = Line.Left(EqIdx).TrimStartAndEnd();
		FString Val = Line.RightChop(EqIdx + 1).TrimStartAndEnd();
		if (TargetKeys.Contains(Key))
		{
			ExtractedValues.Add(Key, Val);
		}
	}
}

FJsonArray CheckedEntries;
int32 MissingCount = 0;

for (auto Key, auto Val : ExtractedValues)
{
	bool bIsScriptClass = Val.StartsWith("/Script/");
	bool bExists = bIsScriptClass;
	if (!bIsScriptClass && !Val.IsEmpty())
	{
		FString CleanPath = Val.Replace("_C", "");
		bExists = UEditorAssetSubsystem::Get().DoesAssetExist(CleanPath);
	}
	if (!bExists && !Val.IsEmpty())
	{
		MissingCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("key", Key);
	Item.SetStringField("value", Val);
	Item.SetBoolField("isNativeScript", bIsScriptClass);
	Item.SetBoolField("resolved", bExists);
	CheckedEntries.AddObject(Item);
}

FJsonObject Report;
Report.SetBoolField("iniLoaded", bLoaded);
Report.SetBoolField("passed", bLoaded && MissingCount == 0);
Report.SetNumberField("checkedCount", ExtractedValues.Num());
Report.SetNumberField("missingCount", MissingCount);
Report.SetArrayField("entries", CheckedEntries);

Log(f"Validated {ExtractedValues.Num()} GameMapsSettings references in DefaultEngine.ini: {MissingCount} missing.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
