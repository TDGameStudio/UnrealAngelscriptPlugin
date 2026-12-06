// Shared Runtime and Editor world fixture builders for CodeMode scene tests.
import Angelscript.Memory.CodeModeLib.FixtureBuilders.JsonUtil;

namespace CodeMode
{
	namespace Fixtures
	{
		UWorld ResolveTargetWorld(UWorld World)
		{
			return World != nullptr ? World : CodeMode::GetWorld();
		}

		FActorSpawnParameters MakeAlwaysSpawnParams()
		{
			FActorSpawnParameters Params;
			return Params;
		}

		void ApplyOptionalLabelAndTag(AActor Actor, const FString& Label, FName Tag)
		{
			if (Actor == nullptr)
			{
				return;
			}

			if (!Label.IsEmpty())
			{
				Actor.Tags.Add(FName(Label));
			}

			if (Tag != NAME_None)
			{
				Actor.Tags.Add(Tag);
			}
		}

		AActor SpawnTaggedActor(UWorld World, const FString& Label, const FVector& Location, const FVector& Scale, FName Tag)
		{
			UWorld TargetWorld = ResolveTargetWorld(World);
			if (TargetWorld == nullptr)
			{
				return nullptr;
			}

			FTransform SpawnTransform(FRotator::ZeroRotator, Location, Scale);
			FActorSpawnParameters Params = MakeAlwaysSpawnParams();
			AActor Spawned = TargetWorld.SpawnActor(AActor::StaticClass(), SpawnTransform, Params);
			if (Spawned == nullptr)
			{
				return nullptr;
			}

			Spawned.SetActorScale3D(Scale);
			ApplyOptionalLabelAndTag(Spawned, Label, Tag);
			return Spawned;
		}

		AStaticMeshActor SpawnStaticMeshActor(
			UWorld World,
			const FString& Label,
			const FVector& Location,
			const FVector& Scale,
			FName Tag,
			bool bEnableCollision = true)
		{
			UWorld TargetWorld = ResolveTargetWorld(World);
			if (TargetWorld == nullptr)
			{
				return nullptr;
			}

			FTransform SpawnTransform(FRotator::ZeroRotator, Location, Scale);
			FActorSpawnParameters Params = MakeAlwaysSpawnParams();
			AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(TargetWorld.SpawnActor(AStaticMeshActor::StaticClass(), SpawnTransform, Params));
			if (MeshActor == nullptr)
			{
				return nullptr;
			}

			TArray<UStaticMeshComponent> MeshComps;
			MeshActor.GetComponentsByClass(MeshComps);
			if (MeshComps.Num() > 0 && MeshComps[0] != nullptr)
			{
				UStaticMeshComponent MeshComp = MeshComps[0];
				MeshComp.SetCollisionEnabled(bEnableCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			}

			MeshActor.SetActorScale3D(Scale);
			ApplyOptionalLabelAndTag(MeshActor, Label, Tag);
			return MeshActor;
		}

		AStaticMeshActor SpawnGroundPlane(UWorld World, const FString& Label, const FVector& Location, const FVector& Scale)
		{
			UWorld TargetWorld = ResolveTargetWorld(World);
			if (TargetWorld == nullptr)
			{
				return nullptr;
			}

			FTransform SpawnTransform(FRotator::ZeroRotator, Location, Scale);
			FActorSpawnParameters Params = MakeAlwaysSpawnParams();
			AStaticMeshActor PlaneActor = Cast<AStaticMeshActor>(TargetWorld.SpawnActor(AStaticMeshActor::StaticClass(), SpawnTransform, Params));
			if (PlaneActor == nullptr)
			{
				return nullptr;
			}

			TArray<UStaticMeshComponent> MeshComps;
			PlaneActor.GetComponentsByClass(MeshComps);
			if (MeshComps.Num() > 0 && MeshComps[0] != nullptr)
			{
				UStaticMeshComponent MeshComp = MeshComps[0];
				MeshComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			}

			PlaneActor.SetActorScale3D(Scale);
			ApplyOptionalLabelAndTag(PlaneActor, Label, n"CodeModeGround");
			return PlaneActor;
		}

		APointLight SpawnPointLight(
			UWorld World,
			const FString& Label,
			const FVector& Location,
			float32 Intensity,
			float32 AttenuationRadius,
			bool bCastShadows)
		{
			UWorld TargetWorld = ResolveTargetWorld(World);
			if (TargetWorld == nullptr)
			{
				return nullptr;
			}

			FTransform SpawnTransform(FRotator::ZeroRotator, Location, FVector::OneVector);
			FActorSpawnParameters Params = MakeAlwaysSpawnParams();
			APointLight LightActor = Cast<APointLight>(TargetWorld.SpawnActor(APointLight::StaticClass(), SpawnTransform, Params));
			if (LightActor == nullptr)
			{
				return nullptr;
			}

			USceneComponent LightRoot = LightActor.GetRootComponent();
			if (LightRoot != nullptr)
			{
				LightRoot.SetMobility(EComponentMobility::Movable);
				LightRoot.SetVisibility(true, true);
			}
			ApplyOptionalLabelAndTag(LightActor, Label, n"CodeModeLight");
			if (Intensity > 50000.0f)
			{
				LightActor.Tags.Add(n"CodeModeOverbright");
			}
			if (AttenuationRadius > 1500.0f)
			{
				LightActor.Tags.Add(n"CodeModeWideRadius");
			}
			if (bCastShadows)
			{
				LightActor.Tags.Add(n"CodeModeShadowCaster");
			}
			return LightActor;
		}

		ADirectionalLight SpawnDirectionalLight(
			UWorld World,
			const FString& Label,
			const FRotator& Rotation,
			float32 Intensity)
		{
			UWorld TargetWorld = ResolveTargetWorld(World);
			if (TargetWorld == nullptr)
			{
				return nullptr;
			}

			FTransform SpawnTransform(Rotation, FVector(0.0, 0.0, 500.0), FVector::OneVector);
			FActorSpawnParameters Params = MakeAlwaysSpawnParams();
			ADirectionalLight SunActor = Cast<ADirectionalLight>(TargetWorld.SpawnActor(ADirectionalLight::StaticClass(), SpawnTransform, Params));
			if (SunActor == nullptr)
			{
				return nullptr;
			}

			USceneComponent SunRoot = SunActor.GetRootComponent();
			if (SunRoot != nullptr)
			{
				SunRoot.SetMobility(EComponentMobility::Movable);
				SunRoot.SetVisibility(true, true);
			}
			ApplyOptionalLabelAndTag(SunActor, Label, n"CodeModeLight");
			if (Intensity > 0.0f)
			{
				SunActor.Tags.Add(n"CodeModeDirectionalSun");
			}
			return SunActor;
		}

		ASpotLight SpawnSpotLight(
			UWorld World,
			const FString& Label,
			const FVector& Location,
			const FRotator& Rotation,
			float32 Intensity)
		{
			UWorld TargetWorld = ResolveTargetWorld(World);
			if (TargetWorld == nullptr)
			{
				return nullptr;
			}

			FTransform SpawnTransform(Rotation, Location, FVector::OneVector);
			FActorSpawnParameters Params = MakeAlwaysSpawnParams();
			ASpotLight SpotActor = Cast<ASpotLight>(TargetWorld.SpawnActor(ASpotLight::StaticClass(), SpawnTransform, Params));
			if (SpotActor == nullptr)
			{
				return nullptr;
			}

			USceneComponent SpotRoot = SpotActor.GetRootComponent();
			if (SpotRoot != nullptr)
			{
				SpotRoot.SetMobility(EComponentMobility::Movable);
				SpotRoot.SetVisibility(true, true);
			}
			ApplyOptionalLabelAndTag(SpotActor, Label, n"CodeModeLight");
			if (Intensity > 0.0f)
			{
				SpotActor.Tags.Add(n"CodeModeSpotAccent");
			}
			return SpotActor;
		}

		FString BuildWorldSnapshotJson(UWorld World)
		{
			UWorld TargetWorld = ResolveTargetWorld(World);
			FString WorldName = TargetWorld != nullptr ? f"{TargetWorld.GetName()}" : "";

			TArray<AActor> AllActors;
			TArray<AStaticMeshActor> MeshActors;
			TArray<APointLight> PointLights;
			TArray<ADirectionalLight> DirectionalLights;
			TArray<ASpotLight> SpotLights;
			TArray<AActor> TaggedTargets;
			TArray<AActor> AnomalyActors;

			if (TargetWorld != nullptr)
			{
				GetAllActorsOfClass(AllActors);
				GetAllActorsOfClass(MeshActors);
				GetAllActorsOfClass(PointLights);
				GetAllActorsOfClass(DirectionalLights);
				GetAllActorsOfClass(SpotLights);
				GetAllActorsOfClassWithTag(n"CodeModeTarget", TaggedTargets);
				GetAllActorsOfClassWithTag(n"CodeModeAnomaly", AnomalyActors);
			}

			int32 TotalLights = PointLights.Num() + DirectionalLights.Num() + SpotLights.Num();

			FString Json = "{";
			Json += CodeMode::Json::FieldStr("worldName", WorldName) + ",";
			Json += CodeMode::Json::FieldInt("actorCount", AllActors.Num()) + ",";
			Json += CodeMode::Json::FieldInt("staticMeshActorCount", MeshActors.Num()) + ",";
			Json += CodeMode::Json::FieldInt("lightCount", TotalLights) + ",";
			Json += CodeMode::Json::FieldInt("taggedActorCount", TaggedTargets.Num()) + ",";
			Json += CodeMode::Json::FieldInt("anomalyActorCount", AnomalyActors.Num());
			Json += "}";
			return Json;
		}

		FString ProvisionStandardSceneActors(UWorld World)
		{
			UWorld TargetWorld = ResolveTargetWorld(World);
			if (TargetWorld == nullptr)
			{
				return BuildWorldSnapshotJson(nullptr);
			}

			// Ground floor plane for line traces, sweeps, and navigation probes
			SpawnGroundPlane(TargetWorld, "CM_GroundFloor", FVector(0.0, 0.0, 0.0), FVector(50.0, 50.0, 1.0));

			// Valid tagged scene actors for inspection, mutation, undo, material, and layout tests
			AStaticMeshActor TargetCube = SpawnStaticMeshActor(
				TargetWorld, "CM_Target_Cube_A", FVector(0.0, 0.0, 50.0), FVector(1.0, 1.0, 1.0), n"CodeModeTarget", true);
			if (TargetCube != nullptr)
			{
				TargetCube.Tags.Add(n"CodeModeScene");
			}

			AStaticMeshActor MutableCube = SpawnStaticMeshActor(
				TargetWorld, "CM_Mutable_Cube_B", FVector(250.0, 0.0, 50.0), FVector(1.0, 1.0, 1.0), n"CodeModeMutable", true);
			if (MutableCube != nullptr)
			{
				MutableCube.Tags.Add(n"CodeModeTarget");
			}

			AStaticMeshActor UndoCube = SpawnStaticMeshActor(
				TargetWorld, "CM_Undo_Cube_C", FVector(500.0, 0.0, 50.0), FVector(1.0, 1.0, 1.0), n"CodeModeUndoTarget", true);
			if (UndoCube != nullptr)
			{
				UndoCube.Tags.Add(n"CodeModeTarget");
			}

			AStaticMeshActor MaterialCube = SpawnStaticMeshActor(
				TargetWorld, "CM_Material_Cube_D", FVector(0.0, 250.0, 50.0), FVector(1.0, 1.0, 1.0), n"CodeModeMaterial", true);
			if (MaterialCube != nullptr)
			{
				MaterialCube.Tags.Add(n"CodeModeTarget");
			}

			AStaticMeshActor VehicleAnchor = SpawnStaticMeshActor(
				TargetWorld, "CM_HeroVehicle_Anchor", FVector(-250.0, 0.0, 50.0), FVector(2.0, 1.0, 1.0), n"HeroWorkVehicle", true);
			if (VehicleAnchor != nullptr)
			{
				VehicleAnchor.Tags.Add(n"CodeModeTarget");
			}

			// Intentionally anomalous actors for audit, detection, and validation coverage
			SpawnStaticMeshActor(
				TargetWorld, "CM_Anomaly_NegativeScale", FVector(250.0, 250.0, 50.0), FVector(-1.0, 1.0, 1.0), n"CodeModeAnomaly", true);

			SpawnStaticMeshActor(
				TargetWorld, "CM_Anomaly_TinyScale", FVector(500.0, 250.0, 50.0), FVector(0.001, 0.001, 0.001), n"CodeModeAnomaly", true);

			SpawnStaticMeshActor(
				TargetWorld, "CM_Anomaly_NoCollisionMesh", FVector(-250.0, 250.0, 50.0), FVector(1.0, 1.0, 1.0), n"CodeModeAnomaly", false);

			AActor HiddenActor = SpawnTaggedActor(
				TargetWorld, "CM_Anomaly_HiddenActor", FVector(-500.0, 250.0, 50.0), FVector(1.0, 1.0, 1.0), n"CodeModeAnomaly");
			if (HiddenActor != nullptr)
			{
				USceneComponent HiddenRoot = HiddenActor.GetRootComponent();
				if (HiddenRoot != nullptr)
				{
					HiddenRoot.SetHiddenInGame(true, true);
					HiddenRoot.SetVisibility(false, true);
				}
			}

			// Lighting rig: valid primary lights plus overlapping and high-intensity anomalies
			SpawnDirectionalLight(TargetWorld, "CM_Sun_Primary", FRotator(-45.0, 30.0, 0.0), 3.14f);
			SpawnPointLight(TargetWorld, "CM_PointLight_Key", FVector(0.0, 0.0, 300.0), 5000.0f, 1000.0f, true);
			SpawnPointLight(TargetWorld, "CM_PointLight_OverlapA", FVector(100.0, 100.0, 250.0), 3000.0f, 800.0f, true);
			SpawnPointLight(TargetWorld, "CM_PointLight_OverlapB", FVector(110.0, 105.0, 250.0), 3000.0f, 800.0f, true);
			SpawnPointLight(TargetWorld, "CM_PointLight_Overbright", FVector(-200.0, -200.0, 280.0), 500000.0f, 2000.0f, true);
			SpawnSpotLight(TargetWorld, "CM_SpotLight_Accent", FVector(300.0, -250.0, 320.0), FRotator(-35.0, 135.0, 0.0), 8000.0f);

			return BuildWorldSnapshotJson(TargetWorld);
		}

		FString SetupRuntimeGameWorld()
		{
			return ProvisionStandardSceneActors(CodeMode::GetWorld());
		}
	}
}
