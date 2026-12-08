/**
 * @version v1
 * @summary Audit USaveGame schema version migration across legacy save fixtures to verify monotonic upgrades with zero dropped required fields.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-save-schema-migration-chain
 */
/**
 * @begin validate-save-schema-migration-chain
 * @summary Runs SaveGameDebug::MigrateSlotFixture over sequential historical schema versions and verifies each upgrades cleanly to the current target schema version.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for save game schema migration audit.");
}

int32 TargetSchemaVersion = SaveGameDebug::GetCurrentSchemaVersion();
TArray<FString> LegacySlots;
LegacySlots.Add("QA_LegacyFixture_V1");
LegacySlots.Add("QA_LegacyFixture_V2");
LegacySlots.Add("QA_LegacyFixture_V3");

FJsonArray Results;
int32 FailedMigrations = 0;

for (int32 Idx = 0; Idx < LegacySlots.Num(); ++Idx)
{
	FString SlotName = LegacySlots[Idx];
	int32 SourceVersion = 0;
	int32 FinalVersion = 0;
	int32 MissingFieldCount = 0;
	bool bMigrated = SaveGameDebug::MigrateSlotFixture(SlotName, 0, SourceVersion, FinalVersion, MissingFieldCount);

	bool bVersionValid = bMigrated && FinalVersion == TargetSchemaVersion && FinalVersion >= SourceVersion && MissingFieldCount == 0;
	if (!bVersionValid)
	{
		FailedMigrations += 1;
	}

	FJsonObject Item;
	Item.SetStringField("slotName", SlotName);
	Item.SetNumberField("sourceVersion", SourceVersion);
	Item.SetNumberField("finalVersion", FinalVersion);
	Item.SetNumberField("targetVersion", TargetSchemaVersion);
	Item.SetNumberField("missingFieldCount", MissingFieldCount);
	Item.SetBoolField("passed", bVersionValid);
	Results.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("targetSchemaVersion", TargetSchemaVersion);
Report.SetNumberField("fixturesTested", LegacySlots.Num());
Report.SetNumberField("failedMigrations", FailedMigrations);
Report.SetBoolField("passed", FailedMigrations == 0);
Report.SetArrayField("migrations", Results);

UE_LOGFMT(LogAngelscript, Log, "SaveGame schema migration audit tested {} legacy fixtures toward v{} ({} failures).", LegacySlots.Num(), TargetSchemaVersion, FailedMigrations);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
