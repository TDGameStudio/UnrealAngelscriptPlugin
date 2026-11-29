#include "TestHarness.h"
#include "as_bytecode_image_builder.h"
#include "as_bytecode_verifier.h"
#include "as_bytecode_image_codec.h"
#include "frontend/Basic/as_stable_key.h"

namespace AngelscriptCoreTests_VM_VMFlowAdmissionTests
{
static asSStableKey Key(uint8 Marker)
	{
		uint8 Bytes[32] = {};
		Bytes[0] = 0xAD;
		Bytes[1] = Marker;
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

	static asSByteCodeOperand Imm64(int64 Value)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::ImmediateS64;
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

	static asSByteCodeOperand FunctionSlot(asUINT Slot)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::FunctionSlot;
		Operand.Slot = Slot;
		return Operand;
	}


	static asSByteCodeRequirement VoidDoubleFunction(const asSStableKey& FunctionKey, const asSStableKey& DoubleUse)
	{
		asSByteCodeRequirement Requirement;
		Requirement.Role = asEByteCodeRequirementRole::Function;
		Requirement.Key = FunctionKey;
		Requirement.Name = TEXT("TakeDouble");
		asSByteCodeParameterContract Parameter;
		Parameter.TypeUse = DoubleUse;
		Parameter.PassingMode = 0;
		Parameter.StorageDwords = 2;
		Parameter.StorageKind = asEByteCodeStorageKind::Value;
		Requirement.Parameters.Add(Parameter);
		Requirement.ReturnTypeUse = Key(0x10);
		Requirement.ReturnStorageKind = asEByteCodeStorageKind::Void;
		return Requirement;
	}

	static asSByteCodeRequirement VoidInRefFunction(const asSStableKey& FunctionKey, const asSStableKey& IntUse)
	{
		asSByteCodeRequirement Requirement;
		Requirement.Role = asEByteCodeRequirementRole::Function;
		Requirement.Key = FunctionKey;
		Requirement.Name = TEXT("TakeInRef");
		asSByteCodeParameterContract Parameter;
		Parameter.TypeUse = IntUse;
		Parameter.PassingMode = 1;
		Parameter.StorageDwords = AS_PTR_SIZE;
		Parameter.StorageKind = asEByteCodeStorageKind::Address;
		Requirement.Parameters.Add(Parameter);
		Requirement.ReturnTypeUse = Key(0x11);
		Requirement.ReturnStorageKind = asEByteCodeStorageKind::Void;
		return Requirement;
	}

	static TUniquePtr<asCByteCodeImage> FinishImage(asCByteCodeImageBuilder& Builder)
	{
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return Image;
	}


	TEST_CASE("AngelscriptCore.VM.VMFlowAdmission.VoidDoubleCallWithOneDwordPushRejects", "[VM][VMFlowAdmission]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey DoubleUse = Key(0x21);
		const asSStableKey Callee = Key(0x22);
		const asSStableKey Run = Key(0x23);
		asUINT CalleeSlot = 0;
		CHECK((Builder.AddRequirement(VoidDoubleFunction(Callee, DoubleUse), CalleeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run, Run, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = Imm32(1);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = FunctionSlot(CalleeSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::StackUnderflow));
		CHECK((Fault.InstructionIndex) == (1));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowAdmission.VoidDoubleCallWithPshC8SucceedsAndBalancedLoopSucceeds", "[VM][VMFlowAdmission]")
	{
		asCByteCodeImageBuilder Linear;
		const asSStableKey DoubleUse = Key(0x24);
		const asSStableKey Callee = Key(0x25);
		const asSStableKey Run = Key(0x26);
		asUINT CalleeSlot = 0;
		CHECK((Linear.AddRequirement(VoidDoubleFunction(Callee, DoubleUse), CalleeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Linear.BeginFunction(Run, Run, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Wide = Imm64(0);
		CHECK((Linear.Emit(asBC_PshC8, MakeArrayView(&Wide, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = FunctionSlot(CalleeSlot);
		CHECK((Linear.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Linear.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> LinearImage = FinishImage(Linear);
		REQUIRE((LinearImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*LinearImage)) == (asEByteCodeVerifyStatus::Succeeded));

		asCByteCodeImageBuilder Loop;
		const asSStableKey LoopFn = Key(0x27);
		asUINT LoopCallee = 0;
		CHECK((Loop.AddRequirement(VoidDoubleFunction(Callee, DoubleUse), LoopCallee)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Loop.BeginFunction(LoopFn, LoopFn, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT LoopTop = Loop.NewLabel();
		CHECK((Loop.BindLabel(LoopTop)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Loop.Emit(asBC_PshC8, MakeArrayView(&Wide, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand LoopCall = FunctionSlot(LoopCallee);
		CHECK((Loop.Emit(asBC_CALLSYS, MakeArrayView(&LoopCall, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Back = LabelAt(LoopTop);
		CHECK((Loop.Emit(asBC_JMP, MakeArrayView(&Back, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> LoopImage = FinishImage(Loop);
		REQUIRE((LoopImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*LoopImage)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowAdmission.InRefCallWithOneDwordPushRejects", "[VM][VMFlowAdmission]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey IntUse = Key(0x28);
		const asSStableKey Callee = Key(0x29);
		const asSStableKey Run = Key(0x2A);
		asUINT CalleeSlot = 0;
		CHECK((Builder.AddRequirement(VoidInRefFunction(Callee, IntUse), CalleeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run, Run, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = Imm32(1);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = FunctionSlot(CalleeSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::StackUnderflow));
		CHECK((Fault.InstructionIndex) == (1));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowAdmission.FinalConditionalFallthroughRejectsAndFinalJumpSucceeds", "[VM][VMFlowAdmission]")
	{
		asCByteCodeImageBuilder Conditional;
		const asSStableKey CondFn = Key(0x2B);
		CHECK((Conditional.BeginFunction(CondFn, CondFn, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT CondStart = Conditional.NewLabel();
		CHECK((Conditional.BindLabel(CondStart)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Acc = {};
		Acc.Kind = asEByteCodeOperandKind::Local;
		Acc.Immediate = 1;
		asSByteCodeOperand SetOps[2] = {Acc, Imm32(1)};
		CHECK((Conditional.Emit(asBC_SetV4, MakeArrayView(SetOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Conditional.Emit(asBC_CpyVtoR4, MakeArrayView(&Acc, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Target = LabelAt(CondStart);
		CHECK((Conditional.Emit(asBC_JZ, MakeArrayView(&Target, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> CondImage = FinishImage(Conditional);
		REQUIRE((CondImage.Get()) != nullptr);
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*CondImage);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::InvalidJump));
		CHECK((Fault.InstructionIndex) == (2));
		TArray<uint8> CondBytes;
		TUniquePtr<asCByteCodeImage> CondDecoded;
		CHECK((asCByteCodeImageCodec::Encode(*CondImage, CondBytes)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((asCByteCodeImageCodec::Decode(CondBytes, CondDecoded)) == (asEByteCodeImageStatus::InvalidOperand));

		asCByteCodeImageBuilder Jump;
		const asSStableKey JumpFn = Key(0x2C);
		CHECK((Jump.BeginFunction(JumpFn, JumpFn, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT JumpStart = Jump.NewLabel();
		CHECK((Jump.BindLabel(JumpStart)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Back = LabelAt(JumpStart);
		CHECK((Jump.Emit(asBC_JMP, MakeArrayView(&Back, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> JumpImage = FinishImage(Jump);
		REQUIRE((JumpImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*JumpImage)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowAdmission.FinalJnzDecodedFallthroughRejectsAndBackwardJumpPasses", "[VM][VMFlowAdmission]")
	{
		asCByteCodeImageBuilder Builder;
		const auto Function = Key(0x33);
		CHECK((Builder.BeginFunction(Function, Function, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		const auto Start = Builder.NewLabel();
		CHECK((Builder.BindLabel(Start)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Local;
		Local.Kind = asEByteCodeOperandKind::Local; Local.Immediate = 1;
		asSByteCodeOperand Set[2] = {Local, Imm32(1)};
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(Set, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Local, 1))) == (asEByteCodeImageStatus::Succeeded));
		auto Target = LabelAt(Start);
		CHECK((Builder.Emit(asBC_JNZ, MakeArrayView(&Target, 1))) == (asEByteCodeImageStatus::Succeeded));
		auto Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		const auto Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::InvalidJump));
		CHECK((Fault.InstructionIndex) == (2));
		TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::InvalidOperand));
		Image->Functions[0].Instructions.Last().Opcode = asBC_JMP;
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowAdmission.LiveSlotWithoutNormalCleanupRejects", "[VM][VMFlowAdmission]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = Key(0x2D);
		asSByteCodeRequirement TypeReq;
		TypeReq.Role = asEByteCodeRequirementRole::Type;
		TypeReq.Key = Key(0x40);
		asUINT TypeSlot = 0;
		CHECK((Builder.AddRequirement(TypeReq, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function, Function, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishImage(Builder);
		REQUIRE((Image.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowAdmission.ExclusiveBranchNormalDestroysSucceedAndSamePathDuplicatesReject", "[VM][VMFlowAdmission]")
	{
		asCByteCodeImageBuilder Exclusive;
		const asSStableKey Function = Key(0x2E);
		asSByteCodeRequirement TypeReq;
		TypeReq.Role = asEByteCodeRequirementRole::Type;
		TypeReq.Key = Key(0x41);
		asUINT TypeSlot = 0;
		CHECK((Exclusive.AddRequirement(TypeReq, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Exclusive.BeginFunction(Function, Function, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((Exclusive.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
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
		CHECK((Exclusive.Emit(asBC_PSF, MakeArrayView(&ObjectLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Exclusive.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction ThenDestroy;
		ThenDestroy.Kind = asEByteCodeCleanupKind::DestroyObject;
		ThenDestroy.Path = asEByteCodeCleanupPath::Normal;
		ThenDestroy.FrameOffset = 2;
		ThenDestroy.TypeSlot = TypeSlot;
		ThenDestroy.InstructionIndex = 3;
		asSByteCodeCleanupAction ElseDestroy = ThenDestroy;
		ElseDestroy.InstructionIndex = 5;
		CHECK((Exclusive.AddCleanupAction(ThenDestroy)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Exclusive.AddCleanupAction(ElseDestroy)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Initialized = ThenDestroy;
		Initialized.Path = asEByteCodeCleanupPath::Exception;
		Initialized.InstructionIndex = 1;
		CHECK((Exclusive.AddCleanupAction(Initialized)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Else = Exclusive.NewLabel();
		const asUINT Done = Exclusive.NewLabel();
		asSByteCodeOperand ElseOp = LabelAt(Else);
		CHECK((Exclusive.Emit(asBC_JZ, MakeArrayView(&ElseOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Exclusive.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand DoneOp = LabelAt(Done);
		CHECK((Exclusive.Emit(asBC_JMP, MakeArrayView(&DoneOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Exclusive.BindLabel(Else)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Exclusive.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Exclusive.Emit(asBC_JMP, MakeArrayView(&DoneOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Exclusive.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Exclusive.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> ExclusiveImage = FinishImage(Exclusive);
		REQUIRE((ExclusiveImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*ExclusiveImage)) == (asEByteCodeVerifyStatus::Succeeded));

		asCByteCodeImageBuilder Duplicate;
		const asSStableKey DupFn = Key(0x2F);
		asUINT DupType = 0;
		CHECK((Duplicate.AddRequirement(TypeReq, DupType)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Duplicate.BeginFunction(DupFn, DupFn, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Duplicate.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction First = ThenDestroy;
		First.InstructionIndex = 0;
		asSByteCodeCleanupAction Second = First;
		CHECK((Duplicate.AddCleanupAction(First)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Duplicate.AddCleanupAction(Second)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Duplicate.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> DupImage = FinishImage(Duplicate);
		REQUIRE((DupImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*DupImage)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMFlowAdmission.ResultSpanBeyondFrameAndOverflowReject", "[VM][VMFlowAdmission]")
	{
		asCByteCodeImageBuilder Over;
		const asSStableKey OverFn = Key(0x30);
		CHECK((Over.BeginFunction(OverFn, OverFn, 64, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor OverFrame;
		OverFrame.LocalDwords = 64;
		OverFrame.ResultDwords = 65;
		OverFrame.ResultOffset = 65;
		CHECK((Over.SetFrameDescriptor(OverFrame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Over.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> OverImage = FinishImage(Over);
		REQUIRE((OverImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*OverImage)) == (asEByteCodeVerifyStatus::InvalidFrame));

		asCByteCodeImageBuilder Fit;
		const asSStableKey FitFn = Key(0x31);
		CHECK((Fit.BeginFunction(FitFn, FitFn, 65, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor FitFrame;
		FitFrame.LocalDwords = 65;
		FitFrame.ResultDwords = 65;
		FitFrame.ResultOffset = 65;
		CHECK((Fit.SetFrameDescriptor(FitFrame)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Fit.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> FitImage = FinishImage(Fit);
		REQUIRE((FitImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*FitImage)) == (asEByteCodeVerifyStatus::Succeeded));

		asCByteCodeImageBuilder Huge;
		const asSStableKey HugeFn = Key(0x32);
		CHECK((Huge.BeginFunction(HugeFn, HugeFn, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor HugeFrame;
		HugeFrame.LocalDwords = 4;
		HugeFrame.ResultDwords = 0x40000000u;
		HugeFrame.ResultOffset = 0;
		CHECK((Huge.SetFrameDescriptor(HugeFrame)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Huge.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> HugeImage = FinishImage(Huge);
		REQUIRE((HugeImage.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*HugeImage)) == (asEByteCodeVerifyStatus::InvalidFrame));
		for (asCByteCodeImage* Candidate : {OverImage.Get(), FitImage.Get(), HugeImage.Get()})
		{
			TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
			CHECK((asCByteCodeImageCodec::Encode(*Candidate, Bytes)) == (asEByteCodeImageStatus::Succeeded));
			const auto Expected = Candidate == FitImage.Get() ? asEByteCodeImageStatus::Succeeded : asEByteCodeImageStatus::InvalidOperand;
			CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (Expected));
			if (Decoded)
			{
				CHECK((Decoded->Functions[0].Frame.ResultDwords) == (65u));
				CHECK((Decoded->Functions[0].Frame.ResultOffset) == (65));
			}
		}
	}
}
