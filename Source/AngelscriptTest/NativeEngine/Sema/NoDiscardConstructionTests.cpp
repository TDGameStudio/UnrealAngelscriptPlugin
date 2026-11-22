#include "CQTest.h"
#include "NativeEngine/NativeEngineTestSupport.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace NoDiscardConstructionTests
{
using FSessionRun=AngelscriptNativeEngineTest::FFrontendSessionRun;
TEST_CLASS_WITH_FLAGS(NoDiscardConstruction,"Angelscript.UnitTest.NativeEngine.Sema",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    void Check(const TCHAR* Source,int32 Expected)
    {
        FSessionRun Run({{TEXT("NoDiscardConstruction.as"),Source}});
        ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));ASSERT_THAT(IsTrue(Run.Session->AnalyzeBodies(1)));
        AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Diagnostics;Run.Diagnostics.EmitTo(Diagnostics);
        ASSERT_THAT(AreEqual(Expected,Diagnostics.GetRecords().Num()));
        for(const auto& Record:Diagnostics.GetRecords())ASSERT_THAT(IsTrue(Record.Severity==AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning));
        ASSERT_THAT(IsTrue(Run.Session->VerifyAST()));
    }
public:
    TEST_METHOD(DiscardedScriptConstructorReportsOneWarning)
    {Check(TEXT("struct Token{Token(int Value) no_discard{}} void F(){Token(1);}"),1);}
    TEST_METHOD(ParenthesizedDiscardedConstructorReportsOnlyOneWarning)
    {Check(TEXT("struct Token{Token(int Value) no_discard{}} void F(){((Token(1)));}"),1);}
    TEST_METHOD(AssignedAndReturnedConstructorResultsStayWarningFree)
    {Check(TEXT("struct Token{Token(int Value) no_discard{}} Token Make(){return Token(2);} void F(){Token Used=Token(1);}"),0);}
    TEST_METHOD(ConstructorArgumentsConsumedByAnotherCallStayWarningFree)
    {Check(TEXT("struct Token{Token(int Value) no_discard{}} void Take(const Token&in Value){} void F(){Take(Token(1));}"),0);}
    TEST_METHOD(OrdinaryConstructorsPrimitiveCastsAndVoidCallsStayWarningFree)
    {Check(TEXT("struct Token{Token(int Value){}} void Take(int Value){} void F(){Token(1);int(2);Take(3);}"),0);}
    TEST_METHOD(OnlyTheSelectedNoDiscardConstructorOverloadWarns)
    {Check(TEXT("struct Token{Token(int Value) no_discard{} Token(bool Value){}} void F(){Token(1);Token(true);}"),1);}
};
}
#endif
