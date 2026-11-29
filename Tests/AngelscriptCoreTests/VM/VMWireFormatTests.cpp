#include "TestHarness.h"
#include "as_bytecode_image_builder.h"
#include "as_bytecode_image_codec.h"
#include "as_bytecode_verifier.h"
#include "frontend/Basic/as_stable_key.h"
#include "Hash/Blake3.h"
#include "HAL/UnrealMemory.h"

namespace AngelscriptCoreTests_VM_VMWireFormatTests
{
static asSStableKey WireKey(uint8 Marker)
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

	static asSFingerprintDigest DigestOf(TConstArrayView<uint8> Bytes)
	{
		const FBlake3Hash Hash = FBlake3::HashBuffer(Bytes.GetData(), static_cast<uint64>(Bytes.Num()));
		asSFingerprintDigest Digest;
		asSFingerprintDigest::TryCreate(MakeArrayView(Hash.GetBytes(), asSFingerprintDigest::ByteCount), Digest);
		return Digest;
	}

	static TArray<uint8> EmptyGoldenV3()
	{
		return TArray<uint8>({
			'A', 'S', 'B', 'C',
			3, 0,
			static_cast<uint8>(asBC_MAXBYTECODE), 0,
			8,
			1,
			1,
			0,
			0,
			0,
			0, 0, 0, 0,
			0, 0, 0, 0,
			0, 0, 0, 0
		});
	}


	TEST_CASE("AngelscriptCore.VM.VMWireFormat.EmptyImageMatchesIndependentGoldenAndRejectsV1", "[VM][VMWireFormat]")
	{
		asCByteCodeImage Empty;
		Empty.PointerByteSize = 8;
		Empty.bFloatIsFloat64 = true;
		TArray<uint8> Encoded;
		CHECK((asCByteCodeImageCodec::Encode(Empty, Encoded)) == (asEByteCodeImageStatus::Succeeded));
		const TArray<uint8> Golden = EmptyGoldenV3();
		CHECK((Encoded.Num()) == (Golden.Num()));
		CHECK(FMemory::Memcmp(Golden.GetData(), Encoded.GetData(), Golden.Num()) == 0);
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Golden, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Decoded->GetFormatVersion()) == (3u));

		TArray<uint8> Version1 = Golden;
		Version1[4] = 1;
		Version1[5] = 0;
		TUniquePtr<asCByteCodeImage> Rejected;
		CHECK((asCByteCodeImageCodec::Decode(Version1, Rejected)) == (asEByteCodeImageStatus::UnknownVersion));
		CHECK((Rejected.Get()) == nullptr);
		Version1[4] = 2;
		CHECK((asCByteCodeImageCodec::Decode(Version1, Rejected)) == (asEByteCodeImageStatus::UnknownVersion));
		CHECK((Rejected.Get()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMWireFormat.StringsPreserveExactUtf8BoundsAndRejectTruncatedMultibyte", "[VM][VMWireFormat]")
	{
		asCByteCodeImage Image;
		Image.PointerByteSize = 8;
		Image.Strings.Add(FString());
		Image.Strings.Add(FString(TEXT("café")));
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Decoded)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Decoded->Strings.Num()) == (2));
		CHECK((Decoded->Strings[0].Len()) == (0));
		CHECK(Decoded->Strings[1] == FString(TEXT("café")));

		TArray<uint8> Embedded;
		Embedded.Append(EmptyGoldenV3().GetData(), 14);
		const uint8 ReqZero[4] = { 0, 0, 0, 0 };
		const uint8 OneString[4] = { 1, 0, 0, 0 };
		const uint8 ThreeBytes[4] = { 3, 0, 0, 0 };
		const uint8 FnZero[4] = { 0, 0, 0, 0 };
		Embedded.Append(ReqZero, 4);
		Embedded.Append(OneString, 4);
		Embedded.Append(ThreeBytes, 4);
		Embedded.Add(static_cast<uint8>('a'));
		Embedded.Add(0);
		Embedded.Add(static_cast<uint8>('b'));
		Embedded.Append(FnZero, 4);
		TUniquePtr<asCByteCodeImage> EmbeddedDecoded;
		CHECK((asCByteCodeImageCodec::Decode(Embedded, EmbeddedDecoded)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmbeddedDecoded->Strings.Num()) == (1));
		CHECK((EmbeddedDecoded->Strings[0].Len()) == (3));
		CHECK((static_cast<int32>(EmbeddedDecoded->Strings[0][0])) == (static_cast<int32>('a')));
		CHECK((static_cast<int32>(EmbeddedDecoded->Strings[0][1])) == (0));
		CHECK((static_cast<int32>(EmbeddedDecoded->Strings[0][2])) == (static_cast<int32>('b')));

		TArray<uint8> TruncatedMb;
		TruncatedMb.Append(EmptyGoldenV3().GetData(), 14);
		const uint8 TwoBytes[4] = { 2, 0, 0, 0 };
		TruncatedMb.Append(ReqZero, 4);
		TruncatedMb.Append(OneString, 4);
		TruncatedMb.Append(TwoBytes, 4);
		TruncatedMb.Add(0xC3);
		TUniquePtr<asCByteCodeImage> BadUtf;
		CHECK((asEByteCodeImageStatus::Succeeded) != (asCByteCodeImageCodec::Decode(TruncatedMb, BadUtf)));
		CHECK((BadUtf.Get()) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMWireFormat.MalformedCountsTargetsAndTrailingBytesReject", "[VM][VMWireFormat]")
	{
		TArray<uint8> Truncated;
		Truncated.Append(EmptyGoldenV3().GetData(), 8);
		TUniquePtr<asCByteCodeImage> Out;
		CHECK((asCByteCodeImageCodec::Decode(Truncated, Out)) == (asEByteCodeImageStatus::Truncated));

		TArray<uint8> BadPtr = EmptyGoldenV3();
		BadPtr[8] = 3;
		CHECK((asCByteCodeImageCodec::Decode(BadPtr, Out)) == (asEByteCodeImageStatus::InvalidArgument));

		TArray<uint8> Trailing = EmptyGoldenV3();
		Trailing.Add(1);
		CHECK((asCByteCodeImageCodec::Decode(Trailing, Out)) == (asEByteCodeImageStatus::InvalidArgument));

		TArray<uint8> Overflow = EmptyGoldenV3();
		Overflow[14] = 0xFF;
		Overflow[15] = 0xFF;
		Overflow[16] = 0xFF;
		Overflow[17] = 0x7F;
		CHECK((asCByteCodeImageCodec::Decode(Overflow, Out)) == (asEByteCodeImageStatus::Overflow));
	}

	TEST_CASE("AngelscriptCore.VM.VMWireFormat.HandleCleanupRoundtripAuthenticatesInitializationAndReturnTransfer", "[VM][VMWireFormat]")
	{
		asCByteCodeImageBuilder Builder;
		asSByteCodeRequirement Requirement;
		Requirement.Role = asEByteCodeRequirementRole::Type; Requirement.Key = WireKey(19);
		const uint8 Witness[] = {1, 2, 3, 4};
		Requirement.SchemaWitness.Append(Witness, 4); Requirement.LayoutWitness.Append(Witness, 4);
		Requirement.Schema.Digest = DigestOf(Requirement.SchemaWitness); Requirement.Layout.Digest = DigestOf(Requirement.LayoutWitness);
		asUINT TypeSlot = 0;
		CHECK((Builder.AddRequirement(Requirement, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(WireKey(11), WireKey(11), 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame; Frame.LocalDwords = 4; Frame.InitializedObjectSlots.Add(2);
		CHECK((Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Local; Local.Kind = asEByteCodeOperandKind::Local; Local.Immediate = 2;
		CHECK((Builder.Emit(asBC_ClrVPtr, MakeArrayView(&Local, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LOADOBJ, MakeArrayView(&Local, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Init; Init.Kind = asEByteCodeCleanupKind::ReleaseHandle;
		Init.Path = asEByteCodeCleanupPath::Exception; Init.FrameOffset = 2; Init.TypeSlot = TypeSlot; Init.InstructionIndex = 0;
		CHECK((Builder.AddCleanupAction(Init)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Move = Init; Move.Path = asEByteCodeCleanupPath::Normal; Move.InstructionIndex = 1;
		CHECK((Builder.AddCleanupAction(Move)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::Succeeded));
		TArray<uint8> Bytes;
		CHECK((asCByteCodeImageCodec::Encode(*Image, Bytes)) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Round;
		CHECK((asCByteCodeImageCodec::Decode(Bytes, Round)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Round->Functions[0].Cleanup[0].Kind) == (asEByteCodeCleanupKind::ReleaseHandle));
		CHECK((asCByteCodeVerifier::Verify(*Round)) == (asEByteCodeVerifyStatus::Succeeded));
		Round->Functions[0].Cleanup[0].InstructionIndex = 1;
		CHECK((asCByteCodeVerifier::Verify(*Round)) == (asEByteCodeVerifyStatus::InvalidFrame));
		Round->Functions[0].Cleanup[0].InstructionIndex = 0;
		Round->Functions[0].Cleanup.RemoveAt(1);
		CHECK((asCByteCodeVerifier::Verify(*Round)) == (asEByteCodeVerifyStatus::InvalidFrame));
	}

	TEST_CASE("AngelscriptCore.VM.VMWireFormat.CanonicalOrderRoundtripPreservesContractsFrameAndCleanup", "[VM][VMWireFormat]")
	{
		asCByteCodeImageBuilder First;
		asUINT StringA = 0;
		asUINT StringB = 0;
		CHECK((First.AddString(TEXT("beta"), StringB)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((First.AddString(TEXT("alpha"), StringA)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeRequirement Req;
		Req.Role = asEByteCodeRequirementRole::Type;
		Req.Key = WireKey(9);
		Req.Name = TEXT("T");
		const uint8 WitnessBytes[] = { 1, 2, 3, 4 };
		Req.SchemaWitness.Append(WitnessBytes, 4);
		Req.LayoutWitness.Append(WitnessBytes, 4);
		Req.Schema.Digest = DigestOf(Req.SchemaWitness);
		Req.Layout.Digest = DigestOf(Req.LayoutWitness);
		asUINT Slot = 0;
		CHECK((First.AddRequirement(Req, Slot)) == (asEByteCodeImageStatus::Succeeded));
		const asSStableKey Fn = WireKey(1);
		CHECK((First.BeginFunction(Fn, Fn, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 4;
		Frame.ParameterDwords = 0;
		Frame.ResultDwords = 1;
		Frame.ResultOffset = 1;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((First.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ObjectLocal;
		ObjectLocal.Kind = asEByteCodeOperandKind::Local;
		ObjectLocal.Immediate = 2;
		asSByteCodeOperand ObjectType;
		ObjectType.Kind = asEByteCodeOperandKind::TypeSlot;
		ObjectType.Slot = Slot;
		asSByteCodeOperand Zero;
		Zero.Kind = asEByteCodeOperandKind::ImmediateS32;
		Zero.Immediate = 0;
		asSByteCodeOperand AllocOps[2] = {ObjectType, Zero};
		asSByteCodeOperand FreeOps[2] = {ObjectLocal, ObjectType};
		CHECK((First.Emit(asBC_PSF, MakeArrayView(&ObjectLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((First.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Cleanup;
		Cleanup.Kind = asEByteCodeCleanupKind::DestroyObject;
		Cleanup.Path = asEByteCodeCleanupPath::Exception;
		Cleanup.FrameOffset = 2;
		Cleanup.TypeSlot = Slot;
		Cleanup.InstructionIndex = 1;
		CHECK((First.AddCleanupAction(Cleanup)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Destroy = Cleanup;
		Destroy.Path = asEByteCodeCleanupPath::Normal;
		Destroy.InstructionIndex = 2;
		CHECK((First.AddCleanupAction(Destroy)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((First.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeSourceRecord Source;
		Source.InstructionIndex = 0;
		Source.Line = 7;
		Source.Column = 2;
		Source.FileStringSlot = StringA;
		CHECK((First.AddSourceRecord(Source)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(0);
		CHECK((First.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((First.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> ImageA;
		CHECK((First.Finish(ImageA)) == (asEByteCodeImageStatus::Succeeded));
		// A cleanup marker on RET cannot prove successful construction.
		ImageA->Functions[0].Cleanup[0].InstructionIndex = 3;
		CHECK((asCByteCodeVerifier::Verify(*ImageA)) == (asEByteCodeVerifyStatus::InvalidFrame));
		ImageA->Functions[0].Cleanup[0].InstructionIndex = 1;
		CHECK((asCByteCodeVerifier::Verify(*ImageA)) == (asEByteCodeVerifyStatus::Succeeded));

		asCByteCodeImageBuilder Second;
		CHECK((Second.AddString(TEXT("alpha"), StringA)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.AddString(TEXT("beta"), StringB)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.AddRequirement(Req, Slot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.BeginFunction(Fn, Fn, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.AddCleanupAction(Cleanup)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.AddCleanupAction(Destroy)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.Emit(asBC_PSF, MakeArrayView(&ObjectLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		Source.FileStringSlot = StringA;
		CHECK((Second.AddSourceRecord(Source)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Second.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> ImageB;
		CHECK((Second.Finish(ImageB)) == (asEByteCodeImageStatus::Succeeded));

		TArray<uint8> BytesA;
		TArray<uint8> BytesB;
		CHECK((asCByteCodeImageCodec::Encode(*ImageA, BytesA)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((asCByteCodeImageCodec::Encode(*ImageB, BytesB)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((BytesB.Num()) == (BytesA.Num()));
		CHECK(FMemory::Memcmp(BytesA.GetData(), BytesB.GetData(), BytesA.Num()) == 0);

		TUniquePtr<asCByteCodeImage> Round;
		CHECK((asCByteCodeImageCodec::Decode(BytesA, Round)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Round->Requirements.Num()) == (1));
		CHECK((Round->Requirements[0].SchemaWitness.Num()) == (4));
		CHECK((Round->Functions[0].Cleanup.Num()) == (2));
		CHECK((Round->Functions[0].Cleanup[0].Path) == (asEByteCodeCleanupPath::Exception));
		CHECK((Round->Functions[0].Source[0].Line) == (7));
		CHECK((Round->Functions[0].Frame.ResultDwords) == (1u));
		CHECK((Round->Strings[Round->Functions[0].Source[0].FileStringSlot]) == (TEXT("alpha")));

		TArray<uint8> Tampered = BytesA;
		for (int32 Index = 0; Index < Tampered.Num() - 4; ++Index)
		{
			if (Tampered[Index] == 1 && Tampered[Index + 1] == 2 && Tampered[Index + 2] == 3 && Tampered[Index + 3] == 4)
			{
				Tampered[Index] = 9;
				break;
			}
		}
		TUniquePtr<asCByteCodeImage> TamperedImage;
		CHECK((asCByteCodeImageCodec::Decode(Tampered, TamperedImage)) == (asEByteCodeImageStatus::CorruptWitness));
		CHECK((TamperedImage.Get()) == nullptr);

		FString Dump;
		CHECK((asCByteCodeImageCodec::Dump(*Round, Dump)) == (asEByteCodeImageStatus::Succeeded));
		CHECK(Dump.Contains(TEXT("role=")));
		CHECK(Dump.Contains(TEXT("T")));
		CHECK_FALSE(Dump.Contains(TEXT("0x")));
	}
}
