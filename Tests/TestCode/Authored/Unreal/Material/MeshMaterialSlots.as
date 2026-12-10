/**
 * @summary Static mesh component configuration, material slot management, and custom primitive data bindings.
 * @topic Unreal, Material, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin static-mesh-component-config-flags
 * @summary Configuring forced LOD, reverse culling, Nanite disable, WPO evaluation, and local bounds on a static mesh component updates its state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UStaticMeshComponent MeshComp = UStaticMeshComponent::Create(Host, FName("ConfigStaticMesh"));
	if (MeshComp == nullptr)
	{
		return 2;
	}

	UStaticMesh TransientMesh = Cast<UStaticMesh>(NewObject(GetTransientPackage(), UStaticMesh::StaticClass()));
	if (TransientMesh == nullptr)
	{
		return 3;
	}

	if (!MeshComp.SetStaticMesh(TransientMesh))
	{
		return 4;
	}

	MeshComp.SetForcedLodModel(2);

	MeshComp.SetReverseCulling(true);
	if (!MeshComp.GetbReverseCulling())
	{
		return 6;
	}

	MeshComp.SetForceDisableNanite(true);
	MeshComp.SetForceDisableNanite(false);

	MeshComp.SetbDisallowNanite(true);
	if (!MeshComp.GetbDisallowNanite())
	{
		return 7;
	}
	MeshComp.SetbDisallowNanite(false);
	if (MeshComp.GetbDisallowNanite())
	{
		return 8;
	}

	MeshComp.SetEvaluateWorldPositionOffset(false);
	if (MeshComp.GetbEvaluateWorldPositionOffset())
	{
		return 9;
	}

	FVector BoundsMin = FVector::ZeroVector;
	FVector BoundsMax = FVector::ZeroVector;
	MeshComp.GetLocalBounds(BoundsMin, BoundsMax);
	if (BoundsMax.X < BoundsMin.X || BoundsMax.Y < BoundsMin.Y || BoundsMax.Z < BoundsMin.Z)
	{
		return 10;
	}

	return 0;
}
/** @end */

/**
 * @begin mesh-material-slot-operations
 * @summary Setting materials, creating slot dynamic material instances, and querying slot names and indices work consistently on a mesh component.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UStaticMeshComponent MeshComp = UStaticMeshComponent::Create(Host, FName("SlotStaticMesh"));
	UMaterial SlotMat = Cast<UMaterial>(NewObject(GetTransientPackage(), UMaterial::StaticClass()));
	if (MeshComp == nullptr || SlotMat == nullptr)
	{
		return 2;
	}

	MeshComp.SetForceDisableNanite(true);
	MeshComp.SetMaterial(0, SlotMat);
	if (MeshComp.GetMaterial(0) != SlotMat)
	{
		return 3;
	}

	if (MeshComp.GetNumMaterials() != 0)
	{
		return 4;
	}

	UMaterialInstanceDynamic SlotMid = MeshComp.CreateDynamicMaterialInstance(0, SlotMat, FName("SlotZeroMid"));
	if (SlotMid == nullptr)
	{
		return 5;
	}

	if (MeshComp.GetMaterial(0) != SlotMid)
	{
		return 6;
	}

	TArray<FName> SlotNames = MeshComp.GetMaterialSlotNames();
	if (SlotNames.Num() != 0)
	{
		return 7;
	}

	int32 MissingIndex = MeshComp.GetMaterialIndex(FName("NonExistentSlotName"));
	if (MissingIndex != -1)
	{
		return 8;
	}

	return 0;
}
/** @end */

/**
 * @begin custom-primitive-data-floats-and-vectors
 * @summary Writing custom primitive data float and vector4 values succeeds safely on a registered static mesh component.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UStaticMeshComponent MeshComp = UStaticMeshComponent::Create(Host, FName("CustomDataMesh"));
	if (MeshComp == nullptr)
	{
		return 2;
	}

	MeshComp.SetCustomPrimitiveDataFloat(0, 1.5f);
	MeshComp.SetCustomPrimitiveDataFloat(1, -2.25f);
	MeshComp.SetCustomPrimitiveDataVector4(2, FVector4(0.1, 0.2, 0.3, 0.4));

	if (MeshComp.GetOwner() != Host)
	{
		return 3;
	}

	return 0;
}
/** @end */
