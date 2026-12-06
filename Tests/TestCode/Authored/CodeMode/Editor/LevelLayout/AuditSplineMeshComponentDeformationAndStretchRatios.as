/**
 * @version v1
 * @summary Compares deformed USplineMeshComponent span lengths against source StaticMesh native lengths to flag texture stretching or squashing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spline-mesh-component-deformation-and-stretch-ratios
 */
/**
 * @begin audit-spline-mesh-component-deformation-and-stretch-ratios
 * @summary Calculates chord-to-mesh-length ratios across all USplineMeshComponent instances and flags stretches above 1.6x or compressions below 0.5x.
 * @topic CodeMode
 */
const float64 MaxStretchRatio = 1.6;
const float64 MinSquashRatio = 0.5;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AuditedSegments = 0;
int32 StretchedCount = 0;
int32 SquashedCount = 0;
FJsonArray DeformationOutliers;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineMeshComponent> SplineMeshes;
	Actor.GetComponentsByClass(SplineMeshes);

	for (int32 CompIdx = 0; CompIdx < SplineMeshes.Num(); ++CompIdx)
	{
		USplineMeshComponent Comp = SplineMeshes[CompIdx];
		if (Comp == nullptr || Comp.StaticMesh == nullptr)
		{
			continue;
		}

		FBox MeshBox = Comp.StaticMesh.GetBoundingBox();
		FVector BoxSize = MeshBox.GetSize();
		float64 NativeLen = BoxSize.X;
		if (Comp.ForwardAxis == ESplineMeshAxis::Y)
		{
			NativeLen = BoxSize.Y;
		}
		else if (Comp.ForwardAxis == ESplineMeshAxis::Z)
		{
			NativeLen = BoxSize.Z;
		}

		if (NativeLen <= 1.0)
		{
			continue;
		}

		AuditedSegments += 1;
		FVector StartPos = Comp.GetStartPosition();
		FVector EndPos = Comp.GetEndPosition();
		float64 DeformedChord = StartPos.Distance(EndPos);
		float64 Ratio = DeformedChord / NativeLen;

		if (Ratio > MaxStretchRatio || Ratio < MinSquashRatio)
		{
			FString Issue = Ratio > MaxStretchRatio ? "OverStretched" : "OverSquashed";
			if (Ratio > MaxStretchRatio)
			{
				StretchedCount += 1;
			}
			else
			{
				SquashedCount += 1;
			}

			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", f"{Comp.GetName()}");
			Entry.SetStringField("staticMesh", f"{Comp.StaticMesh.GetName()}");
			Entry.SetNumberField("nativeLengthCm", NativeLen);
			Entry.SetNumberField("deformedLengthCm", DeformedChord);
			Entry.SetNumberField("stretchRatio", Ratio);
			Entry.SetStringField("issue", Issue);
			DeformationOutliers.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSplineMeshCount", AuditedSegments);
Report.SetNumberField("stretchedCount", StretchedCount);
Report.SetNumberField("squashedCount", SquashedCount);
Report.SetArrayField("deformationOutliers", DeformationOutliers);

if (DeformationOutliers.Num() > 0)
{
	Warning(f"Found {StretchedCount} over-stretched and {SquashedCount} over-squashed spline mesh segments across {AuditedSegments} components.");
}
else
{
	Log(f"Audited {AuditedSegments} spline mesh segments; all stretch ratios sit within [{MinSquashRatio}, {MaxStretchRatio}].");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
