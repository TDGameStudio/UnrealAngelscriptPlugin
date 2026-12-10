/**
 * @summary FPlatformApplicationMisc host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, PlatformAndIO, GameTest
 */

/**
 * @begin clipboard-copy
 * @summary restores the snapshot via ClipboardCopy.
 * @topic Deferred
 */
bool ObserveClipboardCopyNominal(bool bAllowHostClipboardMutation)
{
	if (!bAllowHostClipboardMutation)
	{
		throw("TS_FPlatformApplicationMisc_NamespaceAndGlobalFunctions_01 setup: clipboard mutation requires FixtureIsolated host");
	}
	FString Snapshot;
	FPlatformApplicationMisc::ClipboardPaste(Snapshot);
	FPlatformApplicationMisc::ClipboardCopy("TestSource.Clipboard");
	FString Dest;
	FPlatformApplicationMisc::ClipboardPaste(Dest);
	bool bCopiedText = Dest == "TestSource.Clipboard";
	FPlatformApplicationMisc::ClipboardCopy("");
	FString EmptyDest = "Sentinel";
	FPlatformApplicationMisc::ClipboardPaste(EmptyDest);
	bool bEmptyCopyConsumed = EmptyDest != "Sentinel" && EmptyDest.Len() == 0;
	FPlatformApplicationMisc::ClipboardCopy(Snapshot);
	return bCopiedText && bEmptyCopyConsumed;
}
/** @end */

/**
 * @begin clipboard-paste
 * @summary restores the snapshot via ClipboardCopy.
 * @topic Deferred
 */
bool ObserveClipboardPasteNominal(bool bAllowHostClipboardMutation)
{
	if (!bAllowHostClipboardMutation)
	{
		throw("TS_FPlatformApplicationMisc_NamespaceAndGlobalFunctions_01 setup: clipboard mutation requires FixtureIsolated host");
	}
	FString Snapshot;
	FPlatformApplicationMisc::ClipboardPaste(Snapshot);
	FString Dest = "Sentinel";
	FString Before = Dest;
	FPlatformApplicationMisc::ClipboardCopy("TestSource.Clipboard.Paste");
	FPlatformApplicationMisc::ClipboardPaste(Dest);
	bool bWritebackReplacedSentinel = Dest != Before && Dest == "TestSource.Clipboard.Paste";
	FPlatformApplicationMisc::ClipboardCopy(Snapshot);
	return bWritebackReplacedSentinel;
}
/** @end */
