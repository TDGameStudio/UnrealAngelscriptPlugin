#pragma once

#include "CoreMinimal.h"
#include "frontend/Basic/as_diagnostics.h"

/**
 * UE Output Log consumer for structured AngelScript diagnostics.
 * Renders each diagnostic group using Clang-style source snippets, carets (^~~~), notes, and FixIt hints.
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptUELogDiagnosticConsumer final
	: public AS_NAMESPACE_QUALIFIER asIDiagnosticConsumer
{
public:
	explicit FAngelscriptUELogDiagnosticConsumer(
		AS_NAMESPACE_QUALIFIER asSDiagnosticRenderOptions InRenderOptions = {});

	void HandleDiagnosticResult(const AS_NAMESPACE_QUALIFIER asCDiagnosticResult& Result) override;

	int32 GetErrorCount() const { return ErrorCount; }
	int32 GetWarningCount() const { return WarningCount; }
	const TArray<FString>& GetFormattedMessages() const { return FormattedMessages; }
	void Reset();

private:
	AS_NAMESPACE_QUALIFIER asSDiagnosticRenderOptions RenderOptions;
	int32 ErrorCount = 0;
	int32 WarningCount = 0;
	TArray<FString> FormattedMessages;
};
