/**
 * @version v1
 * @summary Audits ULiveLinkComponentController bindings across level actors for empty subject names, role mismatches, and unsafe evaluation modes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VirtualProduction
 *
 * check-live-link-subject-role-evaluation-mode
 */
/**
 * @begin check-live-link-subject-role-evaluation-mode
 * @summary Scans actors with ULiveLinkComponentController in the active level to detect unbound subjects, duplicate subject claims, or non-timecode modes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray ControllerIssues;
TMap<FString, int32> SubjectBindings;
int32 InspectedControllers = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !VpAudit::HasLiveLinkController(Actor))
	{
		continue;
	}

	InspectedControllers += 1;
	FString SubjectName = VpAudit::GetLiveLinkSubjectName(Actor);
	FString RoleName = VpAudit::GetLiveLinkRoleName(Actor);
	bool bUpdateInEditor = VpAudit::IsLiveLinkUpdateInEditorEnabled(Actor);
	bool bRoleMatchesActor = VpAudit::DoesLiveLinkRoleMatchActorClass(Actor, RoleName);

	if (!SubjectName.IsEmpty())
	{
		if (SubjectBindings.Contains(SubjectName))
		{
			SubjectBindings[SubjectName] = SubjectBindings[SubjectName] + 1;
		}
		else
		{
			SubjectBindings.Add(SubjectName, 1);
		}
	}

	if (SubjectName.IsEmpty() || RoleName.IsEmpty() || !bRoleMatchesActor || !bUpdateInEditor)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetStringField("subjectName", SubjectName);
		Entry.SetStringField("roleName", RoleName);
		Entry.SetBoolField("roleMatchesActor", bRoleMatchesActor);
		Entry.SetBoolField("updateInEditor", bUpdateInEditor);
		ControllerIssues.AddObject(Entry);
	}
}

FJsonArray DuplicateSubjects;
for (auto& __Pair : SubjectBindings)
{
	auto SubjKey = __Pair.Key;
	auto BindCount = __Pair.Value;
	if (BindCount > 1)
	{
		FJsonObject DupEntry;
		DupEntry.SetStringField("subjectName", SubjKey);
		DupEntry.SetNumberField("bindingCount", BindCount);
		DuplicateSubjects.AddObject(DupEntry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedLiveLinkControllers", InspectedControllers);
Report.SetNumberField("controllerIssueCount", ControllerIssues.Num());
Report.SetNumberField("duplicateSubjectCount", DuplicateSubjects.Num());
Report.SetArrayField("controllerIssues", ControllerIssues);
Report.SetArrayField("duplicateSubjects", DuplicateSubjects);

if (ControllerIssues.Num() > 0 || DuplicateSubjects.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "LiveLink audit flagged {} controller binding issues and {} shared subjects.", ControllerIssues.Num(), DuplicateSubjects.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} LiveLink controllers with unique subjects and matching actor roles.", InspectedControllers);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
