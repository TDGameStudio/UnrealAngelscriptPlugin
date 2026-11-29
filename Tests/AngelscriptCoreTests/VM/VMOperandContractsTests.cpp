#include "TestHarness.h"
#include "as_bytecode_image_builder.h"
#include "as_bytecode_image_codec.h"
#include "as_bytecode_opcode.h"
#include "as_bytecode_verifier.h"
#include "frontend/Basic/as_stable_key.h"

namespace AngelscriptCoreTests_VM_VMOperandContractsTests
{
static asSStableKey OperandKey(uint8 Marker)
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

	static asSByteCodeOperand Imm64(int64 Value)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::ImmediateS64;
		Operand.Immediate = Value;
		return Operand;
	}

	static asSByteCodeOperand Local(int32 Offset)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Local;
		Operand.Immediate = Offset;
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

	static asSByteCodeOperand Slot(asEByteCodeOperandKind Kind, asUINT Index)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = Kind;
		Operand.Slot = Index;
		return Operand;
	}

	static TUniquePtr<asCByteCodeImage> FinishRet(asCByteCodeImageBuilder& Builder, int16 Pop = 0)
	{
		asSByteCodeOperand Ret = Imm16(Pop);
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return Image;
	}

	static TUniquePtr<asCByteCodeImage> MakeSetV4(asUINT FrameSize, asUINT ParameterSize, int32 Offset, int32 Value)
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = OperandKey(1);
		if (Builder.BeginFunction(Function, Function, FrameSize, ParameterSize) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand SetOps[2] = { Local(Offset), Imm32(Value) };
		if (Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return FinishRet(Builder, static_cast<int16>(ParameterSize));
	}

	static asEByteCodeImageStatus DecodeMutated(const asCByteCodeImage& Image, TUniquePtr<asCByteCodeImage>& OutDecoded)
	{
		TArray<uint8> Bytes;
		if (asCByteCodeImageCodec::Encode(Image, Bytes) != asEByteCodeImageStatus::Succeeded)
		{
			return asEByteCodeImageStatus::InvalidArgument;
		}
		return asCByteCodeImageCodec::Decode(Bytes, OutDecoded);
	}


	TEST_CASE("AngelscriptCore.VM.VMOperandContracts.AssignedOpcodesHaveDescriptorsOrStrRejects", "[VM][VMOperandContracts]")
	{
		int32 Described = 0;
		for (int32 Value = 0; Value <= asBC_MAXBYTECODE; ++Value)
		{
			const asEBCInstr Opcode = static_cast<asEBCInstr>(Value);
			asSByteCodeOpcodeInfo Info;
			if (Opcode == asBC_STR)
			{
				CHECK_FALSE(asByteCodeOpcodeIsExecutable(Opcode));
				CHECK_FALSE(asByteCodeOpcodeGetInfo(Opcode, Info));
				continue;
			}
			CHECK(asByteCodeOpcodeGetInfo(Opcode, Info));
			CHECK(asByteCodeOpcodeIsExecutable(Opcode));
			CHECK((Info.Opcode) == (Opcode));
			CHECK(Info.Control != asEByteCodeControlKind::None);
			CHECK(Info.OperandCount <= 3u);
			for (asUINT Index = 0; Index < Info.OperandCount; ++Index)
			{
				CHECK((Info.OperandInfo[Index].Kind) == (Info.Operands[Index]));
			}
			++Described;
		}
		CHECK((Described) == (static_cast<int32>(asBC_MAXBYTECODE)));

		asSByteCodeOpcodeInfo JumpInfo;
		CHECK(asByteCodeOpcodeGetInfo(asBC_JMP, JumpInfo));
		CHECK((JumpInfo.Control) == (asEByteCodeControlKind::Jump));
		CHECK((JumpInfo.Operands[0]) == (asEByteCodeOperandKind::Label));
		CHECK((JumpInfo.OperandInfo[0].SignedWidth) == (static_cast<int8>(4)));

		asSByteCodeOpcodeInfo SetInfo;
		CHECK(asByteCodeOpcodeGetInfo(asBC_SetV4, SetInfo));
		CHECK((SetInfo.Operands[0]) == (asEByteCodeOperandKind::Local));
		CHECK((SetInfo.OperandInfo[0].StorageWidth) == (static_cast<uint8>(4)));
		CHECK((SetInfo.OperandInfo[0].WriteWidth) == (static_cast<uint8>(4)));
		CHECK((SetInfo.Operands[1]) == (asEByteCodeOperandKind::ImmediateS32));
		CHECK((SetInfo.OperandInfo[1].SignedWidth) == (static_cast<int8>(4)));
	}

	TEST_CASE("AngelscriptCore.VM.VMOperandContracts.ReservedAndPseudoOpcodesReject", "[VM][VMOperandContracts]")
	{
		asSByteCodeOpcodeInfo Info;
		for (int32 Value = static_cast<int32>(asBC_MAXBYTECODE) + 1; Value <= 250; ++Value)
		{
			const asEBCInstr Opcode = static_cast<asEBCInstr>(Value);
			CHECK_FALSE(asByteCodeOpcodeIsExecutable(Opcode));
			CHECK_FALSE(asByteCodeOpcodeGetInfo(Opcode, Info));
		}
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_VarDecl, Info));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_Block, Info));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_ObjInfo, Info));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_LINE, Info));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_LABEL, Info));
	}

	TEST_CASE("AngelscriptCore.VM.VMOperandContracts.JmpImmediateS32RejectsWrongTagDirectAndDecoded", "[VM][VMOperandContracts]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = OperandKey(2);
		CHECK((Builder.BeginFunction(Function, Function, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Done = Builder.NewLabel();
		asSByteCodeOperand Jump = LabelAt(Done);
		CHECK((Builder.Emit(asBC_JMP, MakeArrayView(&Jump, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishRet(Builder);
		REQUIRE((Image.Get()) != nullptr);
		Image->Functions[0].Instructions[0].Operands[0] = Imm32(99);
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::InvalidOperand));
		CHECK(Function == Fault.FunctionKey);
		CHECK((Fault.InstructionIndex) == (0));
		CHECK((Fault.OperandIndex) == (0));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asEByteCodeImageStatus::Succeeded) != (DecodeMutated(*Image, Decoded)));
		CHECK((Decoded.Get()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMOperandContracts.SetV4MinLocalRejectsFrameRangeDirectAndDecoded", "[VM][VMOperandContracts]")
	{
		TUniquePtr<asCByteCodeImage> Image = MakeSetV4(4, 0, -32768, 7);
		REQUIRE((Image.Get()) != nullptr);
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::InvalidFrame));
		CHECK((Fault.InstructionIndex) == (0));
		CHECK((Fault.OperandIndex) == (0));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asEByteCodeImageStatus::Succeeded) != (DecodeMutated(*Image, Decoded)));
		CHECK((Decoded.Get()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMOperandContracts.ImmediateWidthSlotRoleAndStringRejects", "[VM][VMOperandContracts]")
	{
		TUniquePtr<asCByteCodeImage> Wide = MakeSetV4(4, 0, 1, 7);
		REQUIRE((Wide.Get()) != nullptr);
		Wide->Functions[0].Instructions[1].Operands[0].Immediate = 40000;
		CHECK((asCByteCodeVerifier::Verify(*Wide)) == (asEByteCodeVerifyStatus::InvalidOperand));

		TUniquePtr<asCByteCodeImage> CallImage = MakeSetV4(4, 0, 1, 7);
		asSByteCodeRequirement TypeReq;
		TypeReq.Role = asEByteCodeRequirementRole::Type;
		TypeReq.Key = OperandKey(9);
		CallImage->Requirements.Add(TypeReq);
		CallImage->Functions[0].Instructions[0].Opcode = asBC_CALL;
		CallImage->Functions[0].Instructions[0].Operands = { Slot(asEByteCodeOperandKind::TypeSlot, 0) };
		CHECK((asCByteCodeVerifier::Verify(*CallImage)) == (asEByteCodeVerifyStatus::InvalidOperand));

		TUniquePtr<asCByteCodeImage> GlobalImage = MakeSetV4(4, 0, 1, 7);
		GlobalImage->Functions[0].Instructions[0].Opcode = asBC_PGA;
		GlobalImage->Functions[0].Instructions[0].Operands = { Slot(asEByteCodeOperandKind::FunctionSlot, 0) };
		CHECK((asCByteCodeVerifier::Verify(*GlobalImage)) == (asEByteCodeVerifyStatus::InvalidOperand));

		TUniquePtr<asCByteCodeImage> PropertyImage = MakeSetV4(4, 0, 1, 7);
		PropertyImage->Functions[0].Instructions[0].Opcode = asBC_ALLOC;
		PropertyImage->Functions[0].Instructions[0].Operands.Reset();
		PropertyImage->Functions[0].Instructions[0].Operands.Add(Slot(asEByteCodeOperandKind::PropertySlot, 0));
		PropertyImage->Functions[0].Instructions[0].Operands.Add(Imm32(0));
		CHECK((asCByteCodeVerifier::Verify(*PropertyImage)) == (asEByteCodeVerifyStatus::InvalidOperand));

		TUniquePtr<asCByteCodeImage> StringImage = MakeSetV4(4, 0, 1, 7);
		StringImage->Functions[0].Instructions[0].Operands[1] = Slot(asEByteCodeOperandKind::StringSlot, 99);
		CHECK((asCByteCodeVerifier::Verify(*StringImage)) == (asEByteCodeVerifyStatus::InvalidOperand));
	}

	TEST_CASE("AngelscriptCore.VM.VMOperandContracts.FrameSpanAlignmentCrossingAndZeroSizeRejects", "[VM][VMOperandContracts]")
	{
		TUniquePtr<asCByteCodeImage> PastEnd = MakeSetV4(4, 0, 5, 7);
		CHECK((asCByteCodeVerifier::Verify(*PastEnd)) == (asEByteCodeVerifyStatus::InvalidFrame));

		TUniquePtr<asCByteCodeImage> Zero = MakeSetV4(0, 0, 0, 7);
		CHECK((asCByteCodeVerifier::Verify(*Zero)) == (asEByteCodeVerifyStatus::InvalidFrame));

		TUniquePtr<asCByteCodeImage> MaxOffset = MakeSetV4(4, 0, 32767, 7);
		CHECK((asCByteCodeVerifier::Verify(*MaxOffset)) == (asEByteCodeVerifyStatus::InvalidFrame));

		asCByteCodeImageBuilder CrossBuilder;
		const asSStableKey CrossKey = OperandKey(3);
		CHECK((CrossBuilder.BeginFunction(CrossKey, CrossKey, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Set8[2] = { Local(1), Imm64(7) };
		CHECK((CrossBuilder.Emit(asBC_SetV8, MakeArrayView(Set8, 2))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Crossing = FinishRet(CrossBuilder);
		REQUIRE((Crossing.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Crossing)) == (asEByteCodeVerifyStatus::InvalidFrame));

		asCByteCodeImageBuilder OverflowBuilder;
		const asSStableKey OverflowKey = OperandKey(4);
		CHECK((OverflowBuilder.BeginFunction(OverflowKey, OverflowKey, 40000, 40000)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand OverflowOps[2] = { Local(-32768), Imm64(1) };
		CHECK((OverflowBuilder.Emit(asBC_SetV8, MakeArrayView(OverflowOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Overflow = FinishRet(OverflowBuilder);
		REQUIRE((Overflow.Get()) != nullptr);
		CHECK((asCByteCodeVerifier::Verify(*Overflow)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMOperandContracts.ValidNegativeParameterAndInRangeLocalPass", "[VM][VMOperandContracts]")
	{
		TUniquePtr<asCByteCodeImage> LocalOk = MakeSetV4(4, 0, 1, 7);
		CHECK((asCByteCodeVerifier::Verify(*LocalOk)) == (asEByteCodeVerifyStatus::Succeeded));
		CHECK((LocalOk->Functions[0].FrameSize) == (4u));

		TUniquePtr<asCByteCodeImage> ArgOk = MakeSetV4(4, 2, -1, 7);
		CHECK((asCByteCodeVerifier::Verify(*ArgOk)) == (asEByteCodeVerifyStatus::Succeeded));

		asCByteCodeImageBuilder JumpBuilder;
		const asSStableKey JumpKey = OperandKey(5);
		CHECK((JumpBuilder.BeginFunction(JumpKey, JumpKey, 0, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Done = JumpBuilder.NewLabel();
		asSByteCodeOperand Jump = LabelAt(Done);
		CHECK((JumpBuilder.Emit(asBC_JMP, MakeArrayView(&Jump, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((JumpBuilder.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> JumpOk = FinishRet(JumpBuilder);
		CHECK((asCByteCodeVerifier::Verify(*JumpOk)) == (asEByteCodeVerifyStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.VM.VMOperandContracts.FrameCleanupSourceCapturedAndInvalidResultRegionRejects", "[VM][VMOperandContracts]")
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = OperandKey(6);
		CHECK((Builder.BeginFunction(Function, Function, 4, 2)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.ParameterDwords = 2;
		Frame.ResultDwords = 1;
		Frame.ResultOffset = 1;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeRequirement TypeReq;
		TypeReq.Role = asEByteCodeRequirementRole::Type;
		TypeReq.Key = OperandKey(9);
		TypeReq.Name = TEXT("T");
		asUINT TypeSlot = 0;
		CHECK((Builder.AddRequirement(TypeReq, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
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
		asSByteCodeCleanupAction Cleanup;
		Cleanup.Kind = asEByteCodeCleanupKind::DestroyObject;
		Cleanup.Path = asEByteCodeCleanupPath::Exception;
		Cleanup.InstructionIndex = 1;
		Cleanup.FrameOffset = 2;
		Cleanup.TypeSlot = TypeSlot;
		CHECK((Builder.AddCleanupAction(Cleanup)) == (asEByteCodeImageStatus::Succeeded));
		Cleanup.Path = asEByteCodeCleanupPath::Normal;
		Cleanup.InstructionIndex = 2;
		CHECK((Builder.AddCleanupAction(Cleanup)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeSourceRecord Source;
		Source.InstructionIndex = 0;
		Source.Line = 12;
		Source.Column = 4;
		CHECK((Builder.AddSourceRecord(Source)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand SetOps[2] = { Local(1), Imm32(7) };
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = FinishRet(Builder, 2);
		REQUIRE((Image.Get()) != nullptr);
		CHECK((Image->Functions[0].Frame.LocalDwords) == (4u));
		CHECK((Image->Functions[0].Frame.ParameterDwords) == (2u));
		CHECK((Image->Functions[0].Frame.ResultDwords) == (1u));
		CHECK((Image->Functions[0].Cleanup.Num()) == (2));
		CHECK((Image->Functions[0].Source.Num()) == (1));
		CHECK((Image->Functions[0].Source[0].Line) == (12));
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));

		Image->Functions[0].Frame.ResultDwords = 2;
		Image->Functions[0].Frame.ResultOffset = 1;
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}
}
