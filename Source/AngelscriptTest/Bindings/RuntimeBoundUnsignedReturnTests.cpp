#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Misc/ScopeExit.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(BoundUnsignedReturn, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(TypedReaderAcceptsAuthoredDoubleAlias)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(TEXT("DoubleAliasReader")), TEXT("DoubleAliasReader.as"),
			TEXT("double Echo(double Value) { return Value; }"), Observation);
		ASSERT_THAT(IsTrue(bCompiled));
		if (!bCompiled) return;
		auto* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule("DoubleAliasReader");
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(*TestRunner, *Module, TEXT("double Echo(double)"));
		ASSERT_THAT(IsTrue(Invoke.IsValid()));
		Invoke.AddArg(1.25);
		ASSERT_THAT(IsTrue(Invoke.CallAndReturn<double>(-1.0) == 1.25));
	}

	TEST_METHOD(TypedReaderPreservesUnsignedBoundaries)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(TEXT("UnsignedTypedReader")), TEXT("UnsignedTypedReader.as"),
			TEXT("uint HighBit() { return uint(2147483648); } uint MaxBits() { return uint(-1); } uint Zero() { return uint(0); }"), Observation);
		ASSERT_THAT(IsTrue(bCompiled));
		if (!bCompiled) return;
		auto* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule("UnsignedTypedReader");
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		const TPair<const TCHAR*, uint32> Cases[] = {
			{TEXT("uint HighBit()"), uint32(0x80000000u)},
			{TEXT("uint MaxBits()"), uint32(0xFFFFFFFFu)},
			{TEXT("uint Zero()"), uint32(0)}
		};
		for (const auto& Case : Cases)
		{
			AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(*TestRunner, *Module, Case.Key);
			ASSERT_THAT(IsTrue(Invoke.IsValid()));
			ASSERT_THAT(AreEqual(Case.Value, Invoke.CallAndReturn<uint32>(123u)));
		}
	}

	TEST_METHOD(UnsignedSignatureAndNativeReturnRetainAllBits)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(TEXT("UnsignedReturnControl")), TEXT("UnsignedReturnControl.as"),
			TEXT("uint HighUnsigned() { return uint(-1); }"), Observation);
		ASSERT_THAT(IsTrue(bCompiled));
		if (!bCompiled) return;
		auto* SDK = Runtime.CompiledOwner->GetScriptEngine();
		auto* Module = SDK->GetModule("UnsignedReturnControl");
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		auto* Function = AngelscriptBoundValueTest::FindOriginalGlobal(*Module, TEXT("uint HighUnsigned()"));
		ASSERT_THAT(IsNotNull(Function));
		if (!Function) return;
		ASSERT_THAT(AreEqual(int32(asTYPEID_UINT32), Function->GetReturnTypeId()));
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
		ASSERT_THAT(IsNotNull(Owner));
		if (!Owner) return;
		FAngelscriptEngineScope Scope(*Owner);
		auto* Context = SDK->CreateContext();
		ASSERT_THAT(IsNotNull(Context));
		if (!Context) return;
		ON_SCOPE_EXIT { Context->Release(); };
		ASSERT_THAT(AreEqual(int32(asSUCCESS), Context->Prepare(Function)));
		ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED), Context->Execute()));
		ASSERT_THAT(AreEqual(uint32(0xFFFFFFFFu), uint32(Context->GetReturnDWord())));
	}
};
#endif
