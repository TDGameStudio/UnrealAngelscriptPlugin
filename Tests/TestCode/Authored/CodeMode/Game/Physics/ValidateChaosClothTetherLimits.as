/**
 * @version v1
 * @summary Audits Chaos Cloth tether stiffness and ClothMaxDistanceScale values to detect over-stretched garments or locked zero-motion cloth.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * validate-chaos-cloth-tether-limits
 */
/**
 * @begin validate-chaos-cloth-tether-limits
 * @summary Inspects cloth max-distance scale, tether stiffness, and peak particle stretch ratios on active skeletal meshes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth tether and max-distance audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCount = 0;
int32 ConstraintIssues = 0;
FJsonArray IssueList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelMeshes;
	Actor.GetComponentsByClass(SkelMeshes);
	for (int32 CompIdx = 0; CompIdx < SkelMeshes.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelMeshes[CompIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		FChaosClothConstraintAudit Constraints = ChaosClothDebug::GetTetherAndMaxDistanceAudit(Skel);
		if (!Constraints.bHasActiveCloth)
		{
			continue;
		}

		AuditedCount++;
		bool bZeroScale = Constraints.ClothMaxDistanceScale <= 0.001f;
		bool bStretched = Constraints.PeakStretchRatio > 1.5f;
		bool bZeroTether = Constraints.bUseTethers && Constraints.TetherStiffness <= 0.01f;

		if (bZeroScale || bStretched || bZeroTether)
		{
			ConstraintIssues++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("maxDistanceScale", Constraints.ClothMaxDistanceScale);
			Item.SetNumberField("tetherStiffness", Constraints.TetherStiffness);
			Item.SetNumberField("peakStretchRatio", Constraints.PeakStretchRatio);
			IssueList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedClothMeshes", AuditedCount);
Report.SetNumberField("constraintIssues", ConstraintIssues);
Report.SetArrayField("issues", IssueList);

if (ConstraintIssues > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Cloth meshes with zero max-distance scale, weak tethers, or excessive stretch.", ConstraintIssues);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated tether and max-distance constraints across {} Chaos Cloth meshes.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
