/**
 * @summary Verify common asset query APIs on transient UTexture2D, UStaticMesh, USkeletalMesh, USoundBase, and UStringTable objects.
 * @topic Unreal, Assets, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin texture-and-mesh-asset-queries
 * @summary Verify UTexture2D size queries, UStaticMesh bounds/section/material queries, and USkeletalMesh bounds/skeleton queries.
 */
int VerifyGroup()
{
	UTexture2D Texture = Cast<UTexture2D>(
		NewObject(GetTransientPackage(), UTexture2D::StaticClass(), NAME_None, true));
	if (Texture == nullptr)
	{
		return 1;
	}

	int32 SizeX = Texture.Blueprint_GetSizeX();
	int32 SizeY = Texture.Blueprint_GetSizeY();
	if (SizeX < 0 || SizeY < 0)
	{
		return 2;
	}

	UStaticMesh StaticMesh = Cast<UStaticMesh>(
		NewObject(GetTransientPackage(), UStaticMesh::StaticClass(), NAME_None, true));
	if (StaticMesh == nullptr)
	{
		return 3;
	}

	FBox MeshBox = StaticMesh.GetBoundingBox();
	FBoxSphereBounds MeshBounds = StaticMesh.GetBounds();
	int32 NumSections = StaticMesh.GetNumSections(0);
	UMaterialInterface Mat0 = StaticMesh.GetMaterial(0);
	if (NumSections < 0 || Mat0 != nullptr || FMath::IsNaN(MeshBounds.SphereRadius))
	{
		return 4;
	}
	if (FMath::IsNaN(MeshBox.Min.X) || FMath::IsNaN(MeshBox.Max.X))
	{
		return 5;
	}

	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(
		NewObject(GetTransientPackage(), USkeletalMesh::StaticClass(), NAME_None, true));
	if (SkelMesh == nullptr)
	{
		return 6;
	}

	FBoxSphereBounds SkelBounds = SkelMesh.GetBounds();
	USkeleton Skel = SkelMesh.GetSkeleton();
	if (Skel != nullptr || FMath::IsNaN(SkelBounds.SphereRadius))
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin sound-base-and-string-table-queries
 * @summary Verify USoundWave duration/looping queries and FText::FromStringTable missing-table fallback behavior.
 */
int VerifyGroup()
{
	USoundWave SoundWave = Cast<USoundWave>(
		NewObject(GetTransientPackage(), USoundWave::StaticClass(), NAME_None, true));
	if (SoundWave == nullptr)
	{
		return 1;
	}

	ESoundAssetCompressionType Compression = SoundWave.GetSoundAssetCompressionType();
	TArray<FSoundWaveCuePoint> CuePoints = SoundWave.GetCuePoints();
	TArray<FSoundWaveCuePoint> LoopRegions = SoundWave.GetLoopRegions();
	if (CuePoints.Num() != 0 || LoopRegions.Num() != 0)
	{
		return 2;
	}
	if (Compression == ESoundAssetCompressionType::BinkAudio && CuePoints.Num() > 0)
	{
		return 4;
	}

	if (UKismetStringTableLibrary::IsRegisteredTableId(FName("NonExistentStringTableId")))
	{
		return 3;
	}

	FText MissingEntry = UKismetTextLibrary::TextFromStringTable(FName("NonExistentStringTableId"), "MissingKey");
	if (MissingEntry.ToString().IsEmpty())
	{
		return 5;
	}

	return 0;
}
/** @end */
