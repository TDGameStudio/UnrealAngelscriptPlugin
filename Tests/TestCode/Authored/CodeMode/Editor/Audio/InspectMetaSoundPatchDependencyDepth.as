/**
 * @version v1
 * @summary Traces MetaSoundPatch dependency chains from MetaSoundSource assets to detect deep nesting or circular references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * inspect-metasound-patch-dependency-depth
 */
/**
 * @begin inspect-metasound-patch-dependency-depth
 * @summary Walks AssetRegistry package dependencies iteratively for MetaSound assets and flags patch nesting exceeding depth 4.
 * @topic CodeMode
 */
int32 MaxPatchDepth = 4;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;

TSet<FName> PatchPackages;
TArray<FName> SourcePackages;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName ClassName = Assets[Index].AssetClassPath.AssetName;
	if (ClassName == FName("MetaSoundPatch"))
	{
		PatchPackages.Add(Assets[Index].PackageName);
	}
	else if (ClassName == FName("MetaSoundSource"))
	{
		SourcePackages.Add(Assets[Index].PackageName);
	}
}

FJsonArray DeepChains;
for (int32 SrcIdx = 0; SrcIdx < SourcePackages.Num(); ++SrcIdx)
{
	FName RootPkg = SourcePackages[SrcIdx];
	TArray<FName> PkgStack;
	TArray<int32> DepthStack;
	TSet<FName> Visited;

	PkgStack.Add(RootPkg);
	DepthStack.Add(0);
	Visited.Add(RootPkg);

	int32 MaxFoundDepth = 0;
	int32 PatchRefCount = 0;
	bool bCycleDetected = false;

	while (PkgStack.Num() > 0)
	{
		int32 Last = PkgStack.Num() - 1;
		FName CurPkg = PkgStack[Last];
		int32 CurDepth = DepthStack[Last];
		PkgStack.RemoveAt(Last);
		DepthStack.RemoveAt(Last);

		if (CurDepth > MaxFoundDepth)
		{
			MaxFoundDepth = CurDepth;
		}

		TArray<FName> Deps;
		IAssetRegistry::GetDependencies(CurPkg, DepOptions, Deps);
		for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
		{
			FName DepPkg = Deps[DepIdx];
			if (!PatchPackages.Contains(DepPkg))
			{
				continue;
			}

			PatchRefCount += 1;
			if (Visited.Contains(DepPkg))
			{
				bCycleDetected = true;
				continue;
			}

			Visited.Add(DepPkg);
			PkgStack.Add(DepPkg);
			DepthStack.Add(CurDepth + 1);
		}
	}

	if (MaxFoundDepth > MaxPatchDepth || bCycleDetected)
	{
		FJsonObject Entry;
		Entry.SetStringField("metaSoundSource", FString::Format("{}", RootPkg));
		Entry.SetNumberField("maxPatchDepth", MaxFoundDepth);
		Entry.SetNumberField("referencedPatchCount", PatchRefCount);
		Entry.SetBoolField("cycleDetected", bCycleDetected);
		DeepChains.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSources", SourcePackages.Num());
Report.SetNumberField("totalPatches", PatchPackages.Num());
Report.SetNumberField("flaggedChainCount", DeepChains.Num());
Report.SetArrayField("flaggedChains", DeepChains);

UE_LOGFMT(LogAngelscript, Log, "Traced MetaSoundPatch nesting across {} sources; flagged {} deep or cyclic chains.", SourcePackages.Num(), DeepChains.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
