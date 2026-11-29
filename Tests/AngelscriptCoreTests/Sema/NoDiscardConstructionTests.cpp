#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
namespace NoDiscardConstructionTests
{
using FSessionRun=AngelscriptNativeEngineTest::FFrontendSessionRun;
namespace
{
    void Check(const TCHAR* Source,int32 Expected)
    {
        FSessionRun Run({{TEXT("NoDiscardConstruction.as"),Source}});
        CHECK(Run.ResolveDeclarations());CHECK(Run.Session->AnalyzeBodies(1));
        AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Diagnostics;Run.Diagnostics.EmitTo(Diagnostics);
        REQUIRE((Diagnostics.GetRecords().Num()) == (Expected));
        for(const auto& Record:Diagnostics.GetRecords())CHECK(Record.Severity==AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning);
        CHECK(Run.Session->VerifyAST());
    }
}

TEST_CASE("AngelscriptCore.Sema.NoDiscardConstruction.DiscardedScriptConstructorReportsOneWarning", "[Sema][NoDiscardConstruction]")
{Check(TEXT("struct Token{Token(int Value) no_discard{}} void F(){Token(1);}"),1);}

TEST_CASE("AngelscriptCore.Sema.NoDiscardConstruction.ParenthesizedDiscardedConstructorReportsOnlyOneWarning", "[Sema][NoDiscardConstruction]")
{Check(TEXT("struct Token{Token(int Value) no_discard{}} void F(){((Token(1)));}"),1);}

TEST_CASE("AngelscriptCore.Sema.NoDiscardConstruction.AssignedAndReturnedConstructorResultsStayWarningFree", "[Sema][NoDiscardConstruction]")
{Check(TEXT("struct Token{Token(int Value) no_discard{}} Token Make(){return Token(2);} void F(){Token Used=Token(1);}"),0);}

TEST_CASE("AngelscriptCore.Sema.NoDiscardConstruction.ConstructorArgumentsConsumedByAnotherCallStayWarningFree", "[Sema][NoDiscardConstruction]")
{Check(TEXT("struct Token{Token(int Value) no_discard{}} void Take(const Token&in Value){} void F(){Take(Token(1));}"),0);}

TEST_CASE("AngelscriptCore.Sema.NoDiscardConstruction.OrdinaryConstructorsPrimitiveCastsAndVoidCallsStayWarningFree", "[Sema][NoDiscardConstruction]")
{Check(TEXT("struct Token{Token(int Value){}} void Take(int Value){} void F(){Token(1);int(2);Take(3);}"),0);}

TEST_CASE("AngelscriptCore.Sema.NoDiscardConstruction.OnlyTheSelectedNoDiscardConstructorOverloadWarns", "[Sema][NoDiscardConstruction]")
{Check(TEXT("struct Token{Token(int Value) no_discard{} Token(bool Value){}} void F(){Token(1);Token(true);}"),1);}

}
