/**
 * @version v1
 * @summary Audits live GAS UAttributeSet base and current values for NaN, infinity, negative vitals, or current-exceeds-max violations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GAS
 * @topic Cap:RuntimeDeepDebug
 *
 * check-gameplay-attribute-na-n-and-clamp-bounds
 */
/**
 * @begin check-gameplay-attribute-na-n-and-clamp-bounds
 * @summary Iterates spawned UAttributeSet instances across all ASC actors to validate finite numeric ranges and vital attribute clamping invariants.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GAS attribute bounds audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedAttributes = 0;
int32 NonFiniteCount = 0;
int32 ClampViolationCount = 0;
FJsonArray Violations;

for (int32 i = 0; i < Actors.Num(); ++i)
{
	AActor Actor = Actors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	UAbilitySystemComponent ASC = GASDebug::GetAbilitySystemComponent(Actor);
	if (ASC == nullptr)
	{
		continue;
	}

	TArray<FGASAttributeSnapshot> Attrs;
	GASDebug::GetAllAttributeValues(ASC, Attrs);

	TMap<FString, float32> MaxAttributeLookup;
	for (int32 a = 0; a < Attrs.Num(); ++a)
	{
		if (Attrs[a].AttributeName.StartsWith("Max"))
		{
			MaxAttributeLookup.Add(Attrs[a].AttributeName, Attrs[a].CurrentValue);
		}
	}

	for (int32 a = 0; a < Attrs.Num(); ++a)
	{
		FGASAttributeSnapshot Attr = Attrs[a];
		AuditedAttributes += 1;

		bool bNonFinite = (!FMath::IsFinite(Attr.CurrentValue) || !FMath::IsFinite(Attr.BaseValue));
		bool bNegativeVital = ((Attr.AttributeName == "Health" || Attr.AttributeName == "Stamina" || Attr.AttributeName == "Mana") && Attr.CurrentValue < -0.01f);

		FString PairedMaxName = "Max" + Attr.AttributeName;
		bool bExceedsMax = false;
		float32 PairedMaxVal = 0.0f;
		if (MaxAttributeLookup.Contains(PairedMaxName))
		{
			PairedMaxVal = MaxAttributeLookup[PairedMaxName];
			if (PairedMaxVal > 0.0f && Attr.CurrentValue > PairedMaxVal + 0.01f)
			{
				bExceedsMax = true;
			}
		}

		if (bNonFinite)
		{
			NonFiniteCount += 1;
		}
		if (bNegativeVital || bExceedsMax)
		{
			ClampViolationCount += 1;
		}

		if (bNonFinite || bNegativeVital || bExceedsMax)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("attributeSet", Attr.AttributeSetClassName);
			Entry.SetStringField("attribute", Attr.AttributeName);
			Entry.SetNumberField("baseValue", Attr.BaseValue);
			Entry.SetNumberField("currentValue", Attr.CurrentValue);
			Entry.SetNumberField("pairedMaxValue", PairedMaxVal);
			Entry.SetBoolField("nonFinite", bNonFinite);
			Entry.SetBoolField("negativeVital", bNegativeVital);
			Entry.SetBoolField("exceedsPairedMax", bExceedsMax);
			Violations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedAttributes", AuditedAttributes);
Report.SetNumberField("nonFiniteCount", NonFiniteCount);
Report.SetNumberField("clampViolationCount", ClampViolationCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GAS attribute audit found {} anomalies ({} non-finite, {} clamp violations).", Violations.Num(), NonFiniteCount, ClampViolationCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GAS attribute audit passed across {} live attributes.", AuditedAttributes);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
