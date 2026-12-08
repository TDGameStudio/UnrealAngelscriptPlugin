/**
 * @version v1
 * @summary Computes the Blueprint, level, and DataAsset blast radius impacted by modifying an AngelScript base class.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * scan-blueprint-impact-for-as-class-change
 */
/**
 * @begin scan-blueprint-impact-for-as-class-change
 * @summary Combines UClass::GetAllSubclassesOf with IAssetRegistry::GetReferencers to map direct subclasses and transitive package referencers of an AngelScript class.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

FString TargetClassName = CodeMode::SessionHas("ImpactTargetASClass")
	? CodeMode::SessionGet("ImpactTargetASClass")
	: "ASInteractableActor";

TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

UClass TargetClass = nullptr;
for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls != nullptr && Cls.GetName() == TargetClassName)
	{
		TargetClass = Cls;
		break;
	}
}

FJsonArray DirectSubclasses;
FJsonArray ImpactedPackages;
TSet<FName> UniquePackages;

if (TargetClass != nullptr)
{
	TArray<UClass> Subclasses = UClass::GetAllSubclassesOf(TargetClass);

	for (int32 SIdx = 0; SIdx < Subclasses.Num(); ++SIdx)
	{
		UClass SubCls = Subclasses[SIdx];
		if (SubCls == nullptr)
		{
			continue;
		}

		DirectSubclasses.AddString(SubCls.GetPathName());
		UObject OuterPkg = SubCls.GetOuter();
		if (OuterPkg != nullptr)
		{
			FName PkgName = FName(OuterPkg.GetName());
			UniquePackages.Add(PkgName);

			TArray<FName> Referencers;
			IAssetRegistry::GetReferencers(PkgName, DepOptions, Referencers);
			for (int32 RIdx = 0; RIdx < Referencers.Num(); ++RIdx)
			{
				FString RefStr = Referencers[RIdx].ToString();
				if (RefStr.StartsWith("/Game/"))
				{
					UniquePackages.Add(Referencers[RIdx]);
				}
			}
		}
	}
}

for (FName Pkg : UniquePackages)
{
	ImpactedPackages.AddString(Pkg.ToString());
}

FJsonObject Report;
Report.SetStringField("targetClassName", TargetClassName);
Report.SetBoolField("targetClassFound", TargetClass != nullptr);
Report.SetNumberField("subclassCount", DirectSubclasses.Num());
Report.SetNumberField("impactedPackageCount", ImpactedPackages.Num());
Report.SetArrayField("subclasses", DirectSubclasses);
Report.SetArrayField("impactedPackages", ImpactedPackages);

if (TargetClass == nullptr)
{
	UE_LOGFMT(LogAngelscript, Warning, "Target AngelScript class {} was not found among loaded UClasses.", TargetClassName);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Impact scan for {}: {} subclasses and {} impacted /Game/ packages.", TargetClassName, DirectSubclasses.Num(), ImpactedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
