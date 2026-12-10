/**
 * @summary Instanced static mesh, hierarchical instanced static mesh, and instanced skinned mesh component bindings.
 * @topic Unreal, LightingAndRendering, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin ism-add-update-custom-data-and-remove
 * @summary Adding, batching, transforming, attaching custom data, removing, and clearing instances updates ISM component state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UInstancedStaticMeshComponent Ism = UInstancedStaticMeshComponent::Create(Host, FName("TestIsm"));
	if (Ism == nullptr)
	{
		return 2;
	}

	Ism.SetNumCustomDataFloats(2);

	FTransform FirstTf = FTransform(FRotator::ZeroRotator, FVector(100.0, 200.0, 300.0), FVector::OneVector);
	int32 FirstIdx = Ism.AddInstance(FirstTf, false);
	if (FirstIdx != 0 || Ism.GetInstanceCount() != 1)
	{
		return 3;
	}

	TArray<FTransform> BatchTransforms;
	BatchTransforms.Add(FTransform(FRotator::ZeroRotator, FVector(10.0, 0.0, 0.0), FVector::OneVector));
	BatchTransforms.Add(FTransform(FRotator::ZeroRotator, FVector(20.0, 0.0, 0.0), FVector::OneVector));
	TArray<int32> AddedIndices = Ism.AddInstances(BatchTransforms, true, false, false);
	if (AddedIndices.Num() != 2 || Ism.GetInstanceCount() != 3)
	{
		return 4;
	}

	FTransform ReadBack;
	bool bGotTf = Ism.GetInstanceTransform(0, ReadBack, false);
	if (!bGotTf || FMath::Abs(ReadBack.GetLocation().X - 100.0) > 0.01)
	{
		return 5;
	}

	FTransform UpdatedTf = FTransform(FRotator::ZeroRotator, FVector(500.0, 0.0, 0.0), FVector::OneVector);
	bool bUpdated = Ism.UpdateInstanceTransform(0, UpdatedTf, false, false, true);
	if (!bUpdated)
	{
		return 6;
	}

	FTransform ReadUpdated;
	Ism.GetInstanceTransform(0, ReadUpdated, false);
	if (FMath::Abs(ReadUpdated.GetLocation().X - 500.0) > 0.01)
	{
		return 7;
	}

	bool bSetCustom = Ism.SetCustomDataValue(0, 1, 0.75f, false);
	if (!bSetCustom)
	{
		return 8;
	}

	bool bRemoved = Ism.RemoveInstance(1);
	if (!bRemoved || Ism.GetInstanceCount() != 2)
	{
		return 9;
	}

	Ism.ClearInstances();
	if (Ism.GetInstanceCount() != 0)
	{
		return 10;
	}

	return 0;
}
/** @end */

/**
 * @begin hism-subclass-and-lod-distance-scale
 * @summary Hierarchical instanced static mesh preserves instance management parity and updates LOD distance scale.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UHierarchicalInstancedStaticMeshComponent Hism = UHierarchicalInstancedStaticMeshComponent::Create(Host, FName("TestHism"));
	if (Hism == nullptr)
	{
		return 2;
	}

	Hism.SetLODDistanceScale(2.5f);
	if (FMath::Abs(Hism.GetLODDistanceScale() - 2.5f) > 0.001f)
	{
		return 3;
	}

	FTransform InstA = FTransform(FRotator::ZeroRotator, FVector(50.0, 25.0, 0.0), FVector::OneVector);
	FTransform InstB = FTransform(FRotator::ZeroRotator, FVector(150.0, 75.0, 0.0), FVector::OneVector);
	Hism.AddInstance(InstA, false);
	Hism.AddInstance(InstB, false);
	if (Hism.GetInstanceCount() != 2)
	{
		return 4;
	}

	FTransform ReadInst;
	if (!Hism.GetInstanceTransform(1, ReadInst, false) || FMath::Abs(ReadInst.GetLocation().X - 150.0) > 0.01)
	{
		return 5;
	}

	Hism.ClearInstances();
	if (Hism.GetInstanceCount() != 0)
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin instanced-skinned-mesh-lifecycle
 * @summary Adding an instance, updating transform, animation index, and custom data work cleanly on an instanced skinned mesh component.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UInstancedSkinnedMeshComponent SkinnedIsm = UInstancedSkinnedMeshComponent::Create(Host, FName("TestSkinnedIsm"));
	if (SkinnedIsm == nullptr)
	{
		return 2;
	}

	SkinnedIsm.SetNumCustomDataFloats(2);
	FTransform StartTf = FTransform(FRotator::ZeroRotator, FVector(40.0, 80.0, 0.0), FVector::OneVector);
	FPrimitiveInstanceId InstId = SkinnedIsm.AddInstance(StartTf, 0, false);
	if (SkinnedIsm.GetInstanceCount() != 1)
	{
		return 3;
	}

	FTransform MovedTf = FTransform(FRotator::ZeroRotator, FVector(120.0, 160.0, 0.0), FVector::OneVector);
	bool bMoved = SkinnedIsm.SetInstanceTransform(InstId, MovedTf, false);
	if (!bMoved)
	{
		return 4;
	}

	FTransform ReadTf;
	if (!SkinnedIsm.GetInstanceTransform(InstId, ReadTf, false) || FMath::Abs(ReadTf.GetLocation().X - 120.0) > 0.01)
	{
		return 5;
	}

	bool bAnimSet = SkinnedIsm.SetInstanceAnimationIndex(InstId, 1);
	if (!bAnimSet)
	{
		return 6;
	}

	int32 OutAnimIdx = -1;
	bool bAnimGot = SkinnedIsm.GetInstanceAnimationIndex(InstId, OutAnimIdx);
	if (!bAnimGot || OutAnimIdx != 1)
	{
		return 7;
	}

	bool bCustomOk = SkinnedIsm.SetCustomDataValue(InstId, 0, 0.5f);
	if (!bCustomOk)
	{
		return 8;
	}

	SkinnedIsm.ClearInstances();
	if (SkinnedIsm.GetInstanceCount() != 0)
	{
		return 9;
	}

	return 0;
}
/** @end */
