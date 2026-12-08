/**
 * @version v1
 * @summary Validates deterministic FGuid construction, validity checks, string formatting, and equality deduplication.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DeterministicReporting
 *
 * generate-compare-deterministic-f-guids
 */
/**
 * @begin generate-compare-deterministic-f-guids
 * @summary Creates deterministic and default-invalid FGuid tokens, formats them as strings, and verifies set deduplication behavior.
 * @topic CodeMode
 */
FGuid InvalidGuid;
FGuid CorrelationAlpha = FGuid(0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00);
FGuid CorrelationAlphaCopy = FGuid(0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00);
FGuid CorrelationBeta = FGuid(0x01020304, 0x05060708, 0x090A0B0C, 0x0D0E0F10);

bool bAlphaMatchesCopy = (CorrelationAlpha == CorrelationAlphaCopy);
bool bAlphaDiffersBeta = (CorrelationAlpha != CorrelationBeta);

TSet<FString> UniqueGuidStrings;
UniqueGuidStrings.Add(CorrelationAlpha.ToString());
UniqueGuidStrings.Add(CorrelationAlphaCopy.ToString());
UniqueGuidStrings.Add(CorrelationBeta.ToString());

FJsonObject Report;
Report.SetBoolField("defaultGuidIsValid", InvalidGuid.IsValid());
Report.SetBoolField("alphaIsValid", CorrelationAlpha.IsValid());
Report.SetBoolField("alphaEqualsCopy", bAlphaMatchesCopy);
Report.SetBoolField("alphaDiffersBeta", bAlphaDiffersBeta);
Report.SetStringField("alphaToken", CorrelationAlpha.ToString());
Report.SetStringField("betaToken", CorrelationBeta.ToString());
Report.SetNumberField("uniqueTokenCount", UniqueGuidStrings.Num());

UE_LOGFMT(LogAngelscript, Log, "FGuid validation complete: uniqueTokens={}, alpha={}", UniqueGuidStrings.Num(), CorrelationAlpha.ToString());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
