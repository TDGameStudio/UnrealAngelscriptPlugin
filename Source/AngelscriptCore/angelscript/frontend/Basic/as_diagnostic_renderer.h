/*
   Maintained Unreal AngelScript fork — diagnostic presentation adapters.
*/

#pragma once

#include "frontend/Basic/as_basic_types.h"

#include "Containers/ArrayView.h"
#include "Containers/UnrealString.h"

BEGIN_AS_NAMESPACE

struct asSDiagnosticRecord;

class asCDiagnosticResult;

struct ANGELSCRIPTCORE_API asSDiagnosticRenderOptions
{
	bool bShowLineNumbers = true;
	bool bShowDiagnosticCode = true;
	bool bShowWarningGroup = true;
	bool bShowRelatedRanges = true;
	bool bShowFixIts = true;
	bool bShowAdvice = true;
	int32 TabWidth = 4;
	int32 MaxLineColumns = 160;
};

class ANGELSCRIPTCORE_API asCDiagnosticRenderer
{
public:
	static FString Render(FStringView Format, const asSDiagnosticRecord& Record);
	static FString SerializeStable(TConstArrayView<asSDiagnosticRecord> Records);
	FString Format(const asCDiagnosticResult& Result, int32 GroupIndex) const;
	FString FormatClang(
		const asCDiagnosticResult& Result,
		int32 VisibleGroupIndex,
		const asSDiagnosticRenderOptions& Options = {}) const;
	FString FormatAllClang(
		const asCDiagnosticResult& Result,
		const asSDiagnosticRenderOptions& Options = {}) const;
	FString SerializeJson(const asCDiagnosticResult& Result) const;
};

END_AS_NAMESPACE
