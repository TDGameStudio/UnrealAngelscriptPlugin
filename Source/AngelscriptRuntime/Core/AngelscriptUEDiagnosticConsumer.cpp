#include "Core/AngelscriptUEDiagnosticConsumer.h"

#include "Core/AngelscriptEngine.h"

FAngelscriptUELogDiagnosticConsumer::FAngelscriptUELogDiagnosticConsumer(
	AS_NAMESPACE_QUALIFIER asSDiagnosticRenderOptions InRenderOptions)
	: RenderOptions(InRenderOptions)
{
}

void FAngelscriptUELogDiagnosticConsumer::Reset()
{
	ErrorCount = 0;
	WarningCount = 0;
	FormattedMessages.Reset();
}

void FAngelscriptUELogDiagnosticConsumer::HandleDiagnosticResult(
	const AS_NAMESPACE_QUALIFIER asCDiagnosticResult& Result)
{
	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	const TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticGroup> VisibleGroups = Result.GetVisibleGroups();
	for (int32 Index = 0; Index < VisibleGroups.Num(); ++Index)
	{
		const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group = VisibleGroups[Index];
		const FString Formatted = Renderer.FormatClang(Result, Index, RenderOptions);
		if (Formatted.IsEmpty())
		{
			continue;
		}
		FormattedMessages.Add(Formatted);

		switch (Group.Primary.Severity)
		{
		case AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error:
			++ErrorCount;
			UE_LOG(Angelscript, Error, TEXT("%s"), *Formatted);
			break;
		case AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning:
			++WarningCount;
			UE_LOG(Angelscript, Warning, TEXT("%s"), *Formatted);
			break;
		default:
			UE_LOG(Angelscript, Display, TEXT("%s"), *Formatted);
			break;
		}
	}
}
