/**
 * @version v1
 * @summary Audits UMediaPlayer and UMediaPlaylist assets for empty playlists, unintended looping, and missing playback configuration.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MediaTakeRecorder
 *
 * check-media-player-asset-playlist-loop-config
 */
/**
 * @begin check-media-player-asset-playlist-loop-config
 * @summary Inspects project UMediaPlayer and UMediaPlaylist assets to flag empty playlists, disabled PlayOnOpen, or stray loop flags in linear cinematics.
 * @topic CodeMode
 */
TArray<FAssetData> PlayerAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/MediaAssets"), FName("MediaPlayer")), PlayerAssets);

TArray<FAssetData> PlaylistAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/MediaAssets"), FName("MediaPlaylist")), PlaylistAssets);

FJsonArray PlayerIssues;
int32 InspectedPlayers = 0;

for (int32 Index = 0; Index < PlayerAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", PlayerAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject Player = PlayerAssets[Index].GetAsset();
	if (Player == nullptr)
	{
		continue;
	}

	InspectedPlayers += 1;
	bool bLoop = MediaAudit::IsMediaPlayerLooping(Player);
	bool bPlayOnOpen = MediaAudit::IsMediaPlayerPlayOnOpen(Player);
	bool bIsCinematic = PackageStr.Contains("/Cinematics/");

	if ((bIsCinematic && bLoop) || !bPlayOnOpen)
	{
		FJsonObject Entry;
		Entry.SetStringField("playerPath", Player.GetPathName());
		Entry.SetBoolField("isCinematicFolder", bIsCinematic);
		Entry.SetBoolField("loopEnabled", bLoop);
		Entry.SetBoolField("playOnOpen", bPlayOnOpen);
		PlayerIssues.AddObject(Entry);
	}
}

FJsonArray EmptyPlaylists;
int32 InspectedPlaylists = 0;

for (int32 Index = 0; Index < PlaylistAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", PlaylistAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject Playlist = PlaylistAssets[Index].GetAsset();
	if (Playlist == nullptr)
	{
		continue;
	}

	InspectedPlaylists += 1;
	int32 ItemCount = MediaAudit::GetMediaPlaylistItemCount(Playlist);
	if (ItemCount <= 0)
	{
		EmptyPlaylists.AddString(Playlist.GetPathName());
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMediaPlayers", InspectedPlayers);
Report.SetNumberField("inspectedMediaPlaylists", InspectedPlaylists);
Report.SetNumberField("playerIssueCount", PlayerIssues.Num());
Report.SetNumberField("emptyPlaylistCount", EmptyPlaylists.Num());
Report.SetArrayField("playerIssues", PlayerIssues);
Report.SetArrayField("emptyPlaylists", EmptyPlaylists);

if (PlayerIssues.Num() > 0 || EmptyPlaylists.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Media player audit found {} player config issues and {} empty playlists.", PlayerIssues.Num(), EmptyPlaylists.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} UMediaPlayer and {} UMediaPlaylist assets.", InspectedPlayers, InspectedPlaylists);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
