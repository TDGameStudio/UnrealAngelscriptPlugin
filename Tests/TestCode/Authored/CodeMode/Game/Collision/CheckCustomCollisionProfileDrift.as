/**
 * @version v1
 * @summary Audits primitive components across the active world to detect non-standard or drifted Custom collision profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-custom-collision-profile-drift
 */
/**
 * @begin check-custom-collision-profile-drift
 * @summary Compares every primitive component collision profile against the approved baseline list and reports drifted or Custom overrides.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for collision profile drift audit.");
}

TArray<FName> ApprovedProfiles;
ApprovedProfiles.Add(FName("NoCollision"));
ApprovedProfiles.Add(FName("BlockAll"));
ApprovedProfiles.Add(FName("BlockAllDynamic"));
ApprovedProfiles.Add(FName("OverlapAll"));
ApprovedProfiles.Add(FName("OverlapAllDynamic"));
ApprovedProfiles.Add(FName("Pawn"));
ApprovedProfiles.Add(FName("Trigger"));
ApprovedProfiles.Add(FName("PhysicsActor"));
ApprovedProfiles.Add(FName("UI"));

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalPrimitives = 0;
int32 CustomOverrideCount = 0;
int32 UnapprovedProfileCount = 0;
FJsonArray DriftList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);
	for (int32 CompIdx = 0; CompIdx < Prims.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Prims[CompIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		TotalPrimitives += 1;
		FName Profile = Prim.GetCollisionProfileName();
		if (Profile == FName("Custom"))
		{
			CustomOverrideCount += 1;
		}

		bool bApproved = false;
		for (int32 PIdx = 0; PIdx < ApprovedProfiles.Num(); ++PIdx)
		{
			if (ApprovedProfiles[PIdx] == Profile)
			{
				bApproved = true;
				break;
			}
		}

		if (!bApproved)
		{
			UnapprovedProfileCount += 1;
			FJsonObject Drift;
			Drift.SetStringField("actor", Actor.GetActorNameOrLabel());
			Drift.SetStringField("component", Prim.GetName().ToString());
			Drift.SetStringField("profile", Profile.ToString());
			DriftList.AddObject(Drift);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("primitivesAudited", TotalPrimitives);
Report.SetNumberField("customProfileCount", CustomOverrideCount);
Report.SetNumberField("unapprovedProfileCount", UnapprovedProfileCount);
Report.SetArrayField("driftedComponents", DriftList);

UE_LOGFMT(LogAngelscript, Log, "Collision profile audit inspected {} primitives: {} unapproved ({} Custom).", TotalPrimitives, UnapprovedProfileCount, CustomOverrideCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
