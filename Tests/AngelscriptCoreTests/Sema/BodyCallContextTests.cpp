#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

namespace BodyCallContextTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;
	TEST_CASE("AngelscriptCore.Sema.BodiesCallContext.ImmediateAnonymousFunctionInDefaultsIsRejected", "[Sema][BodiesCallContext]")
{
		FSessionRun Run({{TEXT("ImmediateDefaults.as"),
			TEXT("void Edit() defaults; void F() defaults { function() { Edit(); }(); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCallContext.EscapingLambdaDoesNotKeepDefaultsPrivilege", "[Sema][BodiesCallContext]")
{
		FSessionRun Run({{TEXT("EscapingDefaults.as"),
			TEXT("DECLARE_DELEGATE(Work); void Edit() defaults; void F() defaults { Work Op = function() { Edit(); }; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCallContext.ConstructorImmediateLambdaRejectsUnsafeDuringConstruction", "[Sema][BodiesCallContext]")
{
		FSessionRun Run({{TEXT("CtorImmediateUnsafe.as"),
			TEXT("void Unsafe() unsafe_during_construction; class Item { Item() { function() { Unsafe(); }(); } }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCallContext.OrdinaryFunctionMayCallUnsafeDuringConstruction", "[Sema][BodiesCallContext]")
{
		FSessionRun Run({{TEXT("OrdinaryUnsafe.as"),
			TEXT("void Unsafe() unsafe_during_construction; void F() { Unsafe(); }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
	}

	TEST_CASE("AngelscriptCore.Sema.BodiesCallContext.NestedImmediateLambdasPreserveConstructionContext", "[Sema][BodiesCallContext]")
{
		FSessionRun Run({{TEXT("NestedImmediateUnsafe.as"),
			TEXT("void Unsafe() unsafe_during_construction; class Item { Item() { function() { function() { Unsafe(); }(); }(); } }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	}

}
