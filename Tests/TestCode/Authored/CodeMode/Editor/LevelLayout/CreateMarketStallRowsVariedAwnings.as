/**
 * @version v1
 * @summary Generates opposing bazaar market stall rows with varied awning color material parameters and overhead festoon lights.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * create-market-stall-rows-varied-awnings
 */
/**
 * @begin create-market-stall-rows-varied-awnings
 * @summary Spawns twin rows of market stalls along a pedestrian bazaar lane and assigns curated warm/cool awning tint parameters via FPropertyBridge.
 * @topic CodeMode
 */
FVector LaneOrigin(0.0, 0.0, 0.0);
int32 StallsPerSide = 6;
float64 StallPitchXCm = 340.0;
float64 PedestrianLaneWidthCm = 520.0;
float64 StallDepthCm = 190.0;

UStaticMesh CubeMesh = Cast<UStaticMesh>(LoadObject(nullptr, "/Engine/BasicShapes/Cube.Cube"));

// Curated bazaar awning palette (RGBA serialized strings for material override / property bridge)
TArray<FString> AwningPaletteNames;
TArray<FLinearColor> AwningColors;
AwningPaletteNames.Add("Terracotta"); AwningColors.Add(FLinearColor(0.76, 0.24, 0.14, 1.0));
AwningPaletteNames.Add("Saffron"); AwningColors.Add(FLinearColor(0.88, 0.62, 0.12, 1.0));
AwningPaletteNames.Add("Indigo"); AwningColors.Add(FLinearColor(0.14, 0.24, 0.58, 1.0));
AwningPaletteNames.Add("Teal"); AwningColors.Add(FLinearColor(0.11, 0.48, 0.46, 1.0));
AwningPaletteNames.Add("Crimson"); AwningColors.Add(FLinearColor(0.64, 0.11, 0.16, 1.0));

int32 StallsSpawned = 0;
int32 LanternsSpawned = 0;
FJsonArray StallEntries;

for (int32 Side = 0; Side < 2; ++Side)
{
	float64 SideSign = Side == 0 ? -1.0 : 1.0;
	float64 StallY = LaneOrigin.Y + (SideSign * ((PedestrianLaneWidthCm * 0.5) + (StallDepthCm * 0.5)));
	float64 AwningSlopeRoll = SideSign * 14.0;

	for (int32 SIdx = 0; SIdx < StallsPerSide; ++SIdx)
	{
		float64 PosX = LaneOrigin.X + (float64(SIdx) * StallPitchXCm);
		int32 ColorIdx = ((Side * 3) + SIdx) % AwningColors.Num();

		// Counter table base
		AStaticMeshActor Counter = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(PosX, StallY, LaneOrigin.Z + 45.0), FRotator::ZeroRotator));
		if (Counter != nullptr)
		{
			Counter.Modify();
			Counter.SetActorLabel(FString::Format("MarketStall_S{}_{}_Counter", Side, SIdx));
			Counter.Tags.Add(FName("SetDressing"));
			Counter.Tags.Add(FName("MarketStall"));
			Counter.SetActorScale3D(FVector(2.8, 1.1, 0.9));
			if (Counter.StaticMeshComponent != nullptr && CubeMesh != nullptr)
			{
				Counter.StaticMeshComponent.SetStaticMesh(CubeMesh);
			}
		}

		// Sloped fabric awning canopy with per-instance color tint
		AStaticMeshActor Awning = Cast<AStaticMeshActor>(Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(PosX, StallY, LaneOrigin.Z + 255.0), FRotator(0.0, 0.0, AwningSlopeRoll)));
		if (Awning != nullptr)
		{
			Awning.Modify();
			Awning.SetActorLabel(FString::Format("MarketStall_S{}_{}_Awning_{}", Side, SIdx, AwningPaletteNames[ColorIdx]));
			Awning.Tags.Add(FName("SetDressing"));
			Awning.Tags.Add(FName("MarketStall"));
			Awning.SetActorScale3D(FVector(3.0, StallDepthCm / 100.0, 0.08));
			if (Awning.StaticMeshComponent != nullptr)
			{
				if (CubeMesh != nullptr)
				{
					Awning.StaticMeshComponent.SetStaticMesh(CubeMesh);
				}
				UMaterialInstanceDynamic DynMat = Awning.StaticMeshComponent.CreateDynamicMaterialInstance(0);
				if (DynMat != nullptr)
				{
					DynMat.SetVectorParameterValue(FName("BaseColorTint"), AwningColors[ColorIdx]);
				}
				CodeMode::Reflection::SetPropertyText(Awning.StaticMeshComponent, "bAffectDistanceFieldLighting", "False");
			}
			StallsSpawned += 1;
		}

		// Overhead festoon lantern above every second stall pair
		if (Side == 0 && (SIdx % 2 == 0))
		{
			APointLight Lantern = Cast<APointLight>(Actor::SpawnActor(APointLight::StaticClass(), FVector(PosX, LaneOrigin.Y, LaneOrigin.Z + 335.0), FRotator::ZeroRotator));
			if (Lantern != nullptr)
			{
				Lantern.Modify();
				Lantern.SetActorLabel(FString::Format("MarketLane_Lantern_{}", SIdx));
				Lantern.Tags.Add(FName("MarketStall"));
				if (Lantern.PointLightComponent != nullptr)
				{
					Lantern.PointLightComponent.SetIntensity(1400.0);
					Lantern.PointLightComponent.SetAttenuationRadius(720.0);
					Lantern.PointLightComponent.SetLightColor(FLinearColor(1.0, 0.72, 0.34, 1.0));
				}
				LanternsSpawned += 1;
			}
		}

		FJsonObject Item;
		Item.SetNumberField("side", Side);
		Item.SetNumberField("stallIndex", SIdx);
		Item.SetStringField("awningColor", AwningPaletteNames[ColorIdx]);
		StallEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("stallsSpawned", StallsSpawned);
Report.SetNumberField("lanternsSpawned", LanternsSpawned);
Report.SetNumberField("pedestrianLaneWidthCm", PedestrianLaneWidthCm);
Report.SetArrayField("stalls", StallEntries);

UE_LOGFMT(LogAngelscript, Log, "Generated bazaar lane with {} varied-awning market stalls and {} overhead lanterns.", StallsSpawned, LanternsSpawned);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
