#include "TestHarness.h"
#include "as_bytecode_image_builder.h"
#include "as_bytecode_image_codec.h"
#include "as_bytecode_verifier.h"
#include "frontend/Basic/as_stable_key.h"

namespace AngelscriptCoreTests_VM_VMFlowVerificationTests
{
static asSStableKey FlowKey(uint8 Marker)
	{
		uint8 Bytes[32] = {};
		Bytes[0] = Marker;
		asSStableKey Result;
		asSStableKey::TryCreate(MakeArrayView(Bytes, 32), Result);
		return Result;
	}

	static asSByteCodeOperand Imm16(int16 Value)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::ImmediateS16;
		Operand.Immediate = Value;
		return Operand;
	}

	static asSByteCodeOperand Imm32(int32 Value)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::ImmediateS32;
		Operand.Immediate = Value;
		return Operand;
	}

	static asSByteCodeOperand LabelAt(asUINT Index)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Label;
		Operand.Label = Index;
		Operand.Immediate = static_cast<int64>(Index);
		return Operand;
	}

	static asSByteCodeOperand Local(int32 Offset)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Local;
		Operand.Immediate = Offset;
		return Operand;
	}

	static TUniquePtr<asCByteCodeImage> FinishRet(asCByteCodeImageBuilder& Builder)
	{
		asSByteCodeOperand Ret = Imm16(0);
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return Image;
	}


	TEST_CASE("AngelscriptCore.VM.VMFlowVerification.PopPtrWithoutPushUnderflows", "[VM][VMFlowVerification]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = FlowKey(1);
		CHECK((Builder.BeginFunction(Function, Function, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		TArray<asSByteCodeOperand> NoOperands;
		CHECK((Builder.Emit(asBC_PopPtr, NoOperands)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishRet(Builder);
		REQUIRE((Image.Get()) != nullptr);
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::StackUnderflow));
		CHECK((Fault.InstructionIndex) == (0));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowVerification.UnequalBranchJoinAndGrowingBackedgeReject", "[VM][VMFlowVerification]")
	{
		asCByteCodeImageBuilder JoinBuilder;
		const asSStableKey JoinKey = FlowKey(2);
		CHECK((JoinBuilder.BeginFunction(JoinKey, JoinKey, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Else = JoinBuilder.NewLabel();
		const asUINT Done = JoinBuilder.NewLabel();
		asSByteCodeOperand ToElse = LabelAt(Else);
		CHECK((JoinBuilder.Emit(asBC_JZ, MakeArrayView(&ToElse, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = Imm32(1);
		CHECK((JoinBuilder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ToDone = LabelAt(Done);
		CHECK((JoinBuilder.Emit(asBC_JMP, MakeArrayView(&ToDone, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((JoinBuilder.BindLabel(Else)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((JoinBuilder.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> JoinImage = FinishRet(JoinBuilder);
		REQUIRE((JoinImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*JoinImage)) == (asEByteCodeVerifyStatus::InvalidJump));

		asCByteCodeImageBuilder LoopBuilder;
		const asSStableKey LoopKey = FlowKey(3);
		CHECK((LoopBuilder.BeginFunction(LoopKey, LoopKey, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Top = LoopBuilder.NewLabel();
		CHECK((LoopBuilder.BindLabel(Top)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((LoopBuilder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Back = LabelAt(Top);
		CHECK((LoopBuilder.Emit(asBC_JMP, MakeArrayView(&Back, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> LoopImage = FinishRet(LoopBuilder);
		REQUIRE((LoopImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*LoopImage)) == (asEByteCodeVerifyStatus::InvalidJump));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowVerification.ValidBalancedLoopAndGuardedCleanupPass", "[VM][VMFlowVerification]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = FlowKey(4);
		asSByteCodeRequirement TypeReq;
		TypeReq.Role = asEByteCodeRequirementRole::Type;
		TypeReq.Key = FlowKey(0x40);
		asUINT TypeSlot = 0;
		CHECK((Builder.AddRequirement(TypeReq, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function, Function, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ObjectLocal;
		ObjectLocal.Kind = asEByteCodeOperandKind::Local;
		ObjectLocal.Immediate = 2;
		asSByteCodeOperand ObjectType;
		ObjectType.Kind = asEByteCodeOperandKind::TypeSlot;
		ObjectType.Slot = TypeSlot;
		asSByteCodeOperand Zero;
		Zero.Kind = asEByteCodeOperandKind::ImmediateS32;
		Zero.Immediate = 0;
		asSByteCodeOperand AllocOps[2] = {ObjectType, Zero};
		asSByteCodeOperand FreeOps[2] = {ObjectLocal, ObjectType};
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&ObjectLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Top = Builder.NewLabel();
		const asUINT Done = Builder.NewLabel();
		CHECK((Builder.BindLabel(Top)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ToDone = LabelAt(Done);
		CHECK((Builder.Emit(asBC_JZ, MakeArrayView(&ToDone, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Back = LabelAt(Top);
		CHECK((Builder.Emit(asBC_JMP, MakeArrayView(&Back, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Cleanup;
		Cleanup.Kind = asEByteCodeCleanupKind::DestroyObject;
		Cleanup.Path = asEByteCodeCleanupPath::Exception;
		Cleanup.InstructionIndex = 1;
		Cleanup.FrameOffset = 2;
		Cleanup.TypeSlot = TypeSlot;
		CHECK((Builder.AddCleanupAction(Cleanup)) == (asEByteCodeImageStatus::Succeeded));
		Cleanup.Path = asEByteCodeCleanupPath::Normal;
		Cleanup.InstructionIndex = 4;
		CHECK((Builder.AddCleanupAction(Cleanup)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishRet(Builder);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowVerification.DuplicateDestroyAndUnconstructedCleanupReject", "[VM][VMFlowVerification]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = FlowKey(5);
		asSByteCodeRequirement TypeReq;
		TypeReq.Role = asEByteCodeRequirementRole::Type;
		TypeReq.Key = FlowKey(0x41);
		asUINT TypeSlot = 0;
		CHECK((Builder.AddRequirement(TypeReq, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function, Function, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Live;
		Live.LocalDwords = 4;
		Live.InitializedObjectSlots.Add(2);
		CHECK((Builder.SetFrameDescriptor(Live)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction First;
		First.Kind = asEByteCodeCleanupKind::DestroyObject;
		First.FrameOffset = 2;
		First.TypeSlot = TypeSlot;
		asSByteCodeCleanupAction Second = First;
		CHECK((Builder.AddCleanupAction(First)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddCleanupAction(Second)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishRet(Builder);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));

		asCByteCodeImageBuilder Unconstructed;
		const asSStableKey Other = FlowKey(6);
		asUINT GhostTypeSlot = 0;
		CHECK((Unconstructed.AddRequirement(TypeReq, GhostTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Unconstructed.BeginFunction(Other, Other, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Ghost;
		Ghost.Kind = asEByteCodeCleanupKind::DestroyObject;
		Ghost.FrameOffset = 2;
		Ghost.Path = asEByteCodeCleanupPath::Exception;
		Ghost.TypeSlot = GhostTypeSlot;
		CHECK((Unconstructed.AddCleanupAction(Ghost)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> GhostImage = FinishRet(Unconstructed);
		CHECK((asCByteCodeVerifier::Verify(*GhostImage)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowVerification.MutationInvalidatesPriorAdmission", "[VM][VMFlowVerification]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = FlowKey(7);
		CHECK((Builder.BeginFunction(Function, Function, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = Imm32(1);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishRet(Builder);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
		CHECK(Image->bValidated);
		Image->Functions[0].Instructions[0].Opcode = asBC_PopPtr;
		Image->Functions[0].Instructions[0].Operands.Reset();
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::StackUnderflow));
		CHECK_FALSE((Image->bValidated));
	}
}
