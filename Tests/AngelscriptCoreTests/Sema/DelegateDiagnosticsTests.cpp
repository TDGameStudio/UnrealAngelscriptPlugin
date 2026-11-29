#include "TestHarness.h"

#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/Parser/as_parser.h"
#include "Containers/StringConv.h"

namespace DelegateDiagnosticsTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	TArray<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> GetDiagnostics(FSessionRun& Run)
	{
		AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		TArray<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> Records;
		Records.Append(Consumer.GetRecords().GetData(), Consumer.GetRecords().Num());
		return Records;
	}

	FString SourceText(const FSessionRun& Run, const AS_NAMESPACE_QUALIFIER asCSourceRange& Range)
	{
		TConstArrayView<uint8> Bytes;
		if (!Run.SourceManager.TryGetBytes(Range, Bytes)) return TEXT("<invalid-range>");
		FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString(Text.Length(), Text.Get());
	}

	bool HasDiagnostic(const TArray<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord>& Records, asUINT ID)
	{
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord& Record : Records)
		{
			if (Record.DiagnosticID == ID) return true;
		}
		return false;
	}
}

TEST_CASE("AngelscriptCore.Sema.DelegateDiagnostics.RejectDelegateKeyword", "[Sema][DelegateDiagnostics]")
{
	DelegateDiagnosticsTests::FSessionRun Run({{TEXT("Reject.as"), TEXT("delegate int FOnDone(); class Good {}")}});
	CHECK(Run.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Run.Session->ResolveDeclarations(1));
	REQUIRE((Run.Session->Lookup(TEXT("FOnDone")).Num()) == (0));
	REQUIRE((Run.Records(TEXT("Good")).Num()) == (1));
	const auto Diagnostics = DelegateDiagnosticsTests::GetDiagnostics(Run);
	CHECK(DelegateDiagnosticsTests::HasDiagnostic(Diagnostics,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDeclarationDiagnostic::RemovedDelegateEventKeyword)));
	for (const auto& Record : Diagnostics)
	{
		if (Record.DiagnosticID != static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDeclarationDiagnostic::RemovedDelegateEventKeyword)) continue;
		CHECK((DelegateDiagnosticsTests::SourceText(Run, Record.PrimaryRange)) == (FString(TEXT("delegate"))));
	}
}

TEST_CASE("AngelscriptCore.Sema.DelegateDiagnostics.RejectEventKeyword", "[Sema][DelegateDiagnostics]")
{
	DelegateDiagnosticsTests::FSessionRun Run({{TEXT("RejectEvent.as"), TEXT("event void FOnChanged();")}});
	CHECK(Run.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Run.Session->ResolveDeclarations(1));
	REQUIRE((Run.Session->Lookup(TEXT("FOnChanged")).Num()) == (0));
	const auto Diagnostics = DelegateDiagnosticsTests::GetDiagnostics(Run);
	CHECK(DelegateDiagnosticsTests::HasDiagnostic(Diagnostics,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDeclarationDiagnostic::RemovedDelegateEventKeyword)));
}

TEST_CASE("AngelscriptCore.Sema.DelegateDiagnostics.UnsupportedEventFamily", "[Sema][DelegateDiagnostics]")
{
	DelegateDiagnosticsTests::FSessionRun Run({{TEXT("EventFamily.as"), TEXT("DECLARE_EVENT(AOwner, FOwnerEvent); class Next {}")}});
	CHECK(Run.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Run.Session->ResolveDeclarations(1));
	REQUIRE((Run.Session->Lookup(TEXT("FOwnerEvent")).Num()) == (0));
	REQUIRE((Run.Records(TEXT("Next")).Num()) == (1));
	const auto Diagnostics = DelegateDiagnosticsTests::GetDiagnostics(Run);
	CHECK(DelegateDiagnosticsTests::HasDiagnostic(Diagnostics,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDeclarationDiagnostic::UnsupportedDelegateDeclarationForm)));
}

TEST_CASE("AngelscriptCore.Sema.DelegateDiagnostics.MulticastRetValRejected", "[Sema][DelegateDiagnostics]")
{
	DelegateDiagnosticsTests::FSessionRun Run({{TEXT("MulticastRetVal.as"), TEXT("DECLARE_MULTICAST_DELEGATE_RetVal(int, FBad);")}});
	CHECK(Run.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Run.Session->ResolveDeclarations(1));
	REQUIRE((Run.Session->Lookup(TEXT("FBad")).Num()) == (0));
	const auto Diagnostics = DelegateDiagnosticsTests::GetDiagnostics(Run);
	CHECK(DelegateDiagnosticsTests::HasDiagnostic(Diagnostics,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDeclarationDiagnostic::UnsupportedDelegateDeclarationForm)));
}
