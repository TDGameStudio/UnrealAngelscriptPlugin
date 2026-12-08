/**
 * @version v1
 * @summary Audits serialized FSoftObjectPath references in /Game DataAssets and Maps to detect broken paths or stale CoreRedirects hops.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistry
 *
 * check-broken-soft-obj-redirects
 */
/**
 * @begin check-broken-soft-obj-redirects
 * @summary Uses zero-load package soft-reference inspection and CoreRedirects resolution to flag broken or un-resaved soft object references.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray BrokenSoftPaths;
FJsonArray RedirectedSoftPaths;
int32 InspectedPackages = 0;

for (int32 i = 0; i < Assets.Num() && InspectedPackages < 500; ++i)
{
	FString ClassName = Assets[i].AssetClassPath.AssetName.ToString();
	if (ClassName != "DataAsset" && ClassName != "World" && ClassName != "PrimaryDataAsset")
	{
		continue;
	}

	InspectedPackages += 1;
	TArray<FString> SoftPaths;
	PackageAudit::GetSoftObjectReferences(Assets[i].PackageName, SoftPaths);

	for (int32 p = 0; p < SoftPaths.Num(); ++p)
	{
		FString RawPath = SoftPaths[p];
		FString ResolvedPath = CoreRedirects::ResolveObjectPath(RawPath);
		bool bWasRedirected = (ResolvedPath != RawPath);
		bool bTargetExists = UEditorAssetSubsystem::Get().DoesAssetExist(ResolvedPath);

		if (!bTargetExists)
		{
			FJsonObject Broken;
			Broken.SetStringField("ownerPackage", Assets[i].PackageName.ToString());
			Broken.SetStringField("rawSoftPath", RawPath);
			Broken.SetStringField("resolvedPath", ResolvedPath);
			BrokenSoftPaths.AddObject(Broken);
		}
		else if (bWasRedirected)
		{
			FJsonObject Redir;
			Redir.SetStringField("ownerPackage", Assets[i].PackageName.ToString());
			Redir.SetStringField("rawSoftPath", RawPath);
			Redir.SetStringField("resolvedPath", ResolvedPath);
			RedirectedSoftPaths.AddObject(Redir);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", BrokenSoftPaths.Num() == 0);
Report.SetNumberField("inspectedPackages", InspectedPackages);
Report.SetNumberField("brokenSoftPathCount", BrokenSoftPaths.Num());
Report.SetNumberField("staleRedirectedSoftPathCount", RedirectedSoftPaths.Num());
Report.SetArrayField("brokenSoftPaths", BrokenSoftPaths);
Report.SetArrayField("redirectedSoftPaths", RedirectedSoftPaths);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} packages for soft object redirect chains: {} broken, {} stale redirects.", InspectedPackages, BrokenSoftPaths.Num(), RedirectedSoftPaths.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
