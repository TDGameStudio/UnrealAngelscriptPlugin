#include "Bind_Logging.h"

#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
DEFINE_LOG_CATEGORY_STATIC(LogAngelscript, Log, All);

/**
 * Global logging and exception binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void Log(const FString& Text);                                                             | Writes a standard log message to the default AngelScript category.                                                   |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogInfo(const FString& Text);                                                         | Writes an informational log message to the default category.                                                         |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogDisplay(const FString& Text);                                                      | Writes a display-level log message to the default category.                                                          |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void Error(const FString& Text);                                                           | Writes an error log message to the default category.                                                                 |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void Warning(const FString& Text);                                                         | Writes a warning log message to the default category.                                                                |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogIf(bool Condition, const FString& Text);                                           | Writes a standard message only when Condition is true.                                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogInfoIf(bool Condition, const FString& Text);                                       | Writes an informational message only when Condition is true.                                                         |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogDisplayIf(bool Condition, const FString& Text);                                    | Writes a display-level message only when Condition is true.                                                          |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void ErrorIf(bool Condition, const FString& Text);                                         | Writes an error message only when Condition is true.                                                                 |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void WarningIf(bool Condition, const FString& Text);                                       | Writes a warning message only when Condition is true.                                                                |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void Log(const FName& CategoryName, const FString& Text);                                  | Writes a standard message to the named log category.                                                                 |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogInfo(const FName& CategoryName, const FString& Text);                              | Writes an informational message to the named log category.                                                           |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogDisplay(const FName& CategoryName, const FString& Text);                           | Writes a display-level message to the named log category.                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void Error(const FName& CategoryName, const FString& Text);                                | Writes an error message to the named log category.                                                                   |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void Warning(const FName& CategoryName, const FString& Text);                              | Writes a warning message to the named log category.                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogIf(bool Condition, const FName& CategoryName, const FString& Text);                | Writes a standard message to the named category only when Condition is true.                                         |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogInfoIf(bool Condition, const FName& CategoryName, const FString& Text);            | Writes an informational message to the named category only when Condition is true.                                   |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void LogDisplayIf(bool Condition, const FName& CategoryName, const FString& Text);         | Writes a display-level message to the named category only when Condition is true.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void ErrorIf(bool Condition, const FName& CategoryName, const FString& Text);              | Writes an error message to the named category only when Condition is true.                                           |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void WarningIf(bool Condition, const FName& CategoryName, const FString& Text);            | Writes a warning message to the named category only when Condition is true.                                          |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void Throw(const FString& Text);                                                           | Raises an AngelScript exception with Text.                                                                           |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void ThrowIf(bool Condition, const FString& Text);                                         | Raises an AngelScript exception with Text only when Condition is true.                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

static bool AngelscriptLogIsActive(const FName& Category, int32 Verbosity)
{
#if NO_LOGGING
	return false;
#else
	const ELogVerbosity::Type Verb = static_cast<ELogVerbosity::Type>(Verbosity);
	if (Verb <= ELogVerbosity::Error) return true;
	if (Category == LogTemp.GetCategoryName()) return !LogTemp.IsSuppressed(Verb);
	if (Category == LogAngelscript.GetCategoryName()) return !LogAngelscript.IsSuppressed(Verb);
	return Verb <= ELogVerbosity::Log;
#endif
}

AS_FORCE_LINK const FAngelscriptBind Bind_Logging(
	TEXT("Logging.Functions"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		Binds.BindGlobalFunctionForTarget(
			"bool __LogIsActive(const FName& Category, int32 Verbosity) no_discard",
			&AngelscriptLogIsActive);

		Binds.BindGlobalFunctionForTarget("void Log(const FString& Text)", &FAngelscriptLoggingBinds::Log);
		Binds.BindGlobalFunctionForTarget("void Warning(const FString& Text)", &FAngelscriptLoggingBinds::Warning);
		Binds.BindGlobalFunctionForTarget("void Error(const FString& Text)", &FAngelscriptLoggingBinds::Error);
		Binds.BindGlobalFunctionForTarget("void Throw(const FString& Text)", &FAngelscriptLoggingBinds::Throw);
		Binds.BindGlobalFunctionForTarget("void ThrowIf(bool Condition, const FString& Text)", &FAngelscriptLoggingBinds::ThrowIf);
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_Logging() { return 1; } }
