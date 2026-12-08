/**
 * @version v1
 * @summary Audits UActorComponent subclasses to distinguish AngelScript, Blueprint, and C++ components and flag BP migration candidates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * classify-component-origin-as-vs-bp-vs-cpp
 */
/**
 * @begin classify-component-origin-as-vs-bp-vs-cpp
 * @summary Classifies all UActorComponent subclasses by origin and identifies Blueprint-authored components that tick or belong to gameplay folders.
 * @topic CodeMode
 */
TArray<UClass> ComponentClasses = UClass::GetAllSubclassesOf(UActorComponent::StaticClass());

int32 ASComponents = 0;
int32 BPComponents = 0;
int32 CppComponents = 0;
FJsonArray MigrationCandidates;

for (int32 Index = 0; Index < ComponentClasses.Num(); ++Index)
{
	UClass Cls = ComponentClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ModuleName = Cls.GetScriptModuleName();
	if (!ModuleName.IsEmpty())
	{
		ASComponents += 1;
	}
	else if (Cls.GetName().ToString().EndsWith("_C"))
	{
		BPComponents += 1;
		UActorComponent CDO = Cast<UActorComponent>(Cls.GetDefaultObject());
		bool bCanTick = CDO != nullptr && CDO.IsComponentTickEnabled();
		FString PathName = Cls.GetPathName();

		if (bCanTick || PathName.StartsWith("/Game/Gameplay/"))
		{
			FJsonObject Candidate;
			Candidate.SetStringField("className", Cls.GetName().ToString());
			Candidate.SetStringField("classPath", PathName);
			Candidate.SetBoolField("canEverTick", bCanTick);
			MigrationCandidates.AddObject(Candidate);
		}
	}
	else
	{
		CppComponents += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalComponentClasses", ComponentClasses.Num());
Report.SetNumberField("angelScriptComponents", ASComponents);
Report.SetNumberField("blueprintComponents", BPComponents);
Report.SetNumberField("nativeCppComponents", CppComponents);
Report.SetNumberField("migrationCandidateCount", MigrationCandidates.Num());
Report.SetArrayField("bpToAsMigrationCandidates", MigrationCandidates);

UE_LOGFMT(LogAngelscript, Log, "Component origins: AS={}, BP={}, C++={}; {} BP migration candidates.", ASComponents, BPComponents, CppComponents, MigrationCandidates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
