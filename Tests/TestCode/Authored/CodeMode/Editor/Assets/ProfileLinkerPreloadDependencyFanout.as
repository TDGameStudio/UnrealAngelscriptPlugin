/**
 * @version v1
 * @summary Audits Event-Driven Loader preload dependency counts per export via FPackageReader to detect streaming fan-out hotspots.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * profile-linker-preload-dependency-fanout
 */
/**
 * @begin profile-linker-preload-dependency-fanout
 * @summary Reads SerializationBeforeSerialization and CreateBeforeSerialization dependency counts from FObjectExport headers to flag exports exceeding the EDL fan-out threshold.
 * @topic CodeMode
 */
const int32 MaxPreloadFanout = 128;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> SeenPackages;
FJsonArray FanoutHotspots;
int32 MaxObservedFanout = 0;
int32 TotalExportsScanned = 0;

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
	TotalExportsScanned += Exports.Num();

	for (int32 ExpIdx = 0; ExpIdx < Exports.Num(); ++ExpIdx)
	{
		FObjectExport Exp = Exports[ExpIdx];
		int32 TotalDeps = Exp.SerializationBeforeSerializationDependencies
			+ Exp.CreateBeforeSerializationDependencies
			+ Exp.SerializationBeforeCreateDependencies
			+ Exp.CreateBeforeCreateDependencies;

		if (TotalDeps > MaxObservedFanout)
		{
			MaxObservedFanout = TotalDeps;
		}

		if (TotalDeps > MaxPreloadFanout)
		{
			FJsonObject Hotspot;
			Hotspot.SetStringField("packageName", FString::Format("{}", PackageName));
			Hotspot.SetStringField("exportName", FString::Format("{}", Exp.ObjectName));
			Hotspot.SetNumberField("totalPreloadDeps", TotalDeps);
			Hotspot.SetNumberField("serBeforeSer", Exp.SerializationBeforeSerializationDependencies);
			Hotspot.SetNumberField("createBeforeSer", Exp.CreateBeforeSerializationDependencies);
			Hotspot.SetNumberField("serBeforeCreate", Exp.SerializationBeforeCreateDependencies);
			Hotspot.SetNumberField("createBeforeCreate", Exp.CreateBeforeCreateDependencies);
			FanoutHotspots.AddObject(Hotspot);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("totalExportsScanned", TotalExportsScanned);
Report.SetNumberField("maxPreloadFanoutThreshold", MaxPreloadFanout);
Report.SetNumberField("maxObservedFanout", MaxObservedFanout);
Report.SetNumberField("hotspotCount", FanoutHotspots.Num());
Report.SetArrayField("hotspots", FanoutHotspots);

if (FanoutHotspots.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "EDL preload audit found {} exports exceeding {} preload dependencies (peak {}).", FanoutHotspots.Num(), MaxPreloadFanout, MaxObservedFanout);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} exports across {} packages stay within the {} preload fan-out budget.", TotalExportsScanned, SeenPackages.Num(), MaxPreloadFanout);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
