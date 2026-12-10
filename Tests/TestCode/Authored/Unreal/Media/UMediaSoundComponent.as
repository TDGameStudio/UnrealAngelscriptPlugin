/**
 * @summary Headless verification of UMediaSoundComponent media player binding, spectral analysis, and envelope following.
 * @topic Unreal, Media, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin media-sound-component-player-binding
 * @summary Verifies SetMediaPlayer and GetMediaPlayer round-trip including null reset on a spawned actor component.
 */
UCLASS()
class AMediaSoundHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	UMediaSoundComponent MediaSound;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AMediaSoundHostActor Host = Cast<AMediaSoundHostActor>(SpawnActor(AMediaSoundHostActor::StaticClass()));
	if (Host == nullptr || Host.MediaSound == nullptr)
	{
		return 2;
	}

	UMediaSoundComponent MediaSound = Host.MediaSound;
	if (MediaSound.GetMediaPlayer() != nullptr)
	{
		return 3;
	}

	UMediaPlayer Player = Cast<UMediaPlayer>(NewObject(GetTransientPackage(), UMediaPlayer::StaticClass()));
	if (Player == nullptr)
	{
		return 4;
	}

	MediaSound.SetMediaPlayer(Player);
	if (MediaSound.GetMediaPlayer() != Player)
	{
		return 5;
	}

	MediaSound.SetMediaPlayer(nullptr);
	if (MediaSound.GetMediaPlayer() != nullptr)
	{
		return 6;
	}

	Host.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin media-sound-component-spectral-and-envelope
 * @summary Verifies SetEnableSpectralAnalysis, SetSpectralAnalysisSettings, GetSpectralData, and SetEnableEnvelopeFollowing under null audio device.
 */
UCLASS()
class AMediaSpectralHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	UMediaSoundComponent MediaSound;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AMediaSpectralHostActor Host = Cast<AMediaSpectralHostActor>(SpawnActor(AMediaSpectralHostActor::StaticClass()));
	if (Host == nullptr || Host.MediaSound == nullptr)
	{
		return 2;
	}

	UMediaSoundComponent MediaSound = Host.MediaSound;
	TArray<float32> Frequencies;
	Frequencies.Add(120.0f);
	Frequencies.Add(440.0f);
	Frequencies.Add(1760.0f);

	MediaSound.SetEnableSpectralAnalysis(true);
	MediaSound.SetSpectralAnalysisSettings(Frequencies, EMediaSoundComponentFFTSize::Medium_512);
	TArray<FMediaSoundComponentSpectralData> SpectralData = MediaSound.GetSpectralData();
	if (SpectralData.Num() > Frequencies.Num())
	{
		Host.DestroyActor();
		return 3;
	}

	MediaSound.SetEnableSpectralAnalysis(false);
	MediaSound.SetEnableEnvelopeFollowing(true);
	MediaSound.SetEnableEnvelopeFollowing(false);

	Host.DestroyActor();
	return 0;
}
/** @end */
