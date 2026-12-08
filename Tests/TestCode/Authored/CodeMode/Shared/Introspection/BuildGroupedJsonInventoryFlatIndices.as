/**
 * @version v1
 * @summary Groups registered UClass entries by outer package using flat intrusive index arrays (no nested containers) to build a structured JSON inventory.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * build-grouped-json-inventory-flat-indices
 */
/**
 * @begin build-grouped-json-inventory-flat-indices
 * @summary Uses head and next index arrays to group UClass names under their outer package without nested TArray or TMap containers.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TMap<FString, int32> PackageHeadIndex;
TArray<FString> NodeClassNames;
TArray<int32> NodeNextIndex;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	UObject OuterObj = Cls.GetOuter();
	FString Pkg = OuterObj != nullptr ? OuterObj.GetName().ToString() : "Unknown";

	int32 PrevHead = PackageHeadIndex.Contains(Pkg) ? PackageHeadIndex[Pkg] : -1;
	int32 NodeIdx = NodeClassNames.Num();
	NodeClassNames.Add(Cls.GetName().ToString());
	NodeNextIndex.Add(PrevHead);
	PackageHeadIndex.Add(Pkg, NodeIdx);
}

FJsonArray GroupedPackages;
TArray<FString> PackageHeadIndex_Keys;
PackageHeadIndex.GetKeys(PackageHeadIndex_Keys);
for (int32 PackageHeadIndex_Idx = 0; PackageHeadIndex_Idx < PackageHeadIndex_Keys.Num(); ++PackageHeadIndex_Idx)
{
	FString PkgName = PackageHeadIndex_Keys[PackageHeadIndex_Idx];
	int32 HeadIdx = PackageHeadIndex[PkgName];
	if (GroupedPackages.Num() >= 25)
	{
		break;
	}

	int32 Count = 0;
	FJsonArray SampleNames;
	int32 Cursor = HeadIdx;
	while (Cursor != -1)
	{
		Count += 1;
		if (SampleNames.Num() < 8)
		{
			SampleNames.AddString(NodeClassNames[Cursor]);
		}
		Cursor = NodeNextIndex[Cursor];
	}

	FJsonObject PkgObj;
	PkgObj.SetStringField("package", PkgName);
	PkgObj.SetNumberField("classCount", Count);
	PkgObj.SetArrayField("sampleClasses", SampleNames);
	GroupedPackages.AddObject(PkgObj);
}

FJsonObject Report;
Report.SetNumberField("totalClassesIndexed", NodeClassNames.Num());
Report.SetNumberField("uniquePackages", PackageHeadIndex.Num());
Report.SetArrayField("groupedPackages", GroupedPackages);

UE_LOGFMT(LogAngelscript, Log, "Grouped {} UClasses across {} packages using flat intrusive index lists.", NodeClassNames.Num(), PackageHeadIndex.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
