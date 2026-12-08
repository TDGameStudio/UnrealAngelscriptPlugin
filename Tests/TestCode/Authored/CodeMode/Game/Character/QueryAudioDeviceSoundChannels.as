/**
 * @version v1
 * @summary Inspect FAudioDevice active sound channels, virtualized voices, and sound concurrency group saturation via Clang auto-bind.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * query-audio-device-sound-channels
 */
/**
 * @begin query-audio-device-sound-channels
 * @summary Queries FAudioDevice active sound and concurrency internals to detect voice starvation, excessive virtualization, or saturated concurrency groups.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for FAudioDevice voice and concurrency audit.");
}

FAudioDeviceStatsSnapshot DeviceStats = AudioDebug::GetDeviceStats(World);
TArray<FSoundConcurrencyGroupSnapshot> Groups;
AudioDebug::GetConcurrencyGroups(World, Groups);

FJsonArray SaturatedGroups;
for (int32 Index = 0; Index < Groups.Num(); ++Index)
{
	FSoundConcurrencyGroupSnapshot Grp = Groups[Index];
	if (Grp.MaxCount > 0 && Grp.ActiveCount >= Grp.MaxCount)
	{
		FJsonObject Item;
		Item.SetStringField("groupName", FString::Format("{}", Grp.GroupName));
		Item.SetNumberField("activeCount", Grp.ActiveCount);
		Item.SetNumberField("maxCount", Grp.MaxCount);
		Item.SetNumberField("rejectedCount", Grp.RejectedCount);
		SaturatedGroups.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeSoundCount", DeviceStats.ActiveSoundCount);
Report.SetNumberField("virtualizedSoundCount", DeviceStats.VirtualizedSoundCount);
Report.SetNumberField("maxChannels", DeviceStats.MaxChannels);
Report.SetNumberField("concurrencyGroupCount", Groups.Num());
Report.SetNumberField("saturatedGroupCount", SaturatedGroups.Num());
Report.SetArrayField("saturatedGroups", SaturatedGroups);

UE_LOGFMT(LogAngelscript, Log, "Audio device audit: {}/{} active sounds, {} virtualized, {} saturated concurrency groups.", DeviceStats.ActiveSoundCount, DeviceStats.MaxChannels, DeviceStats.VirtualizedSoundCount, SaturatedGroups.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
