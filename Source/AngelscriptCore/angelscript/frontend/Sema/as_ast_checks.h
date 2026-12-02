/*
   Maintained Unreal AngelScript fork — pluggable clang-tidy style AST static checks.
*/

#pragma once

#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Compile/as_compilation_session.h"

#include "Containers/Array.h"
#include "Templates/UniquePtr.h"

BEGIN_AS_NAMESPACE

class ANGELSCRIPTCORE_API asIASTCheck
{
public:
	virtual ~asIASTCheck() = default;
	virtual const TCHAR* GetName() const = 0;
	virtual void RunCheck(
		const asCCompilationSession& Session,
		asCDiagnosticFragment& Fragment) const = 0;
};

/**
 * Runs read-only static analysis checks (clang-tidy style) over a verified Typed AST,
 * reporting structured diagnostics with WarningGroups, RelatedRanges, and FixIts
 * through the shared asCDiagnosticsEngine without modifying the AST.
 */
class ANGELSCRIPTCORE_API asCASTCheckRunner
{
public:
	asCASTCheckRunner() = default;
	asCASTCheckRunner(const asCASTCheckRunner&) = delete;
	asCASTCheckRunner& operator=(const asCASTCheckRunner&) = delete;
	asCASTCheckRunner(asCASTCheckRunner&&) = default;
	asCASTCheckRunner& operator=(asCASTCheckRunner&&) = default;

	void AddCheck(TUniquePtr<asIASTCheck> Check);
	void AddDefaultAICodeChecks();
	bool Run(const asCCompilationSession& Session, asCDiagnosticsEngine& Diagnostics) const;
	int32 GetCheckCount() const { return Checks.Num(); }

private:
	TArray<TUniquePtr<asIASTCheck>> Checks;
};

END_AS_NAMESPACE
