#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_verifier.h"
#include "as_generic.h"

namespace AngelscriptCoreTests_VM_VMCallAdmissionTests
{
static asCScriptFunction* DefineCallee(FDetachedDefinitionFixture& Fixture, eTokenType Token, asDWORD Mode = asTM_NONE)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = "value";
		Parameter.Type = Fixture.Set->Primitive(Token);
		Parameter.Flags = Mode;
		if (Mode != asTM_NONE) Parameter.Type.MakeReference(true);
		return Fixture.DefineFunction(TEXT("Take"), TEXT(""), asFUNC_SYSTEM,
			Fixture.Set->Primitive(ttVoid), MakeArrayView(&Parameter, 1));
	}

	static TUniquePtr<asCByteCodeImage> CallImage(asCScriptFunction& Callee, asCScriptFunction& Run,
		asEBCInstr PushOpcode, asSByteCodeOperand Push, bool bLoop = false)
	{
		asCByteCodeImageBuilder Builder;
		asUINT CalleeSlot = 0, RunSlot = 0;
		if (Builder.AddFunctionRequirement(Callee, CalleeSlot) != asEByteCodeImageStatus::Succeeded
			|| Builder.AddFunctionRequirement(Run, RunSlot) != asEByteCodeImageStatus::Succeeded
			|| Builder.BeginFunction(Run.GetStableKey(), Run.GetStableKey(), 8, 0) != asEByteCodeImageStatus::Succeeded)
			return nullptr;
		const asUINT Start = Builder.NewLabel();
		if (Builder.BindLabel(Start) != asEByteCodeImageStatus::Succeeded
			|| Builder.Emit(PushOpcode, MakeArrayView(&Push, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, CalleeSlot);
		if (Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		asSByteCodeOperand End = ByteImm16(0);
		if (bLoop)
		{
			End.Kind = asEByteCodeOperandKind::Label;
			End.Label = Start;
			End.Immediate = Start;
		}
		if (Builder.Emit(bLoop ? asBC_JMP : asBC_RET, MakeArrayView(&End, 1)) != asEByteCodeImageStatus::Succeeded
			|| Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return Image;
	}

	static asSByteCodeRequirement* FindRequirement(asCByteCodeImage& Image, const asSStableKey& Key)
	{
		for (auto& Requirement : Image.Requirements) if (Requirement.Key == Key) return &Requirement;
		return nullptr;
	}

	static void TwiceDouble(asIScriptGeneric* Generic)
	{
		Generic->SetReturnDouble(2.0 * Generic->GetArgDouble(0));
	}


	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.RealDoubleAndInt64RejectOneDwordArguments", "[VM][VMCallAdmission]")
	{
		for (eTokenType Token : {ttDouble, ttInt64})
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Callee = DefineCallee(Fixture, Token);
			asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
			REQUIRE((Callee) != nullptr);
			CHECK(Fixture.FinalizeAndFreeze());
			TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, asBC_PshC4, ByteImm32(1));
			REQUIRE((Image.Get()) != nullptr);
			const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
			CHECK((Fault.Status) == (asEByteCodeVerifyStatus::StackUnderflow));
			CHECK((Fault.InstructionIndex) == (1));
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.RealWideCallsBalanceLoopAndDecode", "[VM][VMCallAdmission]")
	{
		for (eTokenType Token : {ttDouble, ttInt64})
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Callee = DefineCallee(Fixture, Token);
			asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
			CHECK(Fixture.FinalizeAndFreeze());
			TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, asBC_PshC8, ByteImm64(0), true);
			REQUIRE((Image.Get()) != nullptr);
			CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
			TArray<uint8> Bytes;
			CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Decoded;
			CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((asCByteCodeVerifier::Verify(*Decoded)) == (asEByteCodeVerifyStatus::Succeeded));
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.ReferenceModesRejectScalarBitsOfPointerWidth", "[VM][VMCallAdmission]")
	{
		for (asDWORD Mode : {asDWORD(asTM_INREF), asDWORD(asTM_OUTREF), asDWORD(asTM_INOUTREF)})
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Callee = DefineCallee(Fixture, ttInt, Mode);
			asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
			CHECK(Fixture.FinalizeAndFreeze());
			TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, asBC_PshC8, ByteImm64(123));
			REQUIRE((Image.Get()) != nullptr);
			CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidOperand));
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.ReferenceModesAcceptLocalAddressAndPointerLoad", "[VM][VMCallAdmission]")
	{
		for (asDWORD Mode : {asDWORD(asTM_INREF), asDWORD(asTM_OUTREF), asDWORD(asTM_INOUTREF)})
		{
			for (asEBCInstr Push : {asBC_PSF, asBC_PshVPtr})
			{
				FDetachedDefinitionFixture Fixture;
				asCScriptFunction* Callee = DefineCallee(Fixture, ttInt, Mode);
				asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
				CHECK(Fixture.FinalizeAndFreeze());
				TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, Push, ByteLocal(2), true);
				REQUIRE((Image.Get()) != nullptr);
				CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
			}
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.UnknownZeroAndOversizedStorageReject", "[VM][VMCallAdmission]")
	{
		for (asUINT Width : {0u, 0x7fffffffu})
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Callee = DefineCallee(Fixture, ttDouble);
			asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
			CHECK(Fixture.FinalizeAndFreeze());
			TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, asBC_PshC8, ByteImm64(0));
			REQUIRE((Image.Get()) != nullptr);
			asSByteCodeRequirement* Requirement = FindRequirement(*Image, Callee->GetStableKey());
			REQUIRE((Requirement) != nullptr);
			Requirement->Parameters[0].StorageDwords = Width;
			Requirement->Parameters[0].StorageKind = asEByteCodeStorageKind::Value;
			asEncodeByteCodeRequirementContract(*Requirement, Requirement->ContractWitness);
			CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidOperand));
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.TamperedWidthCannotAuthenticateAtTarget", "[VM][VMCallAdmission]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Callee = DefineCallee(Fixture, ttDouble);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
		CHECK(Fixture.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, asBC_PshC4, ByteImm32(0));
		REQUIRE((Image.Get()) != nullptr);
		asSByteCodeRequirement* Requirement = FindRequirement(*Image, Callee->GetStableKey());
		REQUIRE((Requirement) != nullptr);
		Requirement->Parameters[0].StorageDwords = 1;
		Requirement->Parameters[0].StorageKind = asEByteCodeStorageKind::Value;
		asEncodeByteCodeRequirementContract(*Requirement, Requirement->ContractWitness);
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Callee->GetStableKey(), asFUNCTION(TwiceDouble), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		const asEByteCodeLinkStatus Status = asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot);
		if (Snapshot) Snapshot->Release();
		CHECK((asEByteCodeLinkStatus::Succeeded) != (Status));
		CHECK((Run->scriptData) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.DecodedRealDoubleCallReturnsFortyTwo", "[VM][VMCallAdmission]")
	{
		FDetachedDefinitionFixture Fixture;
		asSDefinitionParameter Parameter;
		Parameter.Name = "value";
		Parameter.Type = Fixture.Set->Primitive(ttDouble);
		asCScriptFunction* Callee = Fixture.DefineFunction(TEXT("Twice"), TEXT(""), asFUNC_SYSTEM,
			Fixture.Set->Primitive(ttDouble), MakeArrayView(&Parameter, 1));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttDouble), {});
		CHECK(Fixture.FinalizeAndFreeze());
		int64 Bits = 0;
		const double TwentyOne = 21.0;
		FMemory::Memcpy(&Bits, &TwentyOne, sizeof(Bits));
		TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, asBC_PshC8, ByteImm64(Bits));
		REQUIRE((Image.Get()) != nullptr);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Callee->GetStableKey(), asFUNCTION(TwiceDouble), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Decoded, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		const int Result = Context->Execute();
		const double Value = Context->GetReturnDouble();
		Context->Release();
		Snapshot->Release();
		CHECK((Result) == (asEXECUTION_FINISHED));
		CHECK(Value == 42.0); // Literal 42 is exactly representable.
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.EqualHeightAddressValueMergeRejects", "[VM][VMCallAdmission]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
		CHECK(Fixture.FinalizeAndFreeze());
		asCByteCodeImageBuilder Builder;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Else = Builder.NewLabel(), Join = Builder.NewLabel();
		asSByteCodeOperand Branch;
		Branch.Kind = asEByteCodeOperandKind::Label;
		Branch.Label = Else;
		CHECK((Builder.Emit(asBC_JZ, MakeArrayView(&Branch, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Address = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Address, 1))) == (asEByteCodeImageStatus::Succeeded));
		Branch.Label = Join;
		CHECK((Builder.Emit(asBC_JMP, MakeArrayView(&Branch, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(Else)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Scalar = ByteImm64(17);
		CHECK((Builder.Emit(asBC_PshC8, MakeArrayView(&Scalar, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(Join)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, {})) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidJump));
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asEByteCodeImageStatus::Succeeded) != (asCByteCodeImageCodec::Decode(Bytes, Decoded)));
		CHECK((Decoded.Get()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.MixedArgumentsAndReceiverConsumeExactStorage", "[VM][VMCallAdmission]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Owner = Fixture.DefineType(TEXT("Receiver"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asSDefinitionParameter Params[2];
		Params[0].Name = "wide";
		Params[0].Type = Fixture.Set->Primitive(ttDouble);
		Params[1].Name = "reference";
		Params[1].Type = Fixture.Set->Primitive(ttInt);
		Params[1].Type.MakeReference(true);
		Params[1].Flags = asTM_INOUTREF;
		asCScriptFunction* Method = Fixture.DefineFunction(TEXT("Take"), TEXT(""), asFUNC_SYSTEM,
			Fixture.Set->Primitive(ttVoid), MakeArrayView(Params, 2), Owner);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
		REQUIRE((Method) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		asCByteCodeImageBuilder Builder;
		asUINT MethodSlot = 0, RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Method, MethodSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, 0)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Start = Builder.NewLabel();
		CHECK((Builder.BindLabel(Start)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ref = ByteLocal(2), Wide = ByteImm64(0), Self = ByteLocal(4);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Ref, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshC8, MakeArrayView(&Wide, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, MethodSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Back;
		Back.Kind = asEByteCodeOperandKind::Label;
		Back.Label = Start;
		CHECK((Builder.Emit(asBC_JMP, MakeArrayView(&Back, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
		Image->Functions[0].Instructions[2].Opcode = asBC_PshC8;
		Image->Functions[0].Instructions[2].Operands[0] = ByteImm64(123);
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidOperand));
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.InvalidCategoryModeAndAggregateWidthRejectDirectAndDecoded", "[VM][VMCallAdmission]")
	{
		for (int32 Mutation = 0; Mutation < 3; ++Mutation)
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Callee = DefineCallee(Fixture, ttDouble);
			asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
			CHECK(Fixture.FinalizeAndFreeze());
			TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, asBC_PshC8, ByteImm64(0));
			REQUIRE((Image.Get()) != nullptr);
			asSByteCodeRequirement* Requirement = FindRequirement(*Image, Callee->GetStableKey());
			REQUIRE((Requirement) != nullptr);
			if (Mutation == 0) Requirement->Parameters[0].StorageKind = asEByteCodeStorageKind::Unknown;
			if (Mutation == 1) Requirement->Parameters[0].PassingMode = 255;
			if (Mutation == 2)
			{
				Requirement->Parameters[0].StorageDwords = 32768;
				const asSByteCodeParameterContract Wide = Requirement->Parameters[0];
				Requirement->Parameters.Add(Wide);
				Requirement->Parameters.Add(Wide);
			}
			asEncodeByteCodeRequirementContract(*Requirement, Requirement->ContractWitness);
			CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::InvalidOperand));
			TArray<uint8> Bytes;
			CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Decoded;
			CHECK((asEByteCodeImageStatus::Succeeded) != (asCByteCodeImageCodec::Decode(Bytes, Decoded)));
			CHECK((Decoded.Get()) == nullptr);
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.TamperedReturnStorageRejectsBeforePublication", "[VM][VMCallAdmission]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Callee = DefineCallee(Fixture, ttDouble);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
		CHECK(Fixture.FinalizeAndFreeze());
		TUniquePtr<asCByteCodeImage> Image = CallImage(*Callee, *Run, asBC_PshC8, ByteImm64(0));
		REQUIRE((Image.Get()) != nullptr);
		asSByteCodeRequirement* Requirement = FindRequirement(*Image, Callee->GetStableKey());
		REQUIRE((Requirement) != nullptr);
		Requirement->ReturnDwords = 2;
		Requirement->ReturnStorageKind = asEByteCodeStorageKind::Value;
		asEncodeByteCodeRequirementContract(*Requirement, Requirement->ContractWitness);
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Callee->GetStableKey(), asFUNCTION(TwiceDouble), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		const asEByteCodeLinkStatus Status = asLinkByteCodeImage(*Engine.Ptr, *Decoded, Snapshot);
		if (Snapshot) Snapshot->Release();
		CHECK((Status) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Run->scriptData) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMCallAdmission.SwapPtrRequiresTwoCompletePointers", "[VM][VMCallAdmission]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttVoid), {});
		CHECK(Fixture.FinalizeAndFreeze());
		asCByteCodeImageBuilder Builder;
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Scalar = ByteImm32(9), Address = ByteLocal(2), Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Scalar, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Address, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_SwapPtr, {})) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*Image);
		CHECK((Fault.Status) == (asEByteCodeVerifyStatus::StackUnderflow));
		CHECK((Fault.InstructionIndex) == (2));
	}
}
