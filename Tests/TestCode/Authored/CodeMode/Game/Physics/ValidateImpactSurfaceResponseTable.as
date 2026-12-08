/**
 * @version v1
 * @summary Audits active PhysicalMaterial surface types against runtime impact audio and decal response tables to catch silent bullet impacts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PhysicalSurface
 *
 * validate-impact-surface-response-table
 */
/**
 * @begin validate-impact-surface-response-table
 * @summary Cross-checks every loaded UPhysicalMaterial EPhysicalSurface enum value against configured impact VFX and SFX response mappings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for impact surface response table audit.");
}

TArray<FPhysicalSurfaceResponseCheck> Checks;
PhysicalSurfaceDebug::AuditLoadedSurfaceImpactResponses(World, Checks);

int32 MissingAudioCount = 0;
int32 MissingDecalCount = 0;
int32 MissingVfxCount = 0;
FJsonArray Gaps;

for (int32 Idx = 0; Idx < Checks.Num(); ++Idx)
{
	FPhysicalSurfaceResponseCheck Chk = Checks[Idx];
	if (!Chk.bHasImpactAudio)
	{
		MissingAudioCount++;
	}
	if (!Chk.bHasImpactDecal)
	{
		MissingDecalCount++;
	}
	if (!Chk.bHasImpactVfx)
	{
		MissingVfxCount++;
	}

	if (!Chk.bHasImpactAudio || !Chk.bHasImpactDecal || !Chk.bHasImpactVfx)
	{
		FJsonObject Item;
		Item.SetStringField("surfaceType", Chk.SurfaceTypeName);
		Item.SetStringField("physMaterialPath", Chk.PhysMaterialPath);
		Item.SetBoolField("hasAudio", Chk.bHasImpactAudio);
		Item.SetBoolField("hasDecal", Chk.bHasImpactDecal);
		Item.SetBoolField("hasVfx", Chk.bHasImpactVfx);
		Gaps.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("checkedSurfaces", Checks.Num());
Report.SetNumberField("missingAudioCount", MissingAudioCount);
Report.SetNumberField("missingDecalCount", MissingDecalCount);
Report.SetNumberField("missingVfxCount", MissingVfxCount);
Report.SetArrayField("responseGaps", Gaps);

if (Gaps.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} EPhysicalSurface entries missing impact audio ({}), decal ({}), or VFX ({}).", Gaps.Num(), MissingAudioCount, MissingDecalCount, MissingVfxCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified complete audio, decal, and VFX impact responses across {} physical surfaces.", Checks.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
