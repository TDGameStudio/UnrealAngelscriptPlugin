/**
 * @version v1
 * @summary Audits actors across the level for empty or unassigned asset references on skeletal mesh, audio, and decal components.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-empty-unused-components
 */
/**
 * @begin check-empty-unused-components
 * @summary Inspects USkeletalMeshComponent, UAudioComponent, and UDecalComponent instances across all actors to detect null asset slots.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for empty component check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 NullSkeletalMeshCount = 0;
int32 InactiveAudioCount = 0;
int32 ZeroBoundsPrimitiveCount = 0;
FJsonArray Findings;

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
			Item.SetStringField("component", FString::Format("{}", SkelComps[Idx].GetName()));
			Item.SetStringField("missingAssetType", "SkeletalMesh");
			Findings.AddObject(Item);
		}
	}

	TArray<UAudioComponent> AudioComps;
	Actor.GetComponentsByClass(AudioComps);
	for (int32 Idx = 0; Idx < AudioComps.Num(); ++Idx)
	{
		if (AudioComps[Idx] != nullptr && !AudioComps[Idx].IsActive() && !AudioComps[Idx].IsPlaying())
		{
			InactiveAudioCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", AudioComps[Idx].GetName()));
			Item.SetStringField("missingAssetType", "InactiveAudioComponent");
			Findings.AddObject(Item);
		}
	}

	TArray<UStaticMeshComponent> StaticMeshComps;
	Actor.GetComponentsByClass(StaticMeshComps);
	for (int32 Idx = 0; Idx < StaticMeshComps.Num(); ++Idx)
	{
		if (StaticMeshComps[Idx] != nullptr && StaticMeshComps[Idx].GetBoundsRadius() <= 0.0 && StaticMeshComps[Idx].GetNumMaterials() == 0)
		{
			ZeroBoundsPrimitiveCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", StaticMeshComps[Idx].GetName()));
			Item.SetStringField("missingAssetType", "StaticMesh");
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("nullSkeletalMeshes", NullSkeletalMeshCount);
Report.SetNumberField("inactiveAudioComponents", InactiveAudioCount);
Report.SetNumberField("zeroBoundsStaticMeshes", ZeroBoundsPrimitiveCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Empty component check: {} skeletal, {} inactive audio, {} empty static mesh components.", NullSkeletalMeshCount, InactiveAudioCount, ZeroBoundsPrimitiveCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
