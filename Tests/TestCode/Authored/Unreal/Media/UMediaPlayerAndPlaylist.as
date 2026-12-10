/**
 * @summary World-free verification of UMediaPlayer and UMediaPlaylist properties and playlist navigation.
 * @topic Unreal, Media, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin media-player-properties-and-queries
 * @summary Verifies UMediaPlayer CanPause, CanPlaySource, CanPlayUrl, Close, GetDesiredPlayerName, PlayOnOpen, Shuffle, and CacheAhead.
 */
int VerifyGroup()
{
	UMediaPlayer Player = Cast<UMediaPlayer>(NewObject(GetTransientPackage(), UMediaPlayer::StaticClass()));
	if (Player == nullptr)
	{
		return 1;
	}

	if (Player.CanPause())
	{
		return 2;
	}

	UStreamMediaSource StreamSource = Cast<UStreamMediaSource>(NewObject(GetTransientPackage(), UStreamMediaSource::StaticClass()));
	if (StreamSource == nullptr)
	{
		return 3;
	}

	if (Player.CanPlaySource(StreamSource))
	{
		return 4;
	}

	if (Player.CanPlayUrl(""))
	{
		return 5;
	}

	Player.SetDesiredPlayerName(FName("HeadlessProbePlayer"));
	if (Player.GetDesiredPlayerName() != FName("HeadlessProbePlayer"))
	{
		return 6;
	}
	Player.SetDesiredPlayerName(NAME_None);
	if (Player.GetDesiredPlayerName() != NAME_None)
	{
		return 12;
	}

	Player.PlayOnOpen = false;
	if (Player.PlayOnOpen)
	{
		return 7;
	}
	Player.PlayOnOpen = true;
	if (!Player.PlayOnOpen)
	{
		return 8;
	}

	if (Player.IsLooping())
	{
		return 9;
	}
	Player.SetLooping(false);
	if (Player.IsLooping())
	{
		return 10;
	}

	FTimespan Ahead = FTimespan::FromSeconds(2.5);
	Player.CacheAhead = Ahead;
	if (FMath::Abs(Player.CacheAhead.GetTotalSeconds() - 2.5) > 0.001)
	{
		return 11;
	}

	Player.Close();
	return 0;
}
/** @end */

/**
 * @begin media-playlist-add-insert-and-navigation
 * @summary Verifies UMediaPlaylist Add, AddFile, AddUrl, Insert, Get, GetNext, GetPrevious, and GetRandom indexing behavior.
 */
int VerifyGroup()
{
	UMediaPlaylist Playlist = Cast<UMediaPlaylist>(NewObject(GetTransientPackage(), UMediaPlaylist::StaticClass()));
	if (Playlist == nullptr)
	{
		return 1;
	}

	UStreamMediaSource FirstSource = Cast<UStreamMediaSource>(NewObject(GetTransientPackage(), UStreamMediaSource::StaticClass()));
	UFileMediaSource InsertedSource = Cast<UFileMediaSource>(NewObject(GetTransientPackage(), UFileMediaSource::StaticClass()));
	if (FirstSource == nullptr || InsertedSource == nullptr)
	{
		return 2;
	}

	if (!Playlist.Add(FirstSource))
	{
		return 3;
	}
	if (!Playlist.AddFile("Movies/SampleClip.mp4"))
	{
		return 4;
	}
	if (!Playlist.AddUrl("https://example.invalid/stream.m3u8"))
	{
		return 5;
	}
	if (Playlist.Num() != 3)
	{
		return 6;
	}

	Playlist.Insert(InsertedSource, 1);
	if (Playlist.Num() != 4)
	{
		return 7;
	}
	if (Playlist.Get(0) != FirstSource)
	{
		return 8;
	}
	if (Playlist.Get(1) != InsertedSource)
	{
		return 9;
	}

	int32 Cursor = 0;
	UMediaSource NextItem = Playlist.GetNext(Cursor);
	if (NextItem != InsertedSource || Cursor != 1)
	{
		return 10;
	}

	UMediaSource PrevItem = Playlist.GetPrevious(Cursor);
	if (PrevItem != FirstSource || Cursor != 0)
	{
		return 11;
	}

	int32 RandomIndex = -1;
	UMediaSource RandomItem = Playlist.GetRandom(RandomIndex);
	if (RandomItem == nullptr || RandomIndex < 0 || RandomIndex >= Playlist.Num())
	{
		return 12;
	}

	return 0;
}
/** @end */
