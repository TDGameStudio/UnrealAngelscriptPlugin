/**
 * @version v1
 * @summary Audits USplineMeshComponent collision enabled states and overlap event flags to curb Chaos physics broadphase overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spline-mesh-collision-query-cost
 */
/**
 * @begin check-spline-mesh-collision-query-cost
 * @summary Inspects collision profiles, physics flags, and overlap event generation across decorative and structural USplineMeshComponent instances.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalSplineMeshes = 0;
int32 CollisionEnabledCount = 0;
int32 OverlapEnabledCount = 0;
int32 DecorativeWithCollisionCount = 0;
FJsonArray CollisionFindings;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	FString LabelLower = Actor.GetActorNameOrLabel().ToLower();
	bool bLooksDecorative = LabelLower.Contains("cable") || LabelLower.Contains("wire")
		|| LabelLower.Contains("vine") || LabelLower.Contains("rope") || LabelLower.Contains("hose");

	TArray<USplineMeshComponent> SplineMeshes;
	Actor.GetComponentsByClass(SplineMeshes);

	for (int32 CompIdx = 0; CompIdx < SplineMeshes.Num(); ++CompIdx)
	{
		USplineMeshComponent Comp = SplineMeshes[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalSplineMeshes += 1;
		ECollisionEnabled CollMode = Comp.GetCollisionEnabled();
		bool bHasCollision = CollMode != ECollisionEnabled::NoCollision;
		bool bGeneratesOverlaps = Comp.GetGenerateOverlapEvents();

		if (bHasCollision)
		{
			CollisionEnabledCount += 1;
		}
		if (bGeneratesOverlaps)
		{
			OverlapEnabledCount += 1;
		}

		if ((bLooksDecorative && bHasCollision) || bGeneratesOverlaps)
		{
			if (bLooksDecorative && bHasCollision)
			{
				DecorativeWithCollisionCount += 1;
			}

			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Entry.SetStringField("collisionProfile", FString::Format("{}", Comp.GetCollisionProfileName()));
			Entry.SetBoolField("hasCollision", bHasCollision);
			Entry.SetBoolField("generatesOverlapEvents", bGeneratesOverlaps);
			Entry.SetBoolField("looksDecorative", bLooksDecorative);
			CollisionFindings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalSplineMeshes", TotalSplineMeshes);
Report.SetNumberField("collisionEnabledCount", CollisionEnabledCount);
Report.SetNumberField("overlapEnabledCount", OverlapEnabledCount);
Report.SetNumberField("decorativeWithCollisionCount", DecorativeWithCollisionCount);
Report.SetArrayField("collisionFindings", CollisionFindings);

if (CollisionFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} spline mesh components with unnecessary overlap or decorative collision ({} decorative).", CollisionFindings.Num(), DecorativeWithCollisionCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} spline mesh components with clean collision query budgets.", TotalSplineMeshes);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
