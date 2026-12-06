/**
 * @version v1
 * @summary Groups registered UClass entries by outer package using flat intrusive index arrays (no nested containers) to build a structured JSON inventory.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:EngineIntrospection
 *
 * build-grouped-json-inventory-with-flat-index-lists
 */
/**
 * @begin build-grouped-json-inventory-with-flat-index-lists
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
	FString Pkg = OuterObj != nullptr ? OuterObj.GetName() : "Unknown";

	int32 PrevHead = PackageHeadIndex.Contains(Pkg) ? PackageHeadIndex[Pkg] : -1;
	int32 NodeIdx = NodeClassNames.Num();
	NodeClassNames.Add(Cls.GetName());
	NodeNextIndex.Add(PrevHead);
	PackageHeadIndex.Add(Pkg, NodeIdx);
}

FJsonArray GroupedPackages;
for (auto PkgName, auto HeadIdx : PackageHeadIndex)
{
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

Log(f"Grouped {NodeClassNames.Num()} UClasses across {PackageHeadIndex.Num()} packages using flat intrusive index lists.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
