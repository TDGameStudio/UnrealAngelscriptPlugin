/**
 * @version v1
 * @summary Compares scalar parameters declared on a master material against all child MaterialInstanceConstant referencers to find never-overridden parameters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * audit-unused-material-parameters-against-instances
 */
/**
 * @begin audit-unused-material-parameters-against-instances
 * @summary Queries AssetRegistry::GetReferencers for a master UMaterial and identifies declared scalar parameters never overridden by any child instance.
 * @topic CodeMode
 */
FString MasterPath = "/Game/Materials/Master/M_Master_PBR_ORM";
UMaterial MasterMat = Cast<UMaterial>(UEditorAssetSubsystem::Get().LoadAsset(MasterPath));

if (MasterMat == nullptr)
{
	Warning(f"Master material not found at {MasterPath}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("foundMaster", false);
	FailReport.SetStringField("masterPath", MasterPath);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	TArray<FName> DeclaredScalars;
	UMaterialEditingLibrary::GetScalarParameterNames(MasterMat, DeclaredScalars);

	TMap<FName, int32> OverrideCounts;
	for (int32 Idx = 0; Idx < DeclaredScalars.Num(); ++Idx)
	{
		OverrideCounts.Add(DeclaredScalars[Idx], 0);
	}

	FAssetRegistryDependencyOptions DepOptions;
	DepOptions.bIncludeSoftPackageReferences = true;
	DepOptions.bIncludeHardPackageReferences = true;

	TArray<FName> ReferencerPackages;
	AssetRegistry::GetReferencers(MasterMat.GetOutermost().GetFName(), DepOptions, ReferencerPackages);

	int32 ChildInstanceCount = 0;
	for (int32 RefIdx = 0; RefIdx < ReferencerPackages.Num(); ++RefIdx)
	{
		TArray<FAssetData> PkgAssets;
		AssetRegistry::GetAssetsByPackageName(ReferencerPackages[RefIdx], PkgAssets);
		for (int32 AssetIdx = 0; AssetIdx < PkgAssets.Num(); ++AssetIdx)
		{
			UMaterialInstanceConstant Mic = Cast<UMaterialInstanceConstant>(PkgAssets[AssetIdx].GetAsset());
			if (Mic == nullptr || Mic.Parent != MasterMat)
			{
				continue;
			}

			ChildInstanceCount += 1;
			for (int32 PIdx = 0; PIdx < Mic.ScalarParameterValues.Num(); ++PIdx)
			{
				FName OverriddenName = Mic.ScalarParameterValues[PIdx].ParameterInfo.Name;
				if (OverrideCounts.Contains(OverriddenName))
				{
					OverrideCounts[OverriddenName] = OverrideCounts[OverriddenName] + 1;
				}
			}
		}
	}

	FJsonArray NeverOverridden;
	FJsonObject OverrideHistogram;
	for (auto ParamName, auto Count : OverrideCounts)
	{
		OverrideHistogram.SetNumberField(f"{ParamName}", Count);
		if (Count == 0)
		{
			NeverOverridden.AddString(f"{ParamName}");
		}
	}

	FJsonObject Report;
	Report.SetBoolField("foundMaster", true);
	Report.SetStringField("masterPath", MasterMat.GetPathName());
	Report.SetNumberField("declaredScalarCount", DeclaredScalars.Num());
	Report.SetNumberField("childInstanceCount", ChildInstanceCount);
	Report.SetNumberField("neverOverriddenCount", NeverOverridden.Num());
	Report.SetArrayField("neverOverriddenParameters", NeverOverridden);
	Report.SetObjectField("overrideCounts", OverrideHistogram);

	Log(f"Audited {DeclaredScalars.Num()} scalar parameters across {ChildInstanceCount} child instances ({NeverOverridden.Num()} never overridden).");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
