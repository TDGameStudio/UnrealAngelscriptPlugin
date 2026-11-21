#include "CQTest.h"
#include "Containers/StringConv.h"
#include "NativeEngine/NativeEngineTestSupport.h"
#include "frontend/Parser/as_parser.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

TEST_CLASS_WITH_FLAGS(ParserContracts, "Angelscript.UnitTest.NativeEngine.Parser",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	TEST_METHOD(GlobalDirectInitializerRemainsDeferredAndKeepsFunctionDeclarations)
	{
		FSessionRun Run({{TEXT("DirectInitializer.as"), TEXT(
			"class Pair {}; const Pair Value(6, Nested(7, 8)); "
			"int Declared(int Argument); int Empty(); int Defined() { return 7; }")}});
		const bool bCollected = Run.Session->CloseDeclarationBarrier();
		ASSERT_THAT(IsTrue(bCollected));
		if (!bCollected) return;
		const auto Values = Run.Session->GetTranslationUnit()->Lookup(TEXT("Value"));
		ASSERT_THAT(AreEqual(1, Values.Num()));
		if (Values.Num() != 1) return;
		const auto* Value = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCVarDecl>(Values[0]);
		ASSERT_THAT(IsNotNull(Value));
		if (!Value) return;
		ASSERT_THAT(IsTrue(Value->GetTypeSyntax().bConst));
		ASSERT_THAT(IsTrue(Value->HasDeferredInitializer()));
		ASSERT_THAT(IsNull(Value->GetInitializer()));
		TConstArrayView<uint8> Bytes;
		ASSERT_THAT(IsTrue(Run.SourceManager.TryGetBytes(Value->GetDeferredInitializerRange(), Bytes)));
		const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		ASSERT_THAT(AreEqual(FString(TEXT("(6, Nested(7, 8))")), FString(Text.Length(), Text.Get())));
		for (const TCHAR* Name : {TEXT("Declared"), TEXT("Empty"), TEXT("Defined")})
		{
			const auto Found = Run.Session->GetTranslationUnit()->Lookup(Name);
			ASSERT_THAT(AreEqual(1, Found.Num()));
			if (Found.Num() != 1) return;
			ASSERT_THAT(IsNotNull(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(Found[0])));
		}
	}

	TEST_METHOD(GlobalDirectInitializerMaterializesVerifiedConstructor)
	{
		FSessionRun Run({{TEXT("DirectConstructor.as"), TEXT(
			"class Pair { int Value; Pair(int Input) { Value = Input; } }; "
			"const Pair Global(42); int Read() { return Global.Value; }")}});
		const bool bResolved = Run.ResolveDeclarations();
		ASSERT_THAT(IsTrue(bResolved));
		if (!bResolved) return;
		ASSERT_THAT(IsTrue(Run.Session->AnalyzeBodies(1)));
		ASSERT_THAT(IsTrue(Run.Session->VerifyAST()));
		const auto Globals = Run.Session->GetTranslationUnit()->Lookup(TEXT("Global"));
		ASSERT_THAT(AreEqual(1, Globals.Num()));
		if (Globals.Num() != 1) return;
		const auto* Global = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCVarDecl>(Globals[0]);
		ASSERT_THAT(IsNotNull(Global));
		if (!Global) return;
		ASSERT_THAT(IsTrue(Global->HasDirectInitializer()));
		ASSERT_THAT(IsNotNull(Global->GetInitializer()));
	}

	TEST_METHOD(MalformedTypedFunctionPrototypesStillRecoverAtDeclarationCollection)
	{
		for (const TCHAR* Source : {
			TEXT("int Bad(int First = 1, int Second); class Later {};"),
			TEXT("int Bad(int Value,); class Later {};"),
			TEXT("int Bad(int Value = ); class Later {};")})
		{
			FSessionRun Run({{TEXT("MalformedPrototype.as"), Source}});
			ASSERT_THAT(IsTrue(Run.Session->CloseDeclarationBarrier()));
			ASSERT_THAT(IsTrue(Run.Session->GetFragments()[0].HasErrors()));
			ASSERT_THAT(IsFalse(Run.Session->ResolveDeclarations(1)));
			ASSERT_THAT(IsTrue(Run.Session->GetTranslationUnit()->Lookup(TEXT("Bad")).IsEmpty()));
			ASSERT_THAT(AreEqual(1, Run.Session->GetTranslationUnit()->Lookup(TEXT("Later")).Num()));
		}
	}

	TEST_METHOD(ValidDeclarationCollectsFunctionG)
	{
		const FString Source = TEXT("int G(){ return 7; }");
		FSessionRun Run({{TEXT("Contracts.as"), Source}});
		asCParser Parser(Run.Session->GetSema());
		(void)Parser;
		ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
		auto* G = Run.Function(TEXT("G"));
		ASSERT_THAT(IsNotNull(G));
		ASSERT_THAT(IsTrue(Run.Session->AnalyzeBodies(1)));
		ASSERT_THAT(IsNotNull(G->GetBody()));
		asCCollectingDiagnosticConsumer Consumer;
		Run.Diagnostics.EmitTo(Consumer);
		for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
		{
			ASSERT_THAT(IsTrue(Record.Severity != AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error));
		}
	}
};

#endif
