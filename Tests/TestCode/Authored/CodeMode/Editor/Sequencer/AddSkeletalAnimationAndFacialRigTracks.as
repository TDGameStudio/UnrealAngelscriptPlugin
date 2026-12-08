/**
 * @version v1
 * @summary Adds aligned body and facial performance UMovieSceneSkeletalAnimationTracks onto a MetaHuman possessable in a LevelSequence.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * add-skeletal-animation-and-facial-rig-tracks
 */
/**
 * @begin add-skeletal-animation-and-facial-rig-tracks
 * @summary Resolves Body and Face skeletal mesh bindings in LS_AI_HeroDialogueIntro and places synchronized body idle/gesture and facial AnimSequence sections.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro could not be loaded.");
}

UAnimSequence BodyAnim = Cast<UAnimSequence>(AssetSub.LoadAsset("/Game/Characters/Hero/Anims/AS_Hero_DialogueGesture"));
UAnimSequence FaceAnim = Cast<UAnimSequence>(AssetSub.LoadAsset("/Game/Characters/Hero/Anims/AS_Hero_FacePerformance"));
if (BodyAnim == nullptr || FaceAnim == nullptr)
{
	Throw("Required body or facial UAnimSequence assets were not found.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

int32 TicksPerFrame = 1000;
int32 TracksAdded = 0;
FJsonArray AssignedTracks;

for (int32 Idx = 0; Idx < MovieScene.GetPossessableCount(); ++Idx)
{
	FMovieScenePossessable Poss = MovieScene.GetPossessable(Idx);
	FString BindingName = Poss.GetName();

	UAnimSequence TargetAnim = nullptr;
	FString RoleTag = "";
	if (BindingName.Contains("Face"))
	{
		TargetAnim = FaceAnim;
		RoleTag = "FacialRig";
	}
	else if (BindingName.Contains("Body") || BindingName.Contains("CharacterMesh"))
	{
		TargetAnim = BodyAnim;
		RoleTag = "BodyRig";
	}
	else
	{
		continue;
	}

	UMovieSceneSkeletalAnimationTrack AnimTrack = MovieScene.FindTrack<UMovieSceneSkeletalAnimationTrack>(Poss.GetGuid());
	if (AnimTrack == nullptr)
	{
		AnimTrack = MovieScene.AddTrack<UMovieSceneSkeletalAnimationTrack>(Poss.GetGuid());
	}

	UMovieSceneSkeletalAnimationSection AnimSection = Cast<UMovieSceneSkeletalAnimationSection>(AnimTrack.CreateNewSection());
	AnimSection.Params.Animation = TargetAnim;
	AnimSection.Params.PlayRate = 1.0f;
	int32 ClipFrames = int32(TargetAnim.GetPlayLength() * 24.0f);
	AnimSection.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(ClipFrames * TicksPerFrame)));
	AnimTrack.AddSection(AnimSection);
	TracksAdded += 1;

	FJsonObject Entry;
	Entry.SetStringField("bindingName", BindingName);
	Entry.SetStringField("role", RoleTag);
	Entry.SetStringField("animationAsset", TargetAnim.GetPathName());
	Entry.SetNumberField("clipFrames", ClipFrames);
	AssignedTracks.AddObject(Entry);
}

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("skeletalTracksAdded", TracksAdded);
Report.SetArrayField("assignedTracks", AssignedTracks);

UE_LOGFMT(LogAngelscript, Log, "Assigned {} skeletal and facial animation tracks in {}.", TracksAdded, Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
