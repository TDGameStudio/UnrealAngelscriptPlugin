/**
 * @version v1
 * @summary Audits actors across the level for empty or unassigned asset references on skeletal mesh, audio, and decal components.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-empty-or-unused-actor-components
 */
/**
 * @begin audit-empty-or-unused-actor-components
 * @summary Inspects USkeletalMeshComponent, UAudioComponent, and UDecalComponent instances across all actors to detect null asset slots.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for empty component asset audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 NullSkeletalMeshCount = 0;
int32 NullAudioSoundCount = 0;
int32 NullDecalMaterialCount = 0;
FJsonArray BrokenComponents;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);
	for (int32 Idx = 0; Idx < SkelComps.Num(); ++Idx)
	{
		if (SkelComps[Idx] != nullptr && SkelComps[Idx].GetSkeletalMeshAsset() == nullptr)
		{
			NullSkeletalMeshCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", f"{SkelComps[Idx].GetName()}");
			Item.SetStringField("missingAssetType", "SkeletalMesh");
			BrokenComponents.AddObject(Item);
		}
	}

	TArray<UAudioComponent> AudioComps;
	Actor.GetComponentsByClass(AudioComps);
	for (int32 Idx = 0; Idx < AudioComps.Num(); ++Idx)
	{
		if (AudioComps[Idx] != nullptr && AudioComps[Idx].Sound == nullptr)
		{
			NullAudioSoundCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", f"{AudioComps[Idx].GetName()}");
			Item.SetStringField("missingAssetType", "SoundBase");
			BrokenComponents.AddObject(Item);
		}
	}

	TArray<UDecalComponent> DecalComps;
	Actor.GetComponentsByClass(DecalComps);
	for (int32 Idx = 0; Idx < DecalComps.Num(); ++Idx)
	{
		if (DecalComps[Idx] != nullptr && DecalComps[Idx].GetDecalMaterial() == nullptr)
		{
			NullDecalMaterialCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", f"{DecalComps[Idx].GetName()}");
			Item.SetStringField("missingAssetType", "DecalMaterial");
			BrokenComponents.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("nullSkeletalMeshes", NullSkeletalMeshCount);
Report.SetNumberField("nullAudioSounds", NullAudioSoundCount);
Report.SetNumberField("nullDecalMaterials", NullDecalMaterialCount);
Report.SetArrayField("brokenComponents", BrokenComponents);

Log(f"Empty component audit: {NullSkeletalMeshCount} skeletal, {NullAudioSoundCount} audio, {NullDecalMaterialCount} decal nulls.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
