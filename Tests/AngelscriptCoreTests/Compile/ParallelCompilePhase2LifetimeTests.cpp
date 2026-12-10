#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "as_builder.h"
#include "as_definitions.h"
#include "frontend/Compile/as_shared_symbol_index.h"
#include "Async/ParallelFor.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptParallelCompilePhase2Tests
{
	using AS_NAMESPACE_QUALIFIER asCBuilder;
	using AS_NAMESPACE_QUALIFIER asCDefinitions;
	using AS_NAMESPACE_QUALIFIER asCSharedSymbolIndex;
	using AS_NAMESPACE_QUALIFIER asCSharedSymbolIndexSnapshot;
	using AS_NAMESPACE_QUALIFIER asCTypeContext;
	using AS_NAMESPACE_QUALIFIER asEBuilderStage;
	using AS_NAMESPACE_QUALIFIER asSBuilderOptions;
	using AS_NAMESPACE_QUALIFIER asSDefinitionDestroyCounters;

	struct FModuleSpec
	{
		FString Name;
		FString Source;
		bool bExpectPhase2Fail = false;
	};

	static TUniquePtr<asCBuilder> CreateTwoPhaseBuilder(
		const FModuleSpec& Spec,
		const TSharedRef<asCTypeContext, ESPMode::ThreadSafe>& TypeContext,
		const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>& InitialSnapshot)
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources =
			AngelscriptNativeEngineTest::MakeSourceList(Spec.Name + TEXT(".as"), Spec.Source);
		asSBuilderOptions Options;
		Options.StableScope = FString::Printf(TEXT("parallel.phase2.%s"), *Spec.Name);
		Options.WorkerCount = 1;
		Options.TypeContext = TypeContext;
		Options.bTwoPhaseDeclarationFirst = true;
		Options.SharedSymbolIndex = InitialSnapshot;
		return MakeUnique<asCBuilder>(Sources, Options);
	}

	TEST_CASE("AngelscriptCore.Compile.ParallelCompile.Phase2FailureRetainsFrozenDefinitionsForSiblingAndTransitiveEmit", "[Compile][ParallelCompile]")
	{
		asSDefinitionDestroyCounters ModADestroyCounters;
		{
			const TSharedRef<asCTypeContext, ESPMode::ThreadSafe> TypeContext =
				MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
			asCSharedSymbolIndex SymbolIndex(TypeContext);
			const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> InitialSnapshot =
				SymbolIndex.FreezeSnapshot();

			const FModuleSpec SpecA{
				TEXT("ModA"),
				TEXT("class SharedPayload { int X = 7; }\nint BadBodyA() { return UndefinedIdentifierInA; }\n"),
				true
			};
			const FModuleSpec SpecB{
				TEXT("ModB"),
				TEXT("class MidPayload { SharedPayload Inner; int ReadB() { return Inner.X + 1; } }\n"),
				false
			};
			const FModuleSpec SpecC{
				TEXT("ModC"),
				TEXT("int ReadC(MidPayload M) { return M.ReadB() + M.Inner.X; }\n"),
				false
			};

			TUniquePtr<asCBuilder> BuilderA = CreateTwoPhaseBuilder(SpecA, TypeContext, InitialSnapshot);
			TUniquePtr<asCBuilder> BuilderB = CreateTwoPhaseBuilder(SpecB, TypeContext, InitialSnapshot);
			TUniquePtr<asCBuilder> BuilderC = CreateTwoPhaseBuilder(SpecC, TypeContext, InitialSnapshot);

			// Phase 1A: DeclarationsCollected
			REQUIRE(BuilderA->RunThrough(asEBuilderStage::DeclarationsCollected));
			REQUIRE(BuilderB->RunThrough(asEBuilderStage::DeclarationsCollected));
			REQUIRE(BuilderC->RunThrough(asEBuilderStage::DeclarationsCollected));

			// Phase 1B: Wave 0 (ModA) -> Wave 1 (ModB) -> Wave 2 (ModC)
			REQUIRE(BuilderA->RunThrough(asEBuilderStage::DefinitionsFrozen));
			asCDefinitions* DefsA = BuilderA->GetDefinitions();
			REQUIRE(DefsA != nullptr);
			DefsA->SetDestroyCounters(&ModADestroyCounters);
			REQUIRE(SymbolIndex.AppendDefinitions(DefsA));

			REQUIRE(BuilderB->RefreshSharedSymbolIndex(SymbolIndex.FreezeSnapshot()));
			REQUIRE(BuilderB->RunThrough(asEBuilderStage::DefinitionsFrozen));
			REQUIRE(SymbolIndex.AppendDefinitions(BuilderB->GetDefinitions()));

			REQUIRE(BuilderC->RefreshSharedSymbolIndex(SymbolIndex.FreezeSnapshot()));
			REQUIRE(BuilderC->RunThrough(asEBuilderStage::DefinitionsFrozen));
			REQUIRE(SymbolIndex.AppendDefinitions(BuilderC->GetDefinitions()));

			// Barrier 3: Freeze full snapshot
			const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> FullSnapshot =
				SymbolIndex.FreezeSnapshot();
			REQUIRE(BuilderA->RefreshSharedSymbolIndex(FullSnapshot));
			REQUIRE(BuilderB->RefreshSharedSymbolIndex(FullSnapshot));
			REQUIRE(BuilderC->RefreshSharedSymbolIndex(FullSnapshot));

			// Deterministic worst-case ordering: ModA fails in Phase 2 BEFORE ModB and ModC emit bytecode.
			CHECK_FALSE(BuilderA->RunThrough(asEBuilderStage::ByteCodeEmitted));
			CHECK(BuilderA->GetStage() == asEBuilderStage::Failed);
			CHECK(BuilderA->GetDefinitions() == nullptr);
			CHECK(BuilderA->TakeDefinitions() == nullptr);
			// Frozen definitions must still be alive for sibling/transitive workers!
			CHECK(ModADestroyCounters.Namespaces.load() == 0);

			// Now ModB (direct) and ModC (transitive) emit bytecode referencing ModA's frozen definitions.
			CHECK(BuilderB->RunThrough(asEBuilderStage::ByteCodeEmitted));
			CHECK(BuilderC->RunThrough(asEBuilderStage::ByteCodeEmitted));
		}

		// After all builders go out of scope, deferred failed definitions must be cleanly destroyed (zero leak).
		CHECK(ModADestroyCounters.Namespaces.load() > 0);
	}

	TEST_CASE("AngelscriptCore.Compile.ParallelCompile.SinglePhaseFailureSemanticsUnchanged", "[Compile][ParallelCompile]")
	{
		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources =
			AngelscriptNativeEngineTest::MakeSourceList(TEXT("SingleFail.as"), TEXT("int Broken() { return MissingSymbol; }\n"));
		asSBuilderOptions Options;
		Options.StableScope = TEXT("parallel.phase2.single");
		Options.WorkerCount = 1;
		Options.bTwoPhaseDeclarationFirst = false;

		asCBuilder Builder(Sources, Options);
		CHECK_FALSE(Builder.RunThrough(asEBuilderStage::ByteCodeEmitted));
		CHECK(Builder.GetStage() == asEBuilderStage::Failed);
		CHECK(Builder.GetDefinitions() == nullptr);
		CHECK(Builder.TakeDefinitions() == nullptr);
	}

	TEST_CASE("AngelscriptCore.Compile.ParallelCompile.Phase2FailureStormConcurrencyStress", "[Compile][ParallelCompile][Stress]")
	{
		constexpr int32 NumModules = 24;
		constexpr int32 NumIterations = 24;

		for (int32 Iter = 0; Iter < NumIterations; ++Iter)
		{
			TArray<asSDefinitionDestroyCounters> DestroyCounters;
			DestroyCounters.SetNum(NumModules);

			int32 ExpectedFirstFail = INDEX_NONE;
			{
				const TSharedRef<asCTypeContext, ESPMode::ThreadSafe> TypeContext =
					MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
				asCSharedSymbolIndex SymbolIndex(TypeContext);
				const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> InitialSnapshot =
					SymbolIndex.FreezeSnapshot();

				TArray<FModuleSpec> Specs;
				Specs.Reserve(NumModules);
				const int32 Mode = Iter % 3;
				for (int32 Idx = 0; Idx < NumModules; ++Idx)
				{
					bool bFail = false;
					if (Mode == 0)
					{
						// Single rotating failing module
						bFail = (Idx == (Iter % NumModules));
					}
					else if (Mode == 1)
					{
						// 50% failing modules (even indices fail; odd indices reference even indices)
						bFail = ((Idx % 2) == 0);
					}
					else
					{
						// All-but-one failing modules
						bFail = (Idx != (Iter % NumModules));
					}
					if (bFail && ExpectedFirstFail == INDEX_NONE)
					{
						ExpectedFirstFail = Idx;
					}

					const int32 PeerIdx = (Idx + NumModules - 1) % NumModules;
					FString Src = FString::Printf(
						TEXT("enum EStressEnum_%02d { Val0 = 0, Val1 = %d }\n"
							 "struct FStressData_%02d { int Value = %d; }\n"
							 "class CStressNode_%02d { FStressData_%02d Local; int Compute() { return Local.Value + int(EStressEnum_%02d::Val1); } }\n"),
						Idx, Idx + 1, Idx, Idx + 10, Idx, Idx, Idx);
					if (bFail)
					{
						Src += FString::Printf(TEXT("int FailFunc_%02d() { return NonExistentSym_%02d; }\n"), Idx, Idx);
					}
					else
					{
						Src += FString::Printf(
							TEXT("int UsePeer_%02d() { CStressNode_%02d Peer; FStressData_%02d Data; return Peer.Compute() + Data.Value; }\n"),
							Idx, PeerIdx, PeerIdx);
					}

					Specs.Add(FModuleSpec{ FString::Printf(TEXT("Mod_%02d"), Idx), MoveTemp(Src), bFail });
				}

				TArray<TUniquePtr<asCBuilder>> Builders;
				Builders.SetNum(NumModules);

				// Phase 1A (Parallel)
				ParallelFor(NumModules, [&](int32 Idx)
				{
					Builders[Idx] = CreateTwoPhaseBuilder(Specs[Idx], TypeContext, InitialSnapshot);
					Builders[Idx]->RunThrough(asEBuilderStage::DeclarationsCollected);
				}, EParallelForFlags::Unbalanced);

				// Phase 1B (Parallel within wave — declarations only use own types, bodies use peer types)
				const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> WaveSnapshot =
					SymbolIndex.FreezeSnapshot();
				ParallelFor(NumModules, [&](int32 Idx)
				{
					Builders[Idx]->RefreshSharedSymbolIndex(WaveSnapshot);
					Builders[Idx]->RunThrough(asEBuilderStage::DefinitionsFrozen);
				}, EParallelForFlags::Unbalanced);

				TArray<asCDefinitions*> WaveDefs;
				WaveDefs.Reserve(NumModules);
				for (int32 Idx = 0; Idx < NumModules; ++Idx)
				{
					asCDefinitions* Defs = Builders[Idx]->GetDefinitions();
					REQUIRE(Defs != nullptr);
					Defs->SetDestroyCounters(&DestroyCounters[Idx]);
					WaveDefs.Add(Defs);
				}
				REQUIRE(SymbolIndex.AppendDefinitionsBatch(WaveDefs));

				// Barrier 3: Phase 2 (100% Parallel failure storm)
				const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> FullSnapshot =
					SymbolIndex.FreezeSnapshot();
				TArray<bool> Phase2Ok;
				Phase2Ok.SetNumZeroed(NumModules);
				ParallelFor(NumModules, [&](int32 Idx)
				{
					if (Builders[Idx]->RefreshSharedSymbolIndex(FullSnapshot))
					{
						Phase2Ok[Idx] = Builders[Idx]->RunThrough(asEBuilderStage::ByteCodeEmitted);
					}
				}, EParallelForFlags::Unbalanced);

				// Deterministic lexical-order verification
				int32 ObservedFirstFail = INDEX_NONE;
				for (int32 Idx = 0; Idx < NumModules; ++Idx)
				{
					if (Specs[Idx].bExpectPhase2Fail)
					{
						CHECK_FALSE(Phase2Ok[Idx]);
						CHECK(Builders[Idx]->GetDefinitions() == nullptr);
						CHECK(Builders[Idx]->TakeDefinitions() == nullptr);
						if (ObservedFirstFail == INDEX_NONE)
						{
							ObservedFirstFail = Idx;
						}
					}
					else
					{
						CHECK(Phase2Ok[Idx]);
						CHECK(Builders[Idx]->GetDefinitions() != nullptr);
					}
				}
				CHECK(ObservedFirstFail == ExpectedFirstFail);
			}

			// Every module's definitions (including deferred failed ones) must be destroyed after Builders scope ends.
			for (int32 Idx = 0; Idx < NumModules; ++Idx)
			{
				CHECK(DestroyCounters[Idx].Namespaces.load() > 0);
			}
		}
	}

	TEST_CASE("AngelscriptCore.Compile.ParallelCompile.MultiWaveCrossDependencyPhase2Stress", "[Compile][ParallelCompile][Stress]")
	{
		constexpr int32 WaveWidth = 6;
		constexpr int32 NumWaves = 3;
		constexpr int32 TotalModules = WaveWidth * NumWaves;
		constexpr int32 NumIterations = 12;

		for (int32 Iter = 0; Iter < NumIterations; ++Iter)
		{
			TArray<asSDefinitionDestroyCounters> DestroyCounters;
			DestroyCounters.SetNum(TotalModules);
			{
				const TSharedRef<asCTypeContext, ESPMode::ThreadSafe> TypeContext =
					MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
				asCSharedSymbolIndex SymbolIndex(TypeContext);
				const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> InitialSnapshot =
					SymbolIndex.FreezeSnapshot();

				TArray<FModuleSpec> Specs;
				Specs.Reserve(TotalModules);
				// Wave 0: base classes that FAIL in Phase 2
				for (int32 I = 0; I < WaveWidth; ++I)
				{
					Specs.Add(FModuleSpec{
						FString::Printf(TEXT("W0_%02d"), I),
						FString::Printf(TEXT("class BaseW0_%02d { int BaseVal = %d; }\nint BrokenW0_%02d() { return MissingW0_%02d; }\n"), I, I + 1, I, I),
						true
					});
				}
				// Wave 1: derived classes inheriting from Wave 0 (healthy)
				for (int32 I = 0; I < WaveWidth; ++I)
				{
					Specs.Add(FModuleSpec{
						FString::Printf(TEXT("W1_%02d"), I),
						FString::Printf(TEXT("class DerivedW1_%02d : BaseW0_%02d { int GetSum() { return BaseVal + %d; } }\n"), I, I, I + 10),
						false
					});
				}
				// Wave 2: consumers referencing Wave 1 + Wave 0 (healthy)
				for (int32 I = 0; I < WaveWidth; ++I)
				{
					Specs.Add(FModuleSpec{
						FString::Printf(TEXT("W2_%02d"), I),
						FString::Printf(TEXT("int ConsumeW2_%02d(DerivedW1_%02d D, BaseW0_%02d B) { return D.GetSum() + B.BaseVal; }\n"), I, I, I),
						false
					});
				}

				TArray<TUniquePtr<asCBuilder>> Builders;
				Builders.SetNum(TotalModules);

				// Phase 1A (Parallel)
				ParallelFor(TotalModules, [&](int32 Idx)
				{
					Builders[Idx] = CreateTwoPhaseBuilder(Specs[Idx], TypeContext, InitialSnapshot);
					Builders[Idx]->RunThrough(asEBuilderStage::DeclarationsCollected);
				}, EParallelForFlags::Unbalanced);

				// Phase 1B: 3 waves sequentially, parallel within each wave
				for (int32 Wave = 0; Wave < NumWaves; ++Wave)
				{
					const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> WaveSnap =
						SymbolIndex.FreezeSnapshot();
					const int32 BaseIdx = Wave * WaveWidth;
					ParallelFor(WaveWidth, [&](int32 Slot)
					{
						const int32 Idx = BaseIdx + Slot;
						Builders[Idx]->RefreshSharedSymbolIndex(WaveSnap);
						Builders[Idx]->RunThrough(asEBuilderStage::DefinitionsFrozen);
					}, EParallelForFlags::Unbalanced);

					TArray<asCDefinitions*> WaveDefs;
					for (int32 Slot = 0; Slot < WaveWidth; ++Slot)
					{
						asCDefinitions* Defs = Builders[BaseIdx + Slot]->GetDefinitions();
						REQUIRE(Defs != nullptr);
						Defs->SetDestroyCounters(&DestroyCounters[BaseIdx + Slot]);
						WaveDefs.Add(Defs);
					}
					REQUIRE(SymbolIndex.AppendDefinitionsBatch(WaveDefs));
				}

				// Barrier 3: Phase 2 (100% Parallel across all 3 waves simultaneously!)
				const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> FullSnapshot =
					SymbolIndex.FreezeSnapshot();
				TArray<bool> Phase2Ok;
				Phase2Ok.SetNumZeroed(TotalModules);
				ParallelFor(TotalModules, [&](int32 Idx)
				{
					if (Builders[Idx]->RefreshSharedSymbolIndex(FullSnapshot))
					{
						Phase2Ok[Idx] = Builders[Idx]->RunThrough(asEBuilderStage::ByteCodeEmitted);
					}
				}, EParallelForFlags::Unbalanced);

				for (int32 Idx = 0; Idx < TotalModules; ++Idx)
				{
					if (Specs[Idx].bExpectPhase2Fail)
					{
						CHECK_FALSE(Phase2Ok[Idx]);
						CHECK(Builders[Idx]->GetDefinitions() == nullptr);
					}
					else
					{
						CHECK(Phase2Ok[Idx]);
						CHECK(Builders[Idx]->GetDefinitions() != nullptr);
					}
				}
			}

			for (int32 Idx = 0; Idx < TotalModules; ++Idx)
			{
				CHECK(DestroyCounters[Idx].Namespaces.load() > 0);
			}
		}
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
