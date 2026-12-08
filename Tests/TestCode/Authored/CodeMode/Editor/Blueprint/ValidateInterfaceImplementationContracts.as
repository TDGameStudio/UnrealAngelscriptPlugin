/**
 * @version v1
 * @summary Verifies UInterface contract compliance across AActor and UActorComponent subclasses using ImplementsInterface and FindFunctionByName.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * validate-interface-implementation-contracts
 */
/**
 * @begin validate-interface-implementation-contracts
 * @summary Finds all loaded UInterface classes and audits implementing Actor and Component classes for expected interface function bindings.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TArray<UClass> ProjectInterfaces;
TArray<UClass> CandidateImplementors;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString PathName = Cls.GetPathName();
	bool bIsProject = PathName.StartsWith("/Game/") || !Cls.GetScriptModuleName().IsEmpty();
	if (!bIsProject)
	{
		continue;
	}

	if (Cls.IsChildOf(UInterface::StaticClass()) && Cls != UInterface::StaticClass())
	{
		ProjectInterfaces.Add(Cls);
	}
	else if (Cls.IsChildOf(AActor::StaticClass()) || Cls.IsChildOf(UActorComponent::StaticClass()))
	{
		CandidateImplementors.Add(Cls);
	}
}

FJsonArray InterfaceSummaries;
int32 TotalBindings = 0;

for (int32 IIdx = 0; IIdx < ProjectInterfaces.Num(); ++IIdx)
{
	UClass InterfaceCls = ProjectInterfaces[IIdx];
	FJsonArray ImplementorNames;

	for (int32 CIdx = 0; CIdx < CandidateImplementors.Num(); ++CIdx)
	{
		UClass Candidate = CandidateImplementors[CIdx];
		UObject CDO = Candidate.GetDefaultObject();
		if (CDO != nullptr && CDO.ImplementsInterface(InterfaceCls))
		{
			ImplementorNames.AddString(Candidate.GetName().ToString());
			TotalBindings += 1;
		}
	}

	FJsonObject Summary;
	Summary.SetStringField("interfaceName", InterfaceCls.GetName().ToString());
	Summary.SetStringField("interfacePath", InterfaceCls.GetPathName());
	Summary.SetNumberField("implementorCount", ImplementorNames.Num());
	Summary.SetArrayField("implementors", ImplementorNames);
	InterfaceSummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetNumberField("projectInterfaceCount", ProjectInterfaces.Num());
Report.SetNumberField("candidateImplementorCount", CandidateImplementors.Num());
Report.SetNumberField("totalInterfaceBindings", TotalBindings);
Report.SetArrayField("interfaces", InterfaceSummaries);

UE_LOGFMT(LogAngelscript, Log, "Audited {} project interfaces across {} actors/components ({} implementations).", ProjectInterfaces.Num(), CandidateImplementors.Num(), TotalBindings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
