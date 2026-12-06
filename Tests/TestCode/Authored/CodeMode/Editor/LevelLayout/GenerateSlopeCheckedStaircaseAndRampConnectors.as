/**
 * @version v1
 * @summary Generates slope-validated staircase or ramp connectors between paired floor elevation markers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * generate-slope-checked-staircase-and-ramp-connectors
 */
/**
 * @begin generate-slope-checked-staircase-and-ramp-connectors
 * @summary Measures rise and run between tagged ConnectorStart and ConnectorEnd markers, spawning a walkable ramp or stepped staircase respecting max slope and riser height.
 * @topic CodeMode
 */
TArray<AActor> StartMarkers;
TArray<AActor> EndMarkers;
GetAllActorsOfClassWithTag(n"ConnectorStart", StartMarkers);
GetAllActorsOfClassWithTag(n"ConnectorEnd", EndMarkers);

float64 MaxWalkableSlopeDeg = 22.0;
float64 MaxRiserHeightCm = 20.0;
float64 MinTreadDepthCm = 28.0;
float64 ConnectorWidthCm = 180.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

int32 PairCount = Math::Min(StartMarkers.Num(), EndMarkers.Num());
int32 RampsBuilt = 0;
int32 StairsBuilt = 0;
int32 SteepWarnings = 0;
FJsonArray ConnectorEntries;

for (int32 Index = 0; Index < PairCount; ++Index)
{
	AActor StartActor = StartMarkers[Index];
	AActor EndActor = EndMarkers[Index];
	if (StartActor == nullptr || EndActor == nullptr)
	{
		continue;
	}

	FVector P0 = StartActor.GetActorLocation();
	FVector P1 = EndActor.GetActorLocation();
	FVector Delta = P1 - P0;
	float64 RiseCm = Math::Abs(Delta.Z);
	float64 RunCm = FVector(Delta.X, Delta.Y, 0.0).Size();
	if (RunCm < 10.0)
	{
		continue;
	}

	float64 SlopeDeg = Math::RadiansToDegrees(Math::Atan2(RiseCm, RunCm));
	float64 YawDeg = Math::RadiansToDegrees(Math::Atan2(Delta.Y, Delta.X));
	FVector LowPoint = P0.Z <= P1.Z ? P0 : P1;
	FVector HighPoint = P0.Z <= P1.Z ? P1 : P0;
	FVector HorizDir = FVector(HighPoint.X - LowPoint.X, HighPoint.Y - LowPoint.Y, 0.0).GetSafeNormal();
	float64 AscendYawDeg = Math::RadiansToDegrees(Math::Atan2(HorizDir.Y, HorizDir.X));

	FJsonObject Entry;
	Entry.SetNumberField("pairIndex", Index);
	Entry.SetNumberField("riseCm", RiseCm);
	Entry.SetNumberField("runCm", RunCm);
	Entry.SetNumberField("slopeDeg", SlopeDeg);

	if (SlopeDeg <= MaxWalkableSlopeDeg)
	{
		float64 HypotCm = Math::Sqrt((RiseCm * RiseCm) + (RunCm * RunCm));
		FVector MidPoint = (LowPoint + HighPoint) * 0.5;
		FRotator RampRot(SlopeDeg, AscendYawDeg, 0.0);

		AStaticMeshActor Ramp = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), MidPoint, RampRot));
		if (Ramp != nullptr)
		{
			Ramp.Modify();
			Ramp.SetActorLabel(f"GreyboxRamp_{Index}");
			Ramp.Tags.Add(n"GreyboxConnector");
			Ramp.SetActorScale3D(FVector(HypotCm / 100.0, ConnectorWidthCm / 100.0, 0.25));
			if (Ramp.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Ramp.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
		}

		RampsBuilt += 1;
		Entry.SetStringField("connectorType", "Ramp");
	}
	else
	{
		int32 StepCount = Math::Max(2, int32(Math::Ceil(RiseCm / MaxRiserHeightCm)));
		float64 ActualRiserCm = RiseCm / float64(StepCount);
		float64 ActualTreadCm = RunCm / float64(StepCount);

		if (ActualTreadCm < MinTreadDepthCm)
		{
			Warning(f"Connector pair {Index} tread depth {ActualTreadCm} cm is tighter than {MinTreadDepthCm} cm minimum.");
			SteepWarnings += 1;
		}

		for (int32 StepIdx = 0; StepIdx < StepCount; ++StepIdx)
		{
			float64 Frac = (float64(StepIdx) + 0.5) / float64(StepCount);
			float64 StepTopZ = LowPoint.Z + (float64(StepIdx + 1) * ActualRiserCm);
			FVector StepCenter = LowPoint + (HorizDir * (Frac * RunCm));
			StepCenter.Z = StepTopZ - (ActualRiserCm * 0.5);

			AStaticMeshActor Step = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), StepCenter, FRotator(0.0, AscendYawDeg, 0.0)));
			if (Step != nullptr)
			{
				Step.Modify();
				Step.SetActorLabel(f"GreyboxStair_{Index}_Step_{StepIdx}");
				Step.Tags.Add(n"GreyboxConnector");
				Step.SetActorScale3D(FVector(ActualTreadCm / 100.0, ConnectorWidthCm / 100.0, ActualRiserCm / 100.0));
				if (Step.StaticMeshComponent != nullptr && CubeMesh != nullptr)
				{
					Step.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
			}
		}

		StairsBuilt += 1;
		Entry.SetStringField("connectorType", "Staircase");
		Entry.SetNumberField("stepCount", StepCount);
		Entry.SetNumberField("actualRiserCm", ActualRiserCm);
		Entry.SetNumberField("actualTreadCm", ActualTreadCm);
	}

	ConnectorEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("pairsEvaluated", PairCount);
Report.SetNumberField("rampsBuilt", RampsBuilt);
Report.SetNumberField("stairsBuilt", StairsBuilt);
Report.SetNumberField("steepWarnings", SteepWarnings);
Report.SetArrayField("connectors", ConnectorEntries);

Log(f"Generated {RampsBuilt} ramps and {StairsBuilt} staircases across {PairCount} elevation pairs ({SteepWarnings} steep warnings).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
