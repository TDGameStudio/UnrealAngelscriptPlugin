/**
 * @version v1
 * @summary Cross-checks playing root-motion UAnimMontages against active GAS abilities to detect animation desync after ability cancellation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GAS
 * @topic Cap:AnimAudioNiagara
 *
 * check-ability-montage-root-motion-tag-sync
 */
/**
 * @begin check-ability-montage-root-motion-tag-sync
 * @summary Compares each character's USkeletalMeshComponent active montage and root-motion state with ASC CurrentMontage and active ability specs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GAS montage root-motion sync audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 AuditedCharacters = 0;
FJsonArray Desyncs;

for (int32 i = 0; i < Characters.Num(); ++i)
{
	ACharacter Char = Characters[i];
	if (Char == nullptr)
	{
		continue;
	}

	UAbilitySystemComponent ASC = GASDebug::GetAbilitySystemComponent(Char);
	USkeletalMeshComponent Mesh = Char.GetMesh();
	if (ASC == nullptr || Mesh == nullptr)
	{
		continue;
	}

	UAnimInstance AnimInst = Mesh.GetAnimInstance();
	if (AnimInst == nullptr)
	{
		continue;
	}

	AuditedCharacters += 1;
	UAnimMontage AnimActiveMontage = AnimInst.GetCurrentActiveMontage();
	FGASMontageSyncSnapshot AscMontage = GASDebug::GetCurrentMontageSnapshot(ASC);

	FString AnimMontageName = (AnimActiveMontage != nullptr) ? AnimActiveMontage.GetName() : "";
	bool bAnimPlaying = AnimInst.IsAnyMontagePlaying();
	bool bAscExpectsMontage = AscMontage.bHasActiveAbilityMontage;

	bool bMontageNameMismatch = (bAnimPlaying && bAscExpectsMontage && AnimMontageName != AscMontage.ExpectedMontageName);
	bool bAscStuckWithoutAnim = (bAscExpectsMontage && !bAnimPlaying);
	bool bOrphanRootMotionAfterCancel = (bAnimPlaying && !bAscExpectsMontage && AscMontage.bWasRecentlyCancelled && AscMontage.bAnimHasRootMotion);

	if (bMontageNameMismatch || bAscStuckWithoutAnim || bOrphanRootMotionAfterCancel)
	{
		FJsonObject Entry;
		Entry.SetStringField("character", Char.GetActorNameOrLabel());
		Entry.SetStringField("animInstanceMontage", AnimMontageName);
		Entry.SetStringField("ascExpectedMontage", AscMontage.ExpectedMontageName);
		Entry.SetStringField("owningAbility", AscMontage.AnimatingAbilityClassName);
		Entry.SetBoolField("montageNameMismatch", bMontageNameMismatch);
		Entry.SetBoolField("ascStuckWithoutAnim", bAscStuckWithoutAnim);
		Entry.SetBoolField("orphanRootMotionAfterCancel", bOrphanRootMotionAfterCancel);
		Desyncs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedCharacters", AuditedCharacters);
Report.SetNumberField("desyncCount", Desyncs.Num());
Report.SetArrayField("desyncs", Desyncs);

if (Desyncs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GAS montage sync audit detected {} root-motion/montage desyncs across {} characters.", Desyncs.Num(), AuditedCharacters);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GAS montage sync audit passed across {} ASC characters.", AuditedCharacters);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
