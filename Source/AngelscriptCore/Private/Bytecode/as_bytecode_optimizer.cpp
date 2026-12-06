/*
   Maintained Unreal AngelScript fork — verifier-gated symbolic bytecode image optimizer (L1/L2).
*/

#include "as_bytecode_optimizer.h"

#include "as_bytecode_opcode.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"
#include "Containers/Array.h"
#include "Containers/Set.h"

BEGIN_AS_NAMESPACE

namespace ByteCodeOptimizerPrivate
{
	static bool IsPurePointerPush(asEBCInstr Opcode)
	{
		return Opcode == asBC_PshNull
			|| Opcode == asBC_PshVPtr
			|| Opcode == asBC_PshGPtr
			|| Opcode == asBC_PSF;
	}

	static bool IsConstantZeroBranch(asEBCInstr Opcode)
	{
		return Opcode == asBC_JZ
			|| Opcode == asBC_JNZ
			|| Opcode == asBC_JLowZ
			|| Opcode == asBC_JLowNZ;
	}

	static bool GetJumpTarget(const asSByteCodeInstruction& Inst, int32 NumInstructions, int32& OutTarget)
	{
		if (Inst.Operands.Num() < 1)
		{
			return false;
		}
		const int64 RawTarget = Inst.Operands[0].Immediate;
		if (RawTarget < 0 || RawTarget >= NumInstructions)
		{
			return false;
		}
		OutTarget = static_cast<int32>(RawTarget);
		return true;
	}

	static bool OptimizeFunctionOnce(
		asSByteCodeFunctionBody& Body,
		const asSByteCodeOptimizeOptions& Options,
		asSByteCodeOptimizeStats& Stats,
		asCScriptFunction* ScriptFunction)
	{
		const int32 N = Body.Instructions.Num();
		if (N == 0)
		{
			return false;
		}

		TArray<asSByteCodeOpcodeInfo> Infos;
		Infos.SetNum(N);
		for (int32 I = 0; I < N; ++I)
		{
			asByteCodeOpcodeGetInfo(Body.Instructions[I].Opcode, Infos[I]);
		}

		TArray<bool> Pinned;
		Pinned.Init(false, N);
		TArray<bool> HasCleanup;
		HasCleanup.Init(false, N);
		TArray<bool> IsJumpTarget;
		IsJumpTarget.Init(false, N);

		for (const asSByteCodeCleanupAction& Action : Body.Cleanup)
		{
			if (Action.InstructionIndex < static_cast<asUINT>(N))
			{
				HasCleanup[static_cast<int32>(Action.InstructionIndex)] = true;
			}
		}

		for (int32 I = 0; I < N; ++I)
		{
			const asEByteCodeControlKind Ctrl = Infos[I].Control;
			if (Ctrl == asEByteCodeControlKind::Jump || Ctrl == asEByteCodeControlKind::ConditionalJump)
			{
				int32 Target = -1;
				if (GetJumpTarget(Body.Instructions[I], N, Target))
				{
					IsJumpTarget[Target] = true;
				}
			}
			else if (Ctrl == asEByteCodeControlKind::IndexedJump && Body.Instructions[I].Operands.Num() >= 2)
			{
				const int32 Maximum = static_cast<int32>(Body.Instructions[I].Operands[1].Immediate);
				for (int32 Entry = 0; Entry <= Maximum; ++Entry)
				{
					const int32 TableIdx = I + 1 + Entry;
					if (TableIdx >= 0 && TableIdx < N)
					{
						Pinned[TableIdx] = true;
						IsJumpTarget[TableIdx] = true;
					}
				}
			}
		}

		bool bChanged = false;
		TArray<bool> Keep;
		Keep.Init(true, N);

		// ── L1.1: Jump-chain folding (JMP A -> A: JMP B => JMP B) ──
		if (Options.bEnableControlFlow)
		{
			for (int32 I = 0; I < N; ++I)
			{
				const asEByteCodeControlKind Ctrl = Infos[I].Control;
				if (Ctrl != asEByteCodeControlKind::Jump && Ctrl != asEByteCodeControlKind::ConditionalJump)
				{
					continue;
				}
				int32 Target = -1;
				if (!GetJumpTarget(Body.Instructions[I], N, Target))
				{
					continue;
				}
				int32 FinalTarget = Target;
				int32 Hops = 0;
				while (Hops < N
					&& Body.Instructions[FinalTarget].Opcode == asBC_JMP
					&& !HasCleanup[FinalTarget])
				{
					int32 NextTarget = -1;
					if (!GetJumpTarget(Body.Instructions[FinalTarget], N, NextTarget) || NextTarget == FinalTarget)
					{
						break;
					}
					FinalTarget = NextTarget;
					++Hops;
				}
				if (FinalTarget != Target)
				{
					Body.Instructions[I].Operands[0].Immediate = FinalTarget;
					IsJumpTarget[FinalTarget] = true;
					++Stats.JumpChainsFolded;
					bChanged = true;
				}
			}

			// ── L1.2: Fallthrough jump removal (JMP (i + 1) => deleted) ──
			for (int32 I = 0; I + 1 < N; ++I)
			{
				if (Body.Instructions[I].Opcode == asBC_JMP && !Pinned[I] && !HasCleanup[I])
				{
					int32 Target = -1;
					if (GetJumpTarget(Body.Instructions[I], N, Target) && Target == I + 1)
					{
						Keep[I] = false;
						++Stats.FallthroughJumpsRemoved;
						bChanged = true;
					}
				}
			}
		}

		// ── L2: Local peephole (redundant Push+PopPtr, constant SetV1/SetV4 + CpyVtoR4 + JZ/JNZ) ──
		if (Options.bEnablePeephole)
		{
			for (int32 I = 0; I + 1 < N; ++I)
			{
				if (!Keep[I] || !Keep[I + 1])
				{
					continue;
				}
				// L2.1: Pure pointer push immediately followed by PopPtr
				if (IsPurePointerPush(Body.Instructions[I].Opcode)
					&& Body.Instructions[I + 1].Opcode == asBC_PopPtr
					&& !Pinned[I] && !Pinned[I + 1]
					&& !HasCleanup[I] && !HasCleanup[I + 1]
					&& !IsJumpTarget[I + 1])
				{
					Keep[I] = false;
					Keep[I + 1] = false;
					Stats.PeepholeInstructionsRemoved += 2;
					bChanged = true;
					++I;
					continue;
				}

				// L2.2: Constant SetV1/SetV4(Slot, Imm) + CpyVtoR4(Slot) + JZ/JNZ/JLowZ/JLowNZ(Target)
				if (I + 2 < N && Keep[I + 2]
					&& (Body.Instructions[I].Opcode == asBC_SetV1 || Body.Instructions[I].Opcode == asBC_SetV4)
					&& Body.Instructions[I + 1].Opcode == asBC_CpyVtoR4
					&& IsConstantZeroBranch(Body.Instructions[I + 2].Opcode)
					&& (Body.Instructions[I].Opcode == asBC_SetV4
						|| Body.Instructions[I + 2].Opcode == asBC_JLowZ
						|| Body.Instructions[I + 2].Opcode == asBC_JLowNZ)
					&& !IsJumpTarget[I + 1] && !IsJumpTarget[I + 2]
					&& !Pinned[I + 2] && !HasCleanup[I + 2]
					&& Body.Instructions[I].Operands.Num() >= 2
					&& Body.Instructions[I + 1].Operands.Num() >= 1
					&& Body.Instructions[I + 2].Operands.Num() >= 1)
				{
					const int64 SlotA = Body.Instructions[I].Operands[0].Immediate;
					const int64 SlotB = Body.Instructions[I + 1].Operands[0].Immediate;
					if (SlotA == SlotB)
					{
						const int64 Imm = Body.Instructions[I].Operands[1].Immediate;
						const asEBCInstr BranchOp = Body.Instructions[I + 2].Opcode;
						const bool bIsZero = (BranchOp == asBC_JLowZ || BranchOp == asBC_JLowNZ)
							? ((Imm & 0xFF) == 0)
							: (static_cast<int32>(Imm) == 0);
						const bool bTaken = (BranchOp == asBC_JZ || BranchOp == asBC_JLowZ) ? bIsZero : !bIsZero;

						if (bTaken)
						{
							Body.Instructions[I + 2].Opcode = asBC_JMP;
							asByteCodeOpcodeGetInfo(asBC_JMP, Infos[I + 2]);
						}
						else
						{
							Keep[I + 2] = false;
						}
						++Stats.ConstantBranchesFolded;
						bChanged = true;
					}
				}
			}
		}

		// ── L1.3: Reachability analysis & unreachable basic-block pruning ──
		TArray<bool> Reachable;
		Reachable.Init(false, N);
		if (Options.bEnableControlFlow)
		{
			TArray<int32> Worklist;
			Worklist.Reserve(N);
			Reachable[0] = true;
			Worklist.Add(0);

			int32 Head = 0;
			while (Head < Worklist.Num())
			{
				const int32 Cur = Worklist[Head++];
				if (!Keep[Cur])
				{
					if (Cur + 1 < N && !Reachable[Cur + 1])
					{
						Reachable[Cur + 1] = true;
						Worklist.Add(Cur + 1);
					}
					continue;
				}
				const asEByteCodeControlKind Ctrl = Infos[Cur].Control;
				auto Visit = [&](int32 Next)
				{
					if (Next >= 0 && Next < N && !Reachable[Next])
					{
						Reachable[Next] = true;
						Worklist.Add(Next);
					}
				};
				switch (Ctrl)
				{
				case asEByteCodeControlKind::Fallthrough:
				case asEByteCodeControlKind::Call:
					Visit(Cur + 1);
					break;
				case asEByteCodeControlKind::Jump:
				{
					int32 Target = -1;
					if (GetJumpTarget(Body.Instructions[Cur], N, Target))
					{
						Visit(Target);
					}
					break;
				}
				case asEByteCodeControlKind::ConditionalJump:
				{
					int32 Target = -1;
					if (GetJumpTarget(Body.Instructions[Cur], N, Target))
					{
						Visit(Target);
					}
					Visit(Cur + 1);
					break;
				}
				case asEByteCodeControlKind::IndexedJump:
					if (Body.Instructions[Cur].Operands.Num() >= 2)
					{
						const int32 Maximum = static_cast<int32>(Body.Instructions[Cur].Operands[1].Immediate);
						for (int32 Entry = 0; Entry <= Maximum; ++Entry)
						{
							Visit(Cur + 1 + Entry);
						}
					}
					break;
				case asEByteCodeControlKind::Return:
				case asEByteCodeControlKind::Throw:
				default:
					break;
				}
			}

			for (int32 I = 0; I < N; ++I)
			{
				if (!Reachable[I] && Keep[I])
				{
					Keep[I] = false;
					++Stats.UnreachableInstructionsRemoved;
					bChanged = true;
				}
			}
		}
		else
		{
			Reachable.Init(true, N);
		}

		// Check if any instruction was removed; if only in-place rewrites happened, no compaction needed.
		bool bAnyRemoved = false;
		for (int32 I = 0; I < N; ++I)
		{
			if (!Keep[I])
			{
				bAnyRemoved = true;
				break;
			}
		}
		if (!bAnyRemoved)
		{
			return bChanged;
		}

		// ── Atomic Compaction & Index Remapping ──
		TArray<int32> OldToNew;
		OldToNew.Init(-1, N);
		TArray<asSByteCodeInstruction> NewInstructions;
		NewInstructions.Reserve(N);

		for (int32 I = 0; I < N; ++I)
		{
			if (Keep[I])
			{
				OldToNew[I] = NewInstructions.Num();
				NewInstructions.Add(MoveTemp(Body.Instructions[I]));
			}
		}

		// Safety guard: never leave a function body completely empty.
		if (NewInstructions.IsEmpty())
		{
			return false;
		}

		// Map any removed index to the next surviving instruction (or last surviving if at tail).
		int32 NextSurviving = NewInstructions.Num() - 1;
		for (int32 I = N - 1; I >= 0; --I)
		{
			if (OldToNew[I] >= 0)
			{
				NextSurviving = OldToNew[I];
			}
			else
			{
				OldToNew[I] = NextSurviving;
			}
		}

		// Remap jump targets in compacted instructions.
		for (asSByteCodeInstruction& Inst : NewInstructions)
		{
			asSByteCodeOpcodeInfo Info;
			asByteCodeOpcodeGetInfo(Inst.Opcode, Info);
			if ((Info.Control == asEByteCodeControlKind::Jump || Info.Control == asEByteCodeControlKind::ConditionalJump)
				&& Inst.Operands.Num() >= 1)
			{
				const int64 OldTarget = Inst.Operands[0].Immediate;
				if (OldTarget >= 0 && OldTarget < N)
				{
					Inst.Operands[0].Immediate = OldToNew[static_cast<int32>(OldTarget)];
				}
			}
		}

		// Remap Cleanup actions (drop actions belonging to provably unreachable dead code).
		TArray<asSByteCodeCleanupAction> NewCleanup;
		NewCleanup.Reserve(Body.Cleanup.Num());
		for (asSByteCodeCleanupAction Action : Body.Cleanup)
		{
			const int32 OldIdx = static_cast<int32>(Action.InstructionIndex);
			if (OldIdx >= 0 && OldIdx < N && Reachable[OldIdx])
			{
				Action.InstructionIndex = static_cast<asUINT>(OldToNew[OldIdx]);
				NewCleanup.Add(Action);
			}
		}

		// Remap Source line records (drop unreachable, deduplicate consecutive identical records).
		TArray<asSByteCodeSourceRecord> NewSource;
		NewSource.Reserve(Body.Source.Num());
		for (asSByteCodeSourceRecord Rec : Body.Source)
		{
			const int32 OldIdx = static_cast<int32>(Rec.InstructionIndex);
			if (OldIdx >= 0 && OldIdx < N && Reachable[OldIdx])
			{
				Rec.InstructionIndex = static_cast<asUINT>(OldToNew[OldIdx]);
				if (!NewSource.IsEmpty())
				{
					const asSByteCodeSourceRecord& Prev = NewSource.Last();
					if (Prev.InstructionIndex == Rec.InstructionIndex
						&& Prev.Line == Rec.Line
						&& Prev.Column == Rec.Column
						&& Prev.FileStringSlot == Rec.FileStringSlot)
					{
						continue;
					}
				}
				NewSource.Add(Rec);
			}
		}

		Body.Instructions = MoveTemp(NewInstructions);
		Body.Cleanup = MoveTemp(NewCleanup);
		Body.Source = MoveTemp(NewSource);

		if (!Body.Frame.InitializedObjectSlots.IsEmpty())
		{
			TSet<int32> LiveCleanupOffsets;
			LiveCleanupOffsets.Reserve(Body.Cleanup.Num());
			for (const asSByteCodeCleanupAction& Action : Body.Cleanup)
			{
				LiveCleanupOffsets.Add(Action.FrameOffset);
			}
			Body.Frame.InitializedObjectSlots.RemoveAll([&](int32 Offset)
			{
				return !LiveCleanupOffsets.Contains(Offset);
			});
		}

		if (ScriptFunction != nullptr && !ScriptFunction->GetSourceLocalVariables().IsEmpty())
		{
			const asUINT NewCount = static_cast<asUINT>(Body.Instructions.Num());
			auto RemapPos = [&](asUINT OldPos) -> asUINT
			{
				if (OldPos >= static_cast<asUINT>(N))
				{
					return NewCount;
				}
				return static_cast<asUINT>(OldToNew[static_cast<int32>(OldPos)]);
			};
			TArray<asSSourceLocalVariable> RemappedLocals;
			RemappedLocals.Reserve(ScriptFunction->GetSourceLocalVariables().Num());
			for (asSSourceLocalVariable Local : ScriptFunction->GetSourceLocalVariables())
			{
				Local.DeclarationInstruction = RemapPos(Local.DeclarationInstruction);
				Local.ScopeEndInstruction = RemapPos(Local.ScopeEndInstruction);
				if (Local.ScopeEndInstruction < Local.DeclarationInstruction)
				{
					Local.ScopeEndInstruction = Local.DeclarationInstruction;
				}
				RemappedLocals.Add(MoveTemp(Local));
			}
			ScriptFunction->SetSourceLocalVariables(MoveTemp(RemappedLocals));
		}

		return true;
	}
}

asEByteCodeVerifyStatus asCByteCodeOptimizer::Optimize(
	asCByteCodeImage& Image,
	const asSByteCodeOptimizeOptions& Options,
	asSByteCodeOptimizeStats* OutStats,
	asCDefinitions* Definitions)
{
	asSByteCodeOptimizeStats LocalStats;
	const int32 MaxPasses = FMath::Clamp(Options.MaxPasses, 1, 16);

	for (asSByteCodeFunctionBody& Body : Image.Functions)
	{
		++LocalStats.FunctionsProcessed;
		LocalStats.InstructionsBefore += Body.Instructions.Num();
		asCScriptFunction* ScriptFunction = Definitions != nullptr ? Definitions->FindFunction(Body.FunctionKey) : nullptr;

		for (int32 Pass = 0; Pass < MaxPasses; ++Pass)
		{
			if (!ByteCodeOptimizerPrivate::OptimizeFunctionOnce(Body, Options, LocalStats, ScriptFunction))
			{
				break;
			}
		}

		LocalStats.InstructionsAfter += Body.Instructions.Num();
	}

	Image.bValidated = false;
	if (OutStats != nullptr)
	{
		*OutStats = LocalStats;
	}

	if (Options.bVerifyAfterOptimize)
	{
		TArray<asSByteCodeFunctionLifetime> Lifetimes;
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithLifetimes(Image, Lifetimes);
		return Fault.Status;
	}
	return asEByteCodeVerifyStatus::Succeeded;
}

END_AS_NAMESPACE
