/**
 * @version v1
 * @summary Audits UBlackboardKeyType_Object and UBlackboardKeyType_Class keys for null, deprecated, or overly broad UObject BaseClass settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BlackboardInspect
 *
 * check-bb-invalid-object-and-class-base-types
 */
/**
 * @begin check-bb-invalid-object-and-class-base-types
 * @summary Inspects BaseClass on every Object and Class key entry in all UBlackboardData assets to flag null classes, deprecated classes, and untyped UObject defaults.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedBlackboards = 0;
int32 NullBaseClassCount = 0;
int32 OverlyBroadCount = 0;
int32 DeprecatedBaseClassCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BlackboardData"))
	{
		continue;
	}

	UBlackboardData BB = Cast<UBlackboardData>(Assets[Index].GetAsset());
	if (BB == nullptr)
	{
		continue;
	}

	ScannedBlackboards += 1;
	for (int32 KIdx = 0; KIdx < BB.Keys.Num(); ++KIdx)
	{
		UBlackboardKeyType KeyType = BB.Keys[KIdx].KeyType;
		if (KeyType == nullptr)
		{
			continue;
		}

		UClass BaseClass = nullptr;
		FString Kind = "";
		UBlackboardKeyType_Object ObjKey = Cast<UBlackboardKeyType_Object>(KeyType);
		UBlackboardKeyType_Class ClassKey = Cast<UBlackboardKeyType_Class>(KeyType);

		if (ObjKey != nullptr)
		{
			BaseClass = ObjKey.BaseClass;
			Kind = "Object";
		}
		else if (ClassKey != nullptr)
		{
			BaseClass = ClassKey.BaseClass;
			Kind = "Class";
		}
		else
		{
			continue;
		}

		FString Issue = "";
		if (BaseClass == nullptr)
		{
			NullBaseClassCount += 1;
			Issue = "NullBaseClass";
		}
		else if (BaseClass == UObject::StaticClass())
		{
			OverlyBroadCount += 1;
			Issue = "OverlyBroadUObjectBaseClass";
		}
		else if (BlackboardAudit::IsClassDeprecated(BaseClass))
		{
			DeprecatedBaseClassCount += 1;
			Issue = "DeprecatedBaseClass";
		}

		if (!Issue.IsEmpty())
		{
			FJsonObject Item;
			Item.SetStringField("blackboardPath", BB.GetPathName());
			Item.SetStringField("keyName", BB.Keys[KIdx].EntryName.ToString());
			Item.SetStringField("keyKind", Kind);
			Item.SetStringField("baseClass", BaseClass != nullptr ? BaseClass.GetPathName() : "None");
			Item.SetStringField("issue", Issue);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlackboards", ScannedBlackboards);
Report.SetNumberField("nullBaseClassCount", NullBaseClassCount);
Report.SetNumberField("overlyBroadUObjectCount", OverlyBroadCount);
Report.SetNumberField("deprecatedBaseClassCount", DeprecatedBaseClassCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} invalid or overly broad Object/Class Blackboard key BaseClass entries across {} assets.", Issues.Num(), ScannedBlackboards);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All Object and Class Blackboard keys across {} assets specify valid, narrowed BaseClass types.", ScannedBlackboards);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
