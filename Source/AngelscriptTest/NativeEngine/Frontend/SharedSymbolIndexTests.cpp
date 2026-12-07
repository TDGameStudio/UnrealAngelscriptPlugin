#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Async/ParallelFor.h"
#include "Misc/AutomationTest.h"
#include "as_builder.h"
#include "as_definitions.h"
#include "frontend/Compile/as_shared_symbol_index.h"

namespace AngelscriptSharedSymbolIndexTests_Private
{
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> MakeSingleSource(const FString& Name, const FString& Code)
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		const FTCHARToUTF8 Utf8(*Code);
		Sources.Add(MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(Name, FUtf8String(Utf8.Get(), Utf8.Length())));
		return Sources;
	}

	bool BuildFrozenModule(
		const FString& ModuleName,
		const FString& Code,
		const TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>& TypeContext,
		const TArray<AS_NAMESPACE_QUALIFIER asCDefinitions*>& Dependencies,
		TUniquePtr<AS_NAMESPACE_QUALIFIER asCBuilder>& OutBuilder,
		FString& OutError)
	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = TEXT("shared-symbol-index-test:") + ModuleName;
		Options.TypeContext = TypeContext;
		Options.Dependencies = Dependencies;
		Options.WorkerCount = 1;
		OutBuilder = MakeUnique<AS_NAMESPACE_QUALIFIER asCBuilder>(MakeSingleSource(ModuleName + TEXT(".as"), Code), Options);
		if (!OutBuilder->RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen))
		{
			for (uint8 Stage = 0; Stage < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Stage)
			{
				if (const auto* Res = OutBuilder->GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage)); Res && !Res->Succeeded)
				{
					OutError = FString::Printf(TEXT("Stage %d: %s"), int32(Stage), *Res->Error);
					break;
				}
			}
			return false;
		}
		return OutBuilder->GetDefinitions() != nullptr && OutBuilder->GetDefinitions()->IsFrozen();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptSharedSymbolIndexParityTest,
	"Angelscript.UnitTest.NativeEngine.Frontend.SharedSymbolIndex.ParityWithLegacyDependencies",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptSharedSymbolIndexParityTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptSharedSymbolIndexTests_Private;
	auto TypeContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();

	TArray<TUniquePtr<AS_NAMESPACE_QUALIFIER asCBuilder>> ProviderBuilders;
	TArray<AS_NAMESPACE_QUALIFIER asCDefinitions*> ProviderSets;
	AS_NAMESPACE_QUALIFIER asCSharedSymbolIndex SharedIndex(TypeContext);

	for (int32 i = 0; i < 16; ++i)
	{
		const FString Code = FString::Printf(
			TEXT("enum ESharedKind_%02d { Zero = 0, One = %d }\n"
			     "struct FSharedBase_%02d { int X = %d; }\n"
			     "class CSharedObj_%02d { int Val = %d; int GetVal() const { return Val; } int Add(int A) const { return Val + A; } int Add(int A, int B) const { return Val + A + B; } }\n"
			     "const int GSharedConst_%02d = %d;\n"
			     "int SharedFreeFn_%02d(int A) { return A + %d; }\n"
			     "int SharedFreeFn_%02d(int A, int B) { return A + B + %d; }\n"),
			i, i + 1, i, i * 2, i, i * 3, i, i + 10, i, i + 1, i, i + 2);

		TUniquePtr<AS_NAMESPACE_QUALIFIER asCBuilder> Builder;
		FString Err;
		if (!TestTrue(FString::Printf(TEXT("Build provider %d (%s)"), i, *Err),
			BuildFrozenModule(FString::Printf(TEXT("Prov_%02d"), i), Code, TypeContext, {}, Builder, Err)))
		{
			return false;
		}
		AS_NAMESPACE_QUALIFIER asCDefinitions* Defs = Builder->GetDefinitions();
		TestTrue(TEXT("Append provider to shared index"), SharedIndex.AppendDefinitions(Defs));
		ProviderSets.Add(Defs);
		ProviderBuilders.Add(MoveTemp(Builder));
	}

	TestEqual(TEXT("Indexed script set count matches 16"), SharedIndex.GetIndexedScriptSetCount(), 16);
	TestEqual(TEXT("Each set indexed exactly once"), SharedIndex.GetAppendedSetOperationsForTesting(), 16);

	const FString ConsumerCode = TEXT(
		"class CDerivedConsumer : CSharedObj_03\n"
		"{\n"
		"\tFSharedBase_05 Field;\n"
		"\tint Eval() const\n"
		"\t{\n"
		"\t\tESharedKind_07 K = ESharedKind_07::One;\n"
		"\t\treturn GetVal() + Add(1) + Add(2, 3) + Field.X + int(K) + GSharedConst_09 + SharedFreeFn_11(4) + SharedFreeFn_11(5, 6);\n"
		"\t}\n"
		"}\n");

	// 1. Legacy Options.Dependencies path
	AS_NAMESPACE_QUALIFIER asSBuilderOptions LegacyOpts;
	LegacyOpts.StableScope = TEXT("shared-symbol-index-test:Consumer");
	LegacyOpts.TypeContext = TypeContext;
	LegacyOpts.Dependencies = ProviderSets;
	AS_NAMESPACE_QUALIFIER asCBuilder LegacyBuilder(MakeSingleSource(TEXT("Consumer.as"), ConsumerCode), LegacyOpts);
	if (!TestTrue(TEXT("Legacy Options.Dependencies compile succeeds"), LegacyBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)))
	{
		return false;
	}

	// 2. SharedSymbolIndex path
	AS_NAMESPACE_QUALIFIER asSBuilderOptions SharedOpts;
	SharedOpts.StableScope = TEXT("shared-symbol-index-test:Consumer");
	SharedOpts.TypeContext = TypeContext;
	SharedOpts.SharedSymbolIndex = SharedIndex.FreezeSnapshot();
	AS_NAMESPACE_QUALIFIER asCBuilder SharedBuilder(MakeSingleSource(TEXT("Consumer.as"), ConsumerCode), SharedOpts);
	if (!TestTrue(TEXT("SharedSymbolIndex compile succeeds"), SharedBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)))
	{
		return false;
	}

	const auto* LegacyAst = LegacyBuilder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified);
	const auto* SharedAst = SharedBuilder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified);
	const auto* LegacyDef = LegacyBuilder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsBuilt);
	const auto* SharedDef = SharedBuilder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsBuilt);
	if (!TestNotNull(TEXT("Legacy ASTVerified"), LegacyAst) || !TestNotNull(TEXT("Shared ASTVerified"), SharedAst)
		|| !TestNotNull(TEXT("Legacy DefinitionsBuilt"), LegacyDef) || !TestNotNull(TEXT("Shared DefinitionsBuilt"), SharedDef))
	{
		return false;
	}

	TestEqual(TEXT("AST projection matches byte-for-byte"), SharedAst->Text, LegacyAst->Text);
	TestEqual(TEXT("Definition dump matches byte-for-byte"), SharedDef->Text, LegacyDef->Text);

	// Legacy attaches all 16 provider sets; shared index prunes to only the 5 referenced sets (03, 05, 07, 09, 11).
	TestEqual(TEXT("Legacy attaches all 16 dependencies"), LegacyBuilder.GetDefinitions()->GetDependencies().Num(), 16);
	TestEqual(TEXT("Shared index prunes to only 5 referenced dependencies"), SharedBuilder.GetDefinitions()->GetDependencies().Num(), 5);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptSharedSymbolIndexLazyMaterializationTest,
	"Angelscript.UnitTest.NativeEngine.Frontend.SharedSymbolIndex.LazyMaterializationAndPruning",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptSharedSymbolIndexLazyMaterializationTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptSharedSymbolIndexTests_Private;
	auto TypeContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();

	TArray<TUniquePtr<AS_NAMESPACE_QUALIFIER asCBuilder>> ProviderBuilders;
	AS_NAMESPACE_QUALIFIER asCSharedSymbolIndex SharedIndex(TypeContext);

	constexpr int32 ProviderCount = 50;
	for (int32 i = 0; i < ProviderCount; ++i)
	{
		const FString Code = FString::Printf(
			TEXT("struct FLazyType_%03d { int Value = %d; }\n"
			     "int LazyFn_%03d(int X) { return X + %d; }\n"),
			i, i, i, i);
		TUniquePtr<AS_NAMESPACE_QUALIFIER asCBuilder> Builder;
		FString Err;
		if (!TestTrue(FString::Printf(TEXT("Build lazy provider %d (%s)"), i, *Err),
			BuildFrozenModule(FString::Printf(TEXT("LazyProv_%03d"), i), Code, TypeContext, {}, Builder, Err)))
		{
			return false;
		}
		TestTrue(TEXT("Append lazy provider"), SharedIndex.AppendDefinitions(Builder->GetDefinitions()));
		ProviderBuilders.Add(MoveTemp(Builder));
	}

	AS_NAMESPACE_QUALIFIER asSBuilderOptions Opts;
	Opts.StableScope = TEXT("shared-symbol-index-test:LazyConsumer");
	Opts.TypeContext = TypeContext;
	Opts.SharedSymbolIndex = SharedIndex.FreezeSnapshot();
	const FString ConsumerCode = TEXT(
		"int UseTwo()\n"
		"{\n"
		"\tFLazyType_007 A;\n"
		"\treturn A.Value + LazyFn_042(10);\n"
		"}\n");
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(MakeSingleSource(TEXT("LazyConsumer.as"), ConsumerCode), Opts);
	if (!TestTrue(TEXT("Lazy consumer compiles cleanly"), Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::DefinitionsFrozen)))
	{
		return false;
	}

	const AS_NAMESPACE_QUALIFIER asCCompilationSession* Session = Builder.GetCompilationSession();
	if (!TestNotNull(TEXT("CompilationSession available"), Session)) return false;

	TestEqual(TEXT("Only 1 external type materialized out of 50"), Session->GetMaterializedExternalTypeCount(), 1);
	TestEqual(TEXT("Only 2 external modules referenced out of 50"), Session->GetReferencedExternalDefinitionCount(), 2);
	TestEqual(TEXT("Frozen consumer has only 2 dependencies"), Builder.GetDefinitions()->GetDependencies().Num(), 2);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptSharedSymbolIndexConflictAndRebuildTest,
	"Angelscript.UnitTest.NativeEngine.Frontend.SharedSymbolIndex.DuplicateRejectionRebuildAndConcurrentReads",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptSharedSymbolIndexConflictAndRebuildTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptSharedSymbolIndexTests_Private;
	auto TypeContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();

	TUniquePtr<AS_NAMESPACE_QUALIFIER asCBuilder> B1, B2, BDup, BReplacement;
	FString Err;
	if (!TestTrue(TEXT("Build ModA"), BuildFrozenModule(TEXT("ModA"), TEXT("struct FModA { int V = 1; } int FnA() { return 1; }"), TypeContext, {}, B1, Err))) return false;
	if (!TestTrue(TEXT("Build ModB"), BuildFrozenModule(TEXT("ModB"), TEXT("struct FModB { int V = 2; } int FnB() { return 2; }"), TypeContext, {}, B2, Err))) return false;
	if (!TestTrue(TEXT("Build ModDup"), BuildFrozenModule(TEXT("ModDup"), TEXT("struct FModA { int V = 99; }"), TypeContext, {}, BDup, Err))) return false;
	if (!TestTrue(TEXT("Build ModB2"), BuildFrozenModule(TEXT("ModB2"), TEXT("struct FModB { int V = 22; } int FnB() { return 22; }"), TypeContext, {}, BReplacement, Err))) return false;

	AS_NAMESPACE_QUALIFIER asCSharedSymbolIndex Index(TypeContext);
	TestTrue(TEXT("Append ModA"), Index.AppendDefinitions(B1->GetDefinitions()));
	TestTrue(TEXT("Append ModB"), Index.AppendDefinitions(B2->GetDefinitions()));

	// Duplicate top-level type must be rejected without corrupting index
	TestFalse(TEXT("Duplicate type FModA rejected"), Index.AppendDefinitions(BDup->GetDefinitions()));
	TestEqual(TEXT("Index still has 2 sets after conflict"), Index.GetIndexedScriptSetCount(), 2);

	auto SnapBefore = Index.FreezeSnapshot();
	TestTrue(TEXT("SnapBefore contains ModB"), SnapBefore->ContainsDefinitions(B2->GetDefinitions()));

	// HotReload-style rebuild excluding ModB and adding ModB2
	TSet<AS_NAMESPACE_QUALIFIER asCDefinitions*> Retired = { B2->GetDefinitions() };
	TArray<AS_NAMESPACE_QUALIFIER asCDefinitions*> Replacements = { BReplacement->GetDefinitions() };
	TestTrue(TEXT("RebuildWithout ModB + ModB2 succeeds"), Index.RebuildWithout(Retired, Replacements));
	auto SnapAfter = Index.FreezeSnapshot();

	// Copy-on-write: SnapBefore untouched; SnapAfter has zero reference to retired ModB
	TestTrue(TEXT("SnapBefore still contains old ModB"), SnapBefore->ContainsDefinitions(B2->GetDefinitions()));
	TestFalse(TEXT("SnapAfter no longer contains retired ModB"), SnapAfter->ContainsDefinitions(B2->GetDefinitions()));
	TestTrue(TEXT("SnapAfter contains replacement ModB2"), SnapAfter->ContainsDefinitions(BReplacement->GetDefinitions()));

	// Concurrent lock-free read stress across 16 parallel tasks
	TAtomic<int32> Failures(0);
	ParallelFor(16, [&](int32 WorkerIdx)
	{
		for (int32 Iter = 0; Iter < 200; ++Iter)
		{
			const auto* TypeA = SnapAfter->FindType(TEXT("FModA"));
			const auto* TypeB = SnapAfter->FindType(TEXT("FModB"));
			const auto* FnB = SnapAfter->FindScriptCallables(TEXT("FnB"));
			if (!TypeA || TypeA->Set != B1->GetDefinitions()
				|| !TypeB || TypeB->Set != BReplacement->GetDefinitions()
				|| !FnB || FnB->Num() != 1 || (*FnB)[0].Set != BReplacement->GetDefinitions())
			{
				++Failures;
			}
		}
	});
	TestEqual(TEXT("Zero concurrent read failures"), Failures.Load(), 0);
	return !HasAnyErrors();
}
#endif
