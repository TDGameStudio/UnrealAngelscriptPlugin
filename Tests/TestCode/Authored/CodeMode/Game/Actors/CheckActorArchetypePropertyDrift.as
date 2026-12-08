/**
 * @version v1
 * @summary Audits placed level actors for excessive per-instance property overrides drifted away from their Blueprint archetype defaults.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-actor-archetype-property-drift
 */
/**
 * @begin check-actor-archetype-property-drift
 * @summary Calls Reflection::DiffAgainstArchetype on placed level actors to quantify property drift and flag brittle heavily overridden instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for archetype property drift audit.");
}

const int32 MaxRecommendedOverrides = 8;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedActors = 0;
int32 HeavilyDriftedCount = 0;
int32 MaxOverrideCount = 0;
FJsonArray DriftedActors;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || Cast<AWorldSettings>(Actor) != nullptr)
	{
		continue;
	}

	AuditedActors += 1;
	TArray<FString> DiffFields;
	Reflection::DiffAgainstArchetype(Actor, DiffFields);

	if (DiffFields.Num() > MaxOverrideCount)
	{
		MaxOverrideCount = DiffFields.Num();
	}

	if (DiffFields.Num() > MaxRecommendedOverrides)
	{
		HeavilyDriftedCount += 1;
		FJsonArray OverriddenNames;
		for (int32 FieldIdx = 0; FieldIdx < DiffFields.Num(); ++FieldIdx)
		{
			OverriddenNames.AddString(DiffFields[FieldIdx]);
		}

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
		Item.SetNumberField("overrideCount", DiffFields.Num());
		Item.SetArrayField("overriddenProperties", OverriddenNames);
		DriftedActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedActors", AuditedActors);
Report.SetNumberField("overrideThreshold", MaxRecommendedOverrides);
Report.SetNumberField("heavilyDriftedCount", HeavilyDriftedCount);
Report.SetNumberField("maxOverrideCount", MaxOverrideCount);
Report.SetArrayField("driftedActors", DriftedActors);

UE_LOGFMT(LogAngelscript, Log, "Archetype drift audit: {} of {} actors exceed {} property overrides.", HeavilyDriftedCount, AuditedActors, MaxRecommendedOverrides);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
