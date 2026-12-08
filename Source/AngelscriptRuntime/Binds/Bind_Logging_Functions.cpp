#include "Bind_Logging.h"
#include "StaticJIT/NativeCalls/AngelscriptStaticJITNativeCallables.h"

#include "CoreGlobals.h"

#include "AngelscriptEngine.h"

void FAngelscriptLoggingBinds::Log(const FString& Text)
{
	UE_LOG(Angelscript, Log, TEXT("%s"), *Text);
}

void FAngelscriptLoggingBinds::LogInfo(const FString& Text)
{
	UE_LOG(Angelscript, Log, TEXT("[Information] %s"), *Text);
}

void FAngelscriptLoggingBinds::LogDisplay(const FString& Text)
{
	UE_LOG(Angelscript, Display, TEXT("[Display] %s"), *Text);
}

void FAngelscriptLoggingBinds::Error(const FString& Text)
{
	UE_LOG(Angelscript, Error, TEXT("%s"), *Text);
}

void FAngelscriptLoggingBinds::Warning(const FString& Text)
{
	UE_LOG(Angelscript, Warning, TEXT("%s"), *Text);
}

void FAngelscriptLoggingBinds::LogIf(const bool bCondition, const FString& Text)
{
	if (bCondition)
	{
		Log(Text);
	}
}

void FAngelscriptLoggingBinds::LogInfoIf(const bool bCondition, const FString& Text)
{
	if (bCondition)
	{
		LogInfo(Text);
	}
}

void FAngelscriptLoggingBinds::LogDisplayIf(const bool bCondition, const FString& Text)
{
	if (bCondition)
	{
		LogDisplay(Text);
	}
}

void FAngelscriptLoggingBinds::ErrorIf(const bool bCondition, const FString& Text)
{
	if (bCondition)
	{
		Error(Text);
	}
}

void FAngelscriptLoggingBinds::WarningIf(const bool bCondition, const FString& Text)
{
	if (bCondition)
	{
		Warning(Text);
	}
}

void FAngelscriptLoggingBinds::LogCategory(const FName& CategoryName, const FString& Text)
{
	FMsg::Logf(nullptr, 0, CategoryName, ELogVerbosity::Log, TEXT("%s"), *Text);
}

void FAngelscriptLoggingBinds::LogInfoCategory(const FName& CategoryName, const FString& Text)
{
	FMsg::Logf(nullptr, 0, CategoryName, ELogVerbosity::Log, TEXT("[Information] %s"), *Text);
}

void FAngelscriptLoggingBinds::LogDisplayCategory(const FName& CategoryName, const FString& Text)
{
	FMsg::Logf(nullptr, 0, CategoryName, ELogVerbosity::Display, TEXT("[Display] %s"), *Text);
}

void FAngelscriptLoggingBinds::ErrorCategory(const FName& CategoryName, const FString& Text)
{
	FMsg::Logf(nullptr, 0, CategoryName, ELogVerbosity::Error, TEXT("%s"), *Text);
}

void FAngelscriptLoggingBinds::WarningCategory(const FName& CategoryName, const FString& Text)
{
	FMsg::Logf(nullptr, 0, CategoryName, ELogVerbosity::Warning, TEXT("%s"), *Text);
}

void FAngelscriptLoggingBinds::LogCategoryIf(
	const bool bCondition,
	const FName& CategoryName,
	const FString& Text)
{
	if (bCondition)
	{
		LogCategory(CategoryName, Text);
	}
}

void FAngelscriptLoggingBinds::LogInfoCategoryIf(
	const bool bCondition,
	const FName& CategoryName,
	const FString& Text)
{
	if (bCondition)
	{
		LogInfoCategory(CategoryName, Text);
	}
}

void FAngelscriptLoggingBinds::LogDisplayCategoryIf(
	const bool bCondition,
	const FName& CategoryName,
	const FString& Text)
{
	if (bCondition)
	{
		LogDisplayCategory(CategoryName, Text);
	}
}

void FAngelscriptLoggingBinds::ErrorCategoryIf(
	const bool bCondition,
	const FName& CategoryName,
	const FString& Text)
{
	if (bCondition)
	{
		ErrorCategory(CategoryName, Text);
	}
}

void FAngelscriptLoggingBinds::WarningCategoryIf(
	const bool bCondition,
	const FName& CategoryName,
	const FString& Text)
{
	if (bCondition)
	{
		WarningCategory(CategoryName, Text);
	}
}

void FAngelscriptLoggingBinds::Throw(const FString& Text)
{
	FAngelscriptEngine::Throw(TCHAR_TO_ANSI(*Text));
}

void FAngelscriptLoggingBinds::ThrowIf(const bool bCondition, const FString& Text)
{
	if (bCondition)
	{
		Throw(Text);
	}
}

#if WITH_ANGELSCRIPT_UNITTESTS
int32 AngelscriptStaticJITNativeCallables::RuntimeThunkProbe(
	const FString& Text)
{
	GStaticJITRuntimeThunkProbeCountForTesting.fetch_add(
		1, std::memory_order_release);
	return Text.Len() * 3 + 5;
}

void AngelscriptStaticJITNativeCallables::ResetRuntimeThunkProbeCountForTesting()
{
	GStaticJITRuntimeThunkProbeCountForTesting.store(
		0, std::memory_order_release);
}

int32 AngelscriptStaticJITNativeCallables::GetRuntimeThunkProbeCountForTesting()
{
	return GStaticJITRuntimeThunkProbeCountForTesting.load(
		std::memory_order_acquire);
}
#endif
