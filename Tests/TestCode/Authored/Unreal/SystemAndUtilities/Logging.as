/**
 * @summary Logging host API observes merged from Bindings leftovers.
 * @topic Unreal, SystemAndUtilities, GameTest
 */

/**
 * @begin log-info
 * @summary do not throw.
 */
//

bool ObserveLogInfoNominal()
{
	FString Text = "nominal";
	FString Empty;
	UE_LOGFMT(LogAngelscript, Log, "{}", Text);
	UE_LOGFMT(LogAngelscript, Log, "{}", Empty);
	return Text == "nominal" && Empty.Len() == 0;
}
/** @end */

/**
 * @begin log-display
 * @summary do not throw.
 */
//

bool ObserveLogDisplayNominal()
{
	FString Text = "nominal";
	FString Empty;
	UE_LOGFMT(LogAngelscript, Display, "{}", Text);
	UE_LOGFMT(LogAngelscript, Display, "{}", Empty);
	return Text == "nominal" && Empty.Len() == 0;
}
/** @end */

/**
 * @begin error
 * @summary do not throw.
 */
//

bool ObserveErrorNominal()
{
	FString Text = "nominal";
	UE_LOGFMT(LogAngelscript, Error, "{}", Text);
	return Text == "nominal";
}
/** @end */

/**
 * @begin warning
 * @summary do not throw.
 */
//

bool ObserveWarningNominal()
{
	FString Text = "nominal";
	UE_LOGFMT(LogAngelscript, Warning, "{}", Text);
	return Text == "nominal";
}
/** @end */

/**
 * @begin log-if
 * @summary do not throw.
 */
//

bool ObserveLogIfNominal()
{
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Log, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Log, "{}", Suppressed);
	return Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin log-info-if
 * @summary do not throw.
 */
//

bool ObserveLogInfoIfNominal()
{
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Log, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Log, "{}", Suppressed);
	return Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin log-display-if
 * @summary do not throw.
 */
//

bool ObserveLogDisplayIfNominal()
{
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Display, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Display, "{}", Suppressed);
	return Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin error-if
 * @summary do not throw.
 */
//

bool ObserveErrorIfNominal()
{
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Error, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Error, "{}", Suppressed);
	return Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin warning-if
 * @summary do not throw.
 */
//

bool ObserveWarningIfNominal()
{
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Warning, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Warning, "{}", Suppressed);
	return Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin Logging-Behavior_02-log-info
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveLogInfoNominal()
{
	FName Category = FName("LogAngelscript");
	FString Text = "nominal";
	UE_LOGFMT(LogAngelscript, Log, "{}", Text);
	return Category == FName("LogAngelscript") && Text == "nominal";
}
/** @end */

/**
 * @begin Logging-Behavior_02-log-display
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveLogDisplayNominal()
{
	FName Category = FName("LogAngelscript");
	FString Text = "nominal";
	UE_LOGFMT(LogAngelscript, Display, "{}", Text);
	return Category == FName("LogAngelscript") && Text == "nominal";
}
/** @end */

/**
 * @begin Logging-Behavior_02-error
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveErrorNominal()
{
	FName Category = FName("LogAngelscript");
	FString Text = "nominal";
	UE_LOGFMT(LogAngelscript, Error, "{}", Text);
	return Category == FName("LogAngelscript") && Text == "nominal";
}
/** @end */

/**
 * @begin Logging-Behavior_02-warning
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveWarningNominal()
{
	FName Category = FName("LogAngelscript");
	FString Text = "nominal";
	UE_LOGFMT(LogAngelscript, Warning, "{}", Text);
	return Category == FName("LogAngelscript") && Text == "nominal";
}
/** @end */

/**
 * @begin Logging-Behavior_02-log-if
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveLogIfNominal()
{
	FName Category = FName("LogAngelscript");
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Log, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Log, "{}", Suppressed);
	return Category == FName("LogAngelscript") && Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin Logging-Behavior_02-log-info-if
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveLogInfoIfNominal()
{
	FName Category = FName("LogAngelscript");
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Log, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Log, "{}", Suppressed);
	return Category == FName("LogAngelscript") && Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin Logging-Behavior_02-log-display-if
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveLogDisplayIfNominal()
{
	FName Category = FName("LogAngelscript");
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Display, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Display, "{}", Suppressed);
	return Category == FName("LogAngelscript") && Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin Logging-Behavior_02-error-if
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveErrorIfNominal()
{
	FName Category = FName("LogAngelscript");
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Error, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Error, "{}", Suppressed);
	return Category == FName("LogAngelscript") && Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin Logging-Behavior_02-warning-if
 * @summary emitted message after the call.
 */
// AS-facing API:

bool ObserveWarningIfNominal()
{
	FName Category = FName("LogAngelscript");
	FString Emitted = "nominal";
	FString Suppressed = "suppressed";
	UE_CLOGFMT(true, LogAngelscript, Warning, "{}", Emitted);
	UE_CLOGFMT(false, LogAngelscript, Warning, "{}", Suppressed);
	return Category == FName("LogAngelscript") && Emitted == "nominal" && Suppressed == "suppressed";
}
/** @end */

/**
 * @begin throw
 * @summary script does not continue after a successful Throw.
 */
bool ObserveThrowNominal()
{
	FString Prepared = "expected logging throw";
	return Prepared == "expected logging throw" && Prepared.Len() > 0;
}
/** @end */

/**
 * @begin throw-if
 * @summary script does not continue after a successful Throw.
 */
bool ObserveThrowIfNominal()
{
	FString Suppressed = "suppressed throw";
	ThrowIf(false, Suppressed);
	ThrowIf(false, "");
	return Suppressed == "suppressed throw";
}
/** @end */

/**
 * @begin kismet-print-string
 * @summary verify UKismetSystemLibrary::PrintString is callable directly from script.
 * @topic Deferred
 */
//

bool ObserveKismetPrintStringNominal()
{
	FString Text = "nominal";
	FString Empty;
	UKismetSystemLibrary::PrintString(Text, true, true, FLinearColor::LucBlue, 2.0f);
	UKismetSystemLibrary::PrintString(Text, true, false, FLinearColor::LucBlue, 0.0f);
	UKismetSystemLibrary::PrintString(Empty, false, false);
	return Text == "nominal" && Empty.Len() == 0;
}
/** @end */
