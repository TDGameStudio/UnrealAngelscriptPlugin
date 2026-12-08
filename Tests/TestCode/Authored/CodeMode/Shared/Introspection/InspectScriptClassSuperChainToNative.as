/**
 * @version v1
 * @summary Walks GetSuperClass from every AngelScript class up to its nearest native C++ ancestor to audit script inheritance depth and base classes.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * inspect-script-class-super-chain-to-native
 */
/**
 * @begin inspect-script-class-super-chain-to-native
 * @summary Identifies script-backed UClasses via GetScriptModuleName and walks super classes until reaching a native C++ ancestor.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TMap<FString, int32> NativeBaseHistogram;
int32 ScriptClassCount = 0;
int32 DeepScriptChainCount = 0;
FJsonArray DeepScriptChains;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ModName = AngelscriptReflection::GetScriptModuleName(Cls);
	if (ModName.IsEmpty())
	{
		continue;
	}

	ScriptClassCount += 1;
	int32 ScriptSteps = 0;
	UClass Cursor = Cls;
	while (Cursor != nullptr && !AngelscriptReflection::GetScriptModuleName(Cursor).IsEmpty() && ScriptSteps < 32)
	{
		Cursor = Cursor.GetSuperClass();
		ScriptSteps += 1;
	}

	FString NativeBaseName = Cursor != nullptr ? Cursor.GetName() : "None";
	int32 Prev = NativeBaseHistogram.Contains(NativeBaseName) ? NativeBaseHistogram[NativeBaseName] : 0;
	NativeBaseHistogram.Add(NativeBaseName, Prev + 1);

	if (ScriptSteps >= 4)
	{
		DeepScriptChainCount += 1;
		if (DeepScriptChains.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("className", Cls.GetName());
			Item.SetStringField("moduleName", ModName);
			Item.SetNumberField("scriptInheritanceSteps", ScriptSteps);
			Item.SetStringField("nativeBase", NativeBaseName);
			DeepScriptChains.AddObject(Item);
		}
	}
}

FJsonArray NativeBaseBuckets;
for (auto& __Pair : NativeBaseHistogram)
{
	auto BaseName = __Pair.Key;
	auto Count = __Pair.Value;
	if (NativeBaseBuckets.Num() < 40)
	{
		FJsonObject Bucket;
		Bucket.SetStringField("nativeBase", BaseName);
		Bucket.SetNumberField("scriptDerivedCount", Count);
		NativeBaseBuckets.AddObject(Bucket);
	}
}

FJsonObject Report;
Report.SetNumberField("scriptClassCount", ScriptClassCount);
Report.SetNumberField("deepScriptChainCount", DeepScriptChainCount);
Report.SetArrayField("nativeBaseHistogram", NativeBaseBuckets);
Report.SetArrayField("deepScriptChains", DeepScriptChains);

UE_LOGFMT(LogAngelscript, Log, "Audited {} AngelScript class chains ({} with >=4 script inheritance hops).", ScriptClassCount, DeepScriptChainCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
