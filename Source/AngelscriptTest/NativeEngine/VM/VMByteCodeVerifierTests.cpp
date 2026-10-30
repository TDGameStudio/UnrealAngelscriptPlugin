#include "CQTest.h"
#include "as_bytecode_image_builder.h"
#include "as_bytecode_image_codec.h"
#include "as_bytecode_verifier.h"
#include "frontend/Basic/as_stable_key.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

TEST_CLASS_WITH_FLAGS(VMByteCodeVerifier, "Angelscript.UnitTest.NativeEngine.VM",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static asSStableKey Key(uint8 Marker)
	{
		uint8 Bytes[32] = {};
		Bytes[0] = Marker;
		asSStableKey Result;
		asSStableKey::TryCreate(MakeArrayView(Bytes, 32), Result);
		return Result;
	}
	static TUniquePtr<asCByteCodeImage> ConstantReturn()
	{
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = Key(1);
		Builder.BeginFunction(Function, Function, 0, 0);
		asSByteCodeOperand Push;
		Push.Kind = asEByteCodeOperandKind::ImmediateS32;
		Push.Immediate = 7;
		Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1));
		asSByteCodeOperand Ret;
		Ret.Kind = asEByteCodeOperandKind::ImmediateS16;
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
		TUniquePtr<asCByteCodeImage> Image;
		Builder.Finish(Image);
		return Image;
	}

    static TUniquePtr<asCByteCodeImage> ConstructorCursorImage()
    {
        asCByteCodeImageBuilder Builder;
        asSByteCodeRequirement Type; Type.Role=asEByteCodeRequirementRole::Type; Type.Key=Key(9);
        asUINT TypeSlot=0; if(Builder.AddRequirement(Type,TypeSlot)!=asEByteCodeImageStatus::Succeeded) return nullptr;
        asSByteCodeRequirement Constructor;
        Constructor.Role=asEByteCodeRequirementRole::Function; Constructor.Key=Key(1); Constructor.OwnerKey=Type.Key;
        Constructor.CallableTraits=32u; Constructor.ReturnStorageKind=asEByteCodeStorageKind::Void;
        Constructor.ReferencedKeys.Add(Type.Key);
        asUINT ConstructorSlot=0;
        if(Builder.AddRequirement(Constructor,ConstructorSlot)!=asEByteCodeImageStatus::Succeeded
            ||Builder.BeginFunction(Constructor.Key,Constructor.Key,8,AS_PTR_SIZE)!=asEByteCodeImageStatus::Succeeded) return nullptr;
        asSByteCodeOperand Set[2]; Set[0].Kind=asEByteCodeOperandKind::Local; Set[0].Immediate=4;
        Set[1].Kind=asEByteCodeOperandKind::ImmediateS32; Set[1].Immediate=1;
        if(Builder.Emit(asBC_SetV4,MakeArrayView(Set))!=asEByteCodeImageStatus::Succeeded) return nullptr;
        asSByteCodeCleanupAction Cursor;
        Cursor.Kind=asEByteCodeCleanupKind::ValueConstructorMembers; Cursor.Path=asEByteCodeCleanupPath::Exception;
        Cursor.FrameOffset=4; Cursor.TypeSlot=TypeSlot; Cursor.InstructionIndex=0;
        if(Builder.AddCleanupAction(Cursor)!=asEByteCodeImageStatus::Succeeded) return nullptr;
        Set[1].Immediate=0;
        if(Builder.Emit(asBC_SetV4,MakeArrayView(Set))!=asEByteCodeImageStatus::Succeeded) return nullptr;
        asSByteCodeOperand Receiver; Receiver.Kind=asEByteCodeOperandKind::Local;
        asSByteCodeOperand Owner; Owner.Kind=asEByteCodeOperandKind::TypeSlot; Owner.Slot=TypeSlot;
        asSByteCodeOperand Return; Return.Kind=asEByteCodeOperandKind::ImmediateS16; Return.Immediate=AS_PTR_SIZE;
        if(Builder.Emit(asBC_PshVPtr,MakeArrayView(&Receiver,1))!=asEByteCodeImageStatus::Succeeded
            ||Builder.Emit(asBC_FinConstruct,MakeArrayView(&Owner,1))!=asEByteCodeImageStatus::Succeeded
            ||Builder.Emit(asBC_RET,MakeArrayView(&Return,1))!=asEByteCodeImageStatus::Succeeded
            ||Builder.EndFunction()!=asEByteCodeImageStatus::Succeeded) return nullptr;
        TUniquePtr<asCByteCodeImage> Image;
        return Builder.Finish(Image)==asEByteCodeImageStatus::Succeeded?MoveTemp(Image):nullptr;
    }
public:
    TEST_METHOD(ValueConstructorCursorRoundTripsAndRejectsWrongOwnersAndFrames)
    {
        auto Image=ConstructorCursorImage(); ASSERT_THAT(IsNotNull(Image.Get()));
        ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::Succeeded,asCByteCodeVerifier::Verify(*Image)));
        TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,asCByteCodeImageCodec::Encode(*Image,Bytes)));
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,asCByteCodeImageCodec::Decode(Bytes,Decoded)));
        ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::Succeeded,asCByteCodeVerifier::Verify(*Decoded)));
        Decoded->Requirements[1].CallableTraits=0;
        ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::InvalidFrame,asCByteCodeVerifier::Verify(*Decoded)));
        Decoded->Requirements[1].CallableTraits=32u;
        Decoded->Functions[0].Cleanup[0].FrameOffset=0;
        ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::InvalidFrame,asCByteCodeVerifier::Verify(*Decoded)));
        Decoded->Functions[0].Cleanup[0].FrameOffset=4;
        Decoded->Functions[0].Cleanup[0].TypeSlot=1;
        ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::MissingRequirement,asCByteCodeVerifier::Verify(*Decoded)));
    }
	TEST_METHOD(ValidConstantAndLoopPass)
	{
		TUniquePtr<asCByteCodeImage> Image = ConstantReturn();
		ASSERT_THAT(IsNotNull(Image.Get()));
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::Succeeded, asCByteCodeVerifier::Verify(*Image)));
		asCByteCodeImageBuilder Builder;
		const asSStableKey Function = Key(2);
		Builder.BeginFunction(Function, Function, 0, 0);
		const asUINT Done = Builder.NewLabel();
		asSByteCodeOperand Jump;
		Jump.Kind = asEByteCodeOperandKind::Label;
		Jump.Label = Done;
		Builder.Emit(asBC_JMP, MakeArrayView(&Jump, 1));
		Builder.BindLabel(Done);
		asSByteCodeOperand Ret;
		Ret.Kind = asEByteCodeOperandKind::ImmediateS16;
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
		TUniquePtr<asCByteCodeImage> Loop;
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Builder.Finish(Loop)));
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::Succeeded, asCByteCodeVerifier::Verify(*Loop)));
	}

	TEST_METHOD(RejectsRetiredReservedAndMissingClosure)
	{
		TUniquePtr<asCByteCodeImage> Image = ConstantReturn();
		Image->Functions[0].Instructions[0].Opcode = asBC_STR;
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::UnknownOpcode, asCByteCodeVerifier::Verify(*Image)));
		Image = ConstantReturn();
		Image->Functions[0].Instructions[0].Opcode = static_cast<asEBCInstr>(static_cast<int32>(asBC_MAXBYTECODE) + 1);
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::UnknownOpcode, asCByteCodeVerifier::Verify(*Image)));
		Image = ConstantReturn();
		Image->Functions[0].Instructions[0].Opcode = asBC_LABEL;
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::UnknownOpcode, asCByteCodeVerifier::Verify(*Image)));
		Image = ConstantReturn();
		asSByteCodeRequirement Root;
		Root.Role = asEByteCodeRequirementRole::Type;
		Root.Key = Key(9);
		asSByteCodeRequirement Missing;
		Missing.Key = Key(10);
		Root.ReferencedKeys.Add(Missing.Key);
		Image->Requirements.Add(Root);
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::CorruptClosure, asCByteCodeVerifier::Verify(*Image)));
	}

	TEST_METHOD(RejectsOutOfRangeJump)
	{
		TUniquePtr<asCByteCodeImage> Image = ConstantReturn();
		asSByteCodeOperand Jump;
		Jump.Kind = asEByteCodeOperandKind::Label;
		Jump.Immediate = 99;
		asSByteCodeInstruction Instruction;
		Instruction.Opcode = asBC_JMP;
		Instruction.Operands.Add(Jump);
		Image->Functions[0].Instructions.Insert(MoveTemp(Instruction), 0);
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::InvalidJump, asCByteCodeVerifier::Verify(*Image)));
	}
};

#endif
