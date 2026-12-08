/**
 * @version v1
 * @summary Measures UObject outer-chain nesting depth and instanced subobject counts inside package export tables to flag deep graphs that slow FLinkerLoad::CreateExport.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SerializationMemory
 *
 * profile-subobject-outer-chain-ser-depth
 */
/**
 * @begin profile-subobject-outer-chain-ser-depth
 * @summary Walks FObjectExport::OuterIndex chains via FPackageReader to detect packages with subobject nesting depth exceeding 8 levels or over 500 subobject exports.
 * @topic CodeMode
 */
const int32 MaxOuterDepth = 8;
const int32 MaxSubobjectExports = 500;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> SeenPackages;
FJsonArray DeepGraphPackages;
int32 GlobalMaxDepth = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName PackageName = Assets[Index].PackageName;
	if (SeenPackages.Contains(PackageName))
	{
		continue;
	}
	SeenPackages.Add(PackageName);

	FPackageReader Reader;
	if (!Reader.OpenPackageFile(PackageName))
	{
		continue;
	}

	TArray<FObjectExport> Exports;
	Reader.GetExportMap(Exports);

	int32 PkgMaxDepth = 0;
	FString DeepestExportName;

	for (int32 e = 0; e < Exports.Num(); ++e)
	{
		int32 Depth = 0;
		FPackageIndex CurOuter = Exports[e].OuterIndex;
		while (CurOuter.IsExport() && Depth < 64)
		{
			int32 ParentIdx = CurOuter.ToExport();
			if (ParentIdx < 0 || ParentIdx >= Exports.Num())
			{
				break;
			}
			Depth += 1;
			CurOuter = Exports[ParentIdx].OuterIndex;
		}

		if (Depth > PkgMaxDepth)
		{
			PkgMaxDepth = Depth;
			DeepestExportName = FString::Format("{}", Exports[e].ObjectName);
		}
	}

	if (PkgMaxDepth > GlobalMaxDepth)
	{
		GlobalMaxDepth = PkgMaxDepth;
	}

	if (PkgMaxDepth > MaxOuterDepth || Exports.Num() > MaxSubobjectExports)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", PackageName));
		Item.SetNumberField("totalExports", Exports.Num());
		Item.SetNumberField("maxOuterDepth", PkgMaxDepth);
		Item.SetStringField("deepestExportName", DeepestExportName);
		DeepGraphPackages.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("globalMaxOuterDepth", GlobalMaxDepth);
Report.SetNumberField("flaggedPackageCount", DeepGraphPackages.Num());
Report.SetArrayField("flaggedPackages", DeepGraphPackages);

if (DeepGraphPackages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Outer-chain audit flagged {} packages with deep subobject nesting (peak depth {}) or > {} exports.", DeepGraphPackages.Num(), GlobalMaxDepth, MaxSubobjectExports);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} packages maintain shallow outer chains (peak depth {}).", SeenPackages.Num(), GlobalMaxDepth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
