/**
 * @version v1
 * @summary Computes the full transitive cook closure of a target map and attributes pulled-in package counts by top-level /Game/ content domain folder.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * compute-map-cook-closure-footprint
 */
/**
 * @begin compute-map-cook-closure-footprint
 * @summary Traverses IAssetRegistry::GetDependencies from a target level and buckets all transitive /Game/ packages by their first subfolder under /Game/.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

const FName TargetMap = FName("/Game/Maps/PersistentWorld");

TSet<FName> Closure;
TArray<FName> Frontier;
Closure.Add(TargetMap);
Frontier.Add(TargetMap);

for (int32 Cursor = 0; Cursor < Frontier.Num(); ++Cursor)
{
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Frontier[Cursor], DepOptions, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", Deps[DepIdx]);
		if (DepStr.StartsWith("/Game/") && !Closure.Contains(Deps[DepIdx]))
		{
			Closure.Add(Deps[DepIdx]);
			Frontier.Add(Deps[DepIdx]);
		}
	}
}

TMap<FString, int32> DomainBuckets;
for (FName Pkg : Closure)
{
	FString PkgPath = FString::Format("{}", Pkg);
	FString Remainder = PkgPath.RightChop(6);
	int32 SlashPos = Remainder.Find("/");
	FString DomainName = SlashPos > 0 ? Remainder.Left(SlashPos) : "(Root)";

	int32 CurrentCount = 0;
	if (DomainBuckets.Find(DomainName, CurrentCount))
	{
		DomainBuckets[DomainName] = CurrentCount + 1;
	}
	else
	{
		DomainBuckets.Add(DomainName, 1);
	}
}

FJsonObject DomainBreakdown;
TArray<FString> DomainBuckets_Keys;
DomainBuckets.GetKeys(DomainBuckets_Keys);
for (int32 DomainBuckets_Idx = 0; DomainBuckets_Idx < DomainBuckets_Keys.Num(); ++DomainBuckets_Idx)
{
	FString MapKey = DomainBuckets_Keys[DomainBuckets_Idx];
	int32 MapValue = 0;
	DomainBuckets.Find(MapKey, MapValue);
	DomainBreakdown.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetStringField("targetMap", FString::Format("{}", TargetMap));
Report.SetNumberField("totalTransitiveGamePackages", Closure.Num());
Report.SetNumberField("domainBucketCount", DomainBuckets.Num());
Report.SetObjectField("domainBreakdown", DomainBreakdown);

UE_LOGFMT(LogAngelscript, Log, "Cook closure for {} pulls in {} /Game/ packages across {} content domains.", TargetMap, Closure.Num(), DomainBuckets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
