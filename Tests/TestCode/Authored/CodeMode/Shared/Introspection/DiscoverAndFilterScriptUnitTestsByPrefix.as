/**
 * @version v1
 * @summary Discovers registered AngelScript tests via UAngelscriptTestToolset and categorizes unit versus integration tests by suite prefix.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ScriptTestToolset
 *
 * discover-and-filter-script-unit-tests-by-prefix
 */
/**
 * @begin discover-and-filter-script-unit-tests-by-prefix
 * @summary Lists AngelScript test descriptors matching core prefixes and builds a module-grouped inventory without executing test bodies.
 * @topic CodeMode
 */
TArray<FAngelscriptTestDescriptor> DiscoveredTests;
UAngelscriptTestToolset::ListTests("Angelscript.", DiscoveredTests);

int32 UnitTestCount = 0;
int32 IntegrationTestCount = 0;
TMap<FString, int32> ModuleCounts;
FJsonArray SampleTests;

for (int32 Index = 0; Index < DiscoveredTests.Num(); ++Index)
{
	FAngelscriptTestDescriptor Desc = DiscoveredTests[Index];
	if (Desc.bIsIntegrationTest)
	{
		IntegrationTestCount += 1;
	}
	else
	{
		UnitTestCount += 1;
	}

	int32 Prev = ModuleCounts.Contains(Desc.ModuleName) ? ModuleCounts[Desc.ModuleName] : 0;
	ModuleCounts.Add(Desc.ModuleName, Prev + 1);

	if (SampleTests.Num() < 40)
	{
		FJsonObject Item;
		Item.SetStringField("testName", Desc.TestName);
		Item.SetStringField("moduleName", Desc.ModuleName);
		Item.SetBoolField("isIntegration", Desc.bIsIntegrationTest);
		SampleTests.AddObject(Item);
	}
}

FJsonArray ModuleHistogram;
for (auto& __Pair : ModuleCounts)
{
	auto ModName = __Pair.Key;
	auto Count = __Pair.Value;
	FJsonObject Bucket;
	Bucket.SetStringField("moduleName", ModName);
	Bucket.SetNumberField("testCount", Count);
	ModuleHistogram.AddObject(Bucket);
}

FJsonObject Report;
Report.SetNumberField("totalDiscovered", DiscoveredTests.Num());
Report.SetNumberField("unitTestCount", UnitTestCount);
Report.SetNumberField("integrationTestCount", IntegrationTestCount);
Report.SetNumberField("uniqueTestModules", ModuleCounts.Num());
Report.SetArrayField("moduleHistogram", ModuleHistogram);
Report.SetArrayField("sampleTests", SampleTests);

UE_LOGFMT(LogAngelscript, Log, "Discovered {} AngelScript tests ({} unit, {} integration across {} modules).", DiscoveredTests.Num(), UnitTestCount, IntegrationTestCount, ModuleCounts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
