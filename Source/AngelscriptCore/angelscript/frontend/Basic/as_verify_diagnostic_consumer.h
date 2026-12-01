/*
   Maintained Unreal AngelScript fork — Clang-style inline diagnostic verifier consumer.
*/

#pragma once

#include "frontend/Basic/as_diagnostics.h"

#include "Containers/Array.h"
#include "Containers/UnrealString.h"

BEGIN_AS_NAMESPACE

struct ANGELSCRIPTCORE_API asSExpectedDiagnostic
{
	FString FileKey;
	asUINT Line = 0;
	asEDiagnosticSeverity Severity = asEDiagnosticSeverity::Error;
	asUINT ExpectedID = 0;
	FString MessageSubstring;
	bool bMatched = false;
};

/**
 * Clang -verify style consumer that parses inline expectations from source comments:
 *   // expected-error {{message substring}}
 *   // expected-error[AS4003] {{unresolved reference}}
 *   // expected-warning@+1 {{unused name}}
 *   // expected-note@-2 {{did you mean}}
 *   // expected-no-diagnostics
 */
class ANGELSCRIPTCORE_API asCVerifyDiagnosticConsumer final : public asIDiagnosticConsumer
{
public:
	void HandleDiagnosticResult(const asCDiagnosticResult& Result) override;

	bool Passed() const { return Mismatches.IsEmpty(); }
	TConstArrayView<FString> GetMismatches() const { return MakeArrayView(Mismatches); }
	TConstArrayView<asSExpectedDiagnostic> GetExpectations() const { return MakeArrayView(Expectations); }
	FString FormatReport() const;
	void Reset();

private:
	void ParseExpectations(const asCSourceManager& Sources);

	TArray<asSExpectedDiagnostic> Expectations;
	TArray<FString> Mismatches;
	bool bExpectNoDiagnostics = false;
};

END_AS_NAMESPACE
