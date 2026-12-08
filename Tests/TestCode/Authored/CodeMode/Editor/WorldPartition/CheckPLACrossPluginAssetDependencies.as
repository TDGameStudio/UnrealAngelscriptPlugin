/**
 * @version v1
 * @summary Audits APackedLevelActor Blueprint packages for disallowed dependencies on Developers, Temp, or external feature plugins.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistryTags
 *
 * check-pla-cross-plugin-asset-dependencies
 */
/**
 * @begin check-pla-cross-plugin-asset-dependencies
 * @summary Queries 3-arg IAssetRegistry::GetDependencies on PackedLevelActor Blueprint packages to catch forbidden /Developers/ or cross-plugin references.
 * @topic CodeMode
 */
TArray<FAssetData> PackAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Levels/PackedAssemblies"), PackAssets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

int32 AuditedPacks = 0;
int32 ViolationCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < PackAssets.Num(); ++Index)
{
	FAssetData Asset = PackAssets[Index];
	FName PkgName = Asset.PackageName;
	AuditedPacks += 1;

	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(PkgName, DepOptions, Dependencies);

	for (int32 DepIdx = 0; DepIdx < Dependencies.Num(); ++DepIdx)
	{
		FString DepPath = FString::Format("{}", Dependencies[DepIdx]);
		bool bIsDev = DepPath.Contains("/Developers/");
		bool bIsTemp = DepPath.StartsWith("/Temp/");
		bool bIsForeignPlugin = !DepPath.StartsWith("/Game/") && !DepPath.StartsWith("/Engine/") && !DepPath.StartsWith("/Script/");

		if (bIsDev || bIsTemp || bIsForeignPlugin)
		{
			ViolationCount += 1;
			FString Reason = bIsDev ? "DeveloperFolder" : (bIsTemp ? "TempPackage" : "CrossPluginReference");
			UE_LOGFMT(LogAngelscript, Warning, "Packed assembly {} depends on disallowed package {} ({}).", PkgName, DepPath, Reason);

			FJsonObject Entry;
			Entry.SetStringField("packedBlueprintPackage", FString::Format("{}", PkgName));
			Entry.SetStringField("disallowedDependency", DepPath);
			Entry.SetStringField("violationReason", Reason);
			Violations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedPackBlueprints", AuditedPacks);
Report.SetNumberField("violationCount", ViolationCount);
Report.SetArrayField("dependencyViolations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} packed assembly packages; found {} disallowed developer, temp, or cross-plugin dependencies.", AuditedPacks, ViolationCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
