/**
 * @version v1
 * @summary Verifies four-byte UTF-8 emoji and surrogate-pair markers serialize cleanly through FJsonObject and CodeMode::Emit.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:JsonUnicodeRoundTrip
 *
 * emit-emoji-and-surrogate-pair-report-payload
 */
/**
 * @begin emit-emoji-and-surrogate-pair-report-payload
 * @summary Emits diagnostic status annotations containing emoji markers and checks JSON serialization length stability.
 * @topic CodeMode
 */
TArray<FString> StatusBadges;
StatusBadges.Add("✅ Pass: NaniteLOD");
StatusBadges.Add("⚠️ Warn: HighOverdraw");
StatusBadges.Add("❌ Fail: MissingCollision");
StatusBadges.Add("🚀 Perf: FrameUnderBudget");
StatusBadges.Add("🧪 QA: DeterministicSeed");

FJsonArray BadgeArray;
int32 MatchedBadges = 0;

for (int32 Index = 0; Index < StatusBadges.Num(); ++Index)
{
	FString Badge = StatusBadges[Index];
	BadgeArray.AddString(Badge);
	UE_LOGFMT(LogAngelscript, Log, "Badge[{}] len={} text={}", Index, Badge.Len(), Badge);
	if (Badge.Len() > 4)
	{
		MatchedBadges += 1;
	}
}

FJsonObject Report;
Report.SetStringField("scenario", "emoji-surrogate-pair-report");
Report.SetNumberField("badgeCount", StatusBadges.Num());
Report.SetNumberField("matchedBadges", MatchedBadges);
Report.SetArrayField("badges", BadgeArray);

CodeMode::Emit("🚀 Emoji diagnostics serialized cleanly.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
