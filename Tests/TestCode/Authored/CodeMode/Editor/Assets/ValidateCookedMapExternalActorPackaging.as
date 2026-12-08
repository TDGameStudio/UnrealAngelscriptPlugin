/**
 * @version v1
 * @summary Validates World Partition __ExternalActors__ and __ExternalObjects__ packages under /Game/Maps/ to detect orphaned OFPA files lacking a parent World map.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * validate-cooked-map-external-actor-packaging
 */
/**
 * @begin validate-cooked-map-external-actor-packaging
 * @summary Maps every World package under /Game/Maps/ and checks that every __ExternalActors__ or __ExternalObjects__ package resolves to an existing owning map.
 * @topic CodeMode
 */
TArray<FAssetData> MapTreeAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Maps"), MapTreeAssets, true);

TSet<FString> KnownWorldPackages;
for (int32 Index = 0; Index < MapTreeAssets.Num(); ++Index)
{
	if (MapTreeAssets[Index].AssetClassPath.ToString().EndsWith(".World"))
	{
		KnownWorldPackages.Add(FString::Format("{}", MapTreeAssets[Index].PackageName));
	}
}

int32 ExternalPackagesChecked = 0;
FJsonArray OrphanExternalPackages;

for (int32 Index = 0; Index < MapTreeAssets.Num(); ++Index)
{
	FString PkgStr = FString::Format("{}", MapTreeAssets[Index].PackageName);
	bool bIsExternalActor = PkgStr.Contains("/__ExternalActors__/");
	bool bIsExternalObject = PkgStr.Contains("/__ExternalObjects__/");
	if (!bIsExternalActor && !bIsExternalObject)
	{
		continue;
	}

	ExternalPackagesChecked += 1;
	FString Marker = bIsExternalActor ? "/__ExternalActors__/" : "/__ExternalObjects__/";
	int32 MarkerIdx = PkgStr.Find(Marker);
	FString AfterMarker = PkgStr.RightChop(MarkerIdx + Marker.Len());
	TArray<FString> Parts;
	AfterMarker.ParseIntoArray(Parts, "/", true);

	bool bOwnerFound = false;
	FString ReconstructedMap;
	if (Parts.Num() >= 3)
	{
		// Strip trailing OFPA hash buckets (2 short directory segments + file name).
		int32 MapSegmentCount = Parts.Num() - 3;
		ReconstructedMap = "/Game";
		for (int32 Seg = 0; Seg < MapSegmentCount; ++Seg)
		{
			ReconstructedMap += FString::Format("/{}", Parts[Seg]);
		}
		bOwnerFound = KnownWorldPackages.Contains(ReconstructedMap);
	}

	if (!bOwnerFound)
	{
		FJsonObject Orphan;
		Orphan.SetStringField("externalPackage", PkgStr);
		Orphan.SetStringField("expectedOwnerMap", ReconstructedMap);
		Orphan.SetStringField("category", bIsExternalActor ? "ExternalActor" : "ExternalObject");
		OrphanExternalPackages.AddObject(Orphan);
	}
}

FJsonObject Report;
Report.SetNumberField("knownWorldMaps", KnownWorldPackages.Num());
Report.SetNumberField("externalPackagesChecked", ExternalPackagesChecked);
Report.SetNumberField("orphanExternalCount", OrphanExternalPackages.Num());
Report.SetArrayField("orphanExternalPackages", OrphanExternalPackages);

if (OrphanExternalPackages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "OFPA packaging audit found {} orphaned __ExternalActors__/__ExternalObjects__ packages.", OrphanExternalPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} OFPA external packages belong to valid World Partition maps.", ExternalPackagesChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
