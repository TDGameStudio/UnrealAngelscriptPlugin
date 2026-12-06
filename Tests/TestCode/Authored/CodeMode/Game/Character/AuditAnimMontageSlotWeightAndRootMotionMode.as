/**
 * @version v1
 * @summary Audit UAnimInstance RootMotionMode and skeletal mesh AnimClass configuration against character movement root-motion expectations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AnimRuntime
 *
 * audit-anim-montage-slot-weight-and-root-motion-mode
 */
/**
 * @begin audit-anim-montage-slot-weight-and-root-motion-mode
 * @summary Checks each character's AnimClass, UAnimInstance::RootMotionMode, and active root motion state to flag mismatched root-motion setups.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for anim root motion mode audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
TMap<FString, int32> RootMotionModeCounts;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.Mesh == nullptr)
	{
		continue;
	}

	USkeletalMeshComponent Mesh = Char.Mesh;
	if (Mesh.GetSkeletalMeshAsset() != nullptr && Mesh.GetAnimInstance() == nullptr && !Char.IsHidden())
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "VisibleCharacterSkeletalMeshMissingAnimInstance");
		Issues.AddObject(Item);
		continue;
	}

	UAnimInstance AnimInst = Mesh.GetAnimInstance();
	if (AnimInst == nullptr)
	{
		continue;
	}

	ERootMotionMode RMMode = AnimInst.RootMotionMode;
	FString ModeStr = f"{RMMode}";
	if (RootMotionModeCounts.Contains(ModeStr))
	{
		RootMotionModeCounts[ModeStr] = RootMotionModeCounts[ModeStr] + 1;
	}
	else
	{
		RootMotionModeCounts.Add(ModeStr, 1);
	}

	if (AnimInst.IsAnyMontagePlaying())
	{
		UAnimMontage Active = AnimInst.GetCurrentActiveMontage();
		if (Active != nullptr && Active.HasRootMotion() && RMMode == ERootMotionMode::IgnoreRootMotion)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Char.GetActorNameOrLabel());
			Item.SetStringField("montage", Active.GetName());
			Item.SetStringField("rootMotionMode", ModeStr);
			Item.SetStringField("issue", "RootMotionMontagePlayingWhileRootMotionIgnored");
			Issues.AddObject(Item);
		}
	}
}

FJsonObject ModeSummary;
for (auto Key, auto Value : RootMotionModeCounts)
{
	ModeSummary.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetObjectField("rootMotionModeHistogram", ModeSummary);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Anim root-motion mode audit checked {Characters.Num()} characters ({Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
