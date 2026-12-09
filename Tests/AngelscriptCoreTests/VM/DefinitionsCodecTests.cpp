#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_bytecode_image_codec.h"
#include "as_bytecode_verifier.h"
#include "as_definitions_codec.h"
#include "as_engine_compile_registration.h"
#include "as_scriptfunction.h"

namespace AngelscriptCoreTests_VM_DefinitionsCodecTests
{
	namespace
	{
		bool EncodeModuleArtifact(
			asCBuilder& Builder,
			TArray<uint8>& OutDefsBytes,
			TArray<uint8>& OutByteCodeBytes,
			asSDefinitionsExportSummary* OutSummary = nullptr)
		{
			const asCDefinitions* Defs = Builder.GetDefinitions();
			if (!Defs || !Defs->PeekEmittedByteCode())
			{
				return false;
			}
			if (asCDefinitionsCodec::Encode(*Defs, OutDefsBytes, OutSummary) != asEDefinitionsCodecStatus::Succeeded)
			{
				return false;
			}
			if (asCByteCodeImageCodec::Encode(*Defs->PeekEmittedByteCode(), OutByteCodeBytes) != asEByteCodeImageStatus::Succeeded)
			{
				return false;
			}
			return true;
		}

		TUniquePtr<asCDefinitions> DecodeModuleArtifact(
			TConstArrayView<uint8> DefsBytes,
			TConstArrayView<uint8> ByteCodeBytes,
			TConstArrayView<asCDefinitions*> Dependencies)
		{
			TUniquePtr<asCDefinitions> Defs;
			if (asCDefinitionsCodec::Decode(DefsBytes, Dependencies, Defs) != asEDefinitionsCodecStatus::Succeeded || !Defs)
			{
				return nullptr;
			}
			TUniquePtr<asCByteCodeImage> Image;
			if (asCByteCodeImageCodec::Decode(ByteCodeBytes, Image) != asEByteCodeImageStatus::Succeeded || !Image)
			{
				return nullptr;
			}
			if (asCByteCodeVerifier::Verify(*Image) != asEByteCodeVerifyStatus::Succeeded)
			{
				return nullptr;
			}
			Defs->AdoptEmittedByteCode(MoveTemp(Image));
			return Defs;
		}

		int32 ExecuteIntFunction(asCScriptEngine& Engine, asCScriptFunction* Function)
		{
			REQUIRE(Function != nullptr);
			asIScriptContext* Context = Engine.CreateContext();
			REQUIRE(Context != nullptr);
			CHECK(Context->Prepare(Function) == 0);
			const int ExecStatus = Context->Execute();
			if (ExecStatus == asEXECUTION_EXCEPTION)
			{
				INFO(Context->GetExceptionString());
			}
			CHECK(ExecStatus == asEXECUTION_FINISHED);
			const int32 Result = static_cast<int32>(Context->GetReturnDWord());
			Context->Release();
			return Result;
		}

		struct FCaptureMessages
		{
			FString Text;
			static void Callback(const asSMessageInfo* Msg, void* Param)
			{
				if (Msg && Param)
				{
					auto* Self = static_cast<FCaptureMessages*>(Param);
					Self->Text += FString::Printf(TEXT("[%s:%d:%d] %s\n"),
						UTF8_TO_TCHAR(Msg->section ? Msg->section : ""),
						Msg->row, Msg->col,
						UTF8_TO_TCHAR(Msg->message ? Msg->message : ""));
				}
			}
		};

		asCScriptFunction* FindFunctionByName(const asCDefinitions& Defs, const char* Name)
		{
			for (asCScriptFunction* Fn : Defs.GetFunctions())
			{
				if (Fn && !Fn->objectType && Fn->name == Name)
				{
					return Fn;
				}
			}
			return nullptr;
		}
	}

	TEST_CASE("AngelscriptCore.VM.DefinitionsCodec.RoundTripRichLanguageFeatures", "[VM][DefinitionsCodec]")
	{
		const FString Source = TEXT(
			"enum EMode { ModeA = 3, ModeB = 7 }\n"
			"const int GConstBias = 10;\n"
			"int GCounter = 5;\n"
			"interface IScorer { int Score(int x); }\n"
			"struct FPoint { int X; int Y; int Sum() const { return X + Y; } }\n"
			"class BaseCounter : IScorer {\n"
			"    int BaseVal;\n"
			"    int Score(int x) { return BaseVal + x; }\n"
			"}\n"
			"class DerivedCounter : BaseCounter {\n"
			"    int Bonus;\n"
			"    void Init(int v, int b = 4) { BaseVal = v; Bonus = b; }\n"
			"    int Score(int x) override { return BaseVal + Bonus + x; }\n"
			"}\n"
			"namespace MathNS {\n"
			"    int AddBias(int v) { return v + GConstBias; }\n"
			"}\n"
			"int Run() {\n"
			"    FPoint P; P.X = 2; P.Y = 3;\n"
			"    DerivedCounter D; D.Init(10);\n"
			"    BaseCounter@ B = D;\n"
			"    GCounter = GCounter + 1;\n"
			"    return P.Sum() + D.Score(int(EMode::ModeB)) + MathNS::AddBias(GCounter) + (B.Score(0) - 10);\n"
			"}\n");

		FSourceExecutionInput Input(Source);
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough();
		INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder)));
		REQUIRE(bBuilt);

		TArray<uint8> DefsBytes;
		TArray<uint8> ByteCodeBytes;
		asSDefinitionsExportSummary Summary;
		REQUIRE(EncodeModuleArtifact(Builder, DefsBytes, ByteCodeBytes, &Summary));
		CHECK(DefsBytes.Num() > 40);
		CHECK(Summary.TopLevelSymbolNames.Contains(TEXT("EMode")));
		CHECK(Summary.TopLevelSymbolNames.Contains(TEXT("BaseCounter")));
		CHECK(Summary.TopLevelSymbolNames.Contains(TEXT("DerivedCounter")));
		CHECK(Summary.TopLevelSymbolNames.Contains(TEXT("Run")));
		CHECK(Summary.TopLevelSymbolNames.Contains(TEXT("MathNS::AddBias")));

		// Decode into a brand-new engine with no source compilation at all.
		FNativeEngineOwner Engine;
		FCaptureMessages Msgs;
		Engine.Ptr->SetMessageCallback(asFUNCTION(FCaptureMessages::Callback), &Msgs, asCALL_CDECL);
		TUniquePtr<asCDefinitions> Decoded;
		REQUIRE(asCDefinitionsCodec::Decode(DefsBytes, {}, Decoded) == asEDefinitionsCodecStatus::Succeeded);
		REQUIRE(Decoded.IsValid());
		TUniquePtr<asCByteCodeImage> DecodedImage;
		REQUIRE(asCByteCodeImageCodec::Decode(ByteCodeBytes, DecodedImage) == asEByteCodeImageStatus::Succeeded);
		REQUIRE(asCByteCodeVerifier::Verify(*DecodedImage) == asEByteCodeVerifyStatus::Succeeded);

		// Compare SchemaHash & LayoutHash of every type before/after codec
		for (asCTypeInfo* OrigType : Builder.GetDefinitions()->GetTypes())
		{
			asCTypeInfo* DecType = Decoded->FindType(OrigType->GetStableKey());
			REQUIRE(DecType != nullptr);
			asSSchemaHash OrigSchema, DecSchema;
			asSLayoutHash OrigLayout, DecLayout;
			Builder.GetDefinitions()->TryGetSchemaHash(*OrigType, OrigSchema);
			Decoded->TryGetSchemaHash(*DecType, DecSchema);
			Builder.GetDefinitions()->TryGetLayoutHash(*OrigType, OrigLayout);
			Decoded->TryGetLayoutHash(*DecType, DecLayout);
			CHECK(OrigSchema == DecSchema);
			CHECK(OrigLayout == DecLayout);
		}

		asCScriptFunction* RunFn = FindFunctionByName(*Decoded, "Run");
		asCScriptFunction* InitCounterFn = FindFunctionByName(*Decoded, "__InitGlobal_GCounter");
		REQUIRE(RunFn != nullptr);
		TArray<TUniquePtr<asCDefinitions>> Sets;
		Sets.Add(MoveTemp(Decoded));
		asCEngineCompileRegistration Reg(*Engine.Ptr);
		const asERegistrationResult RegRes = Reg.Register(MoveTemp(Sets));
		INFO(TCHAR_TO_UTF8(*Msgs.Text));
		REQUIRE(RegRes == asERegistrationResult::Succeeded);
		asCExecutableSnapshot* Snapshot = nullptr;
		REQUIRE(asLinkByteCodeImage(*Engine.Ptr, *DecodedImage, Snapshot) == asEByteCodeLinkStatus::Succeeded);

		if (InitCounterFn)
		{
			asIScriptContext* InitCtx = Engine.Ptr->CreateContext();
			REQUIRE(InitCtx->Prepare(InitCounterFn) == 0);
			REQUIRE(InitCtx->Execute() == asEXECUTION_FINISHED);
			InitCtx->Release();
		}

		// Expected: P.Sum()=5 + D.Score(7)=21 + AddBias(6)=16 + (B.Score(0)-10)=0 => 42
		CHECK(ExecuteIntFunction(*Engine.Ptr, RunFn) == 42);
		if (Snapshot) Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.DefinitionsCodec.CrossModuleDependencyRoundTrip", "[VM][DefinitionsCodec]")
	{
		const FString SourceA = TEXT(
			"const int GScale = 3;\n"
			"class Foo {\n"
			"    int Value;\n"
			"    void Set(int v) { Value = v; }\n"
			"    int Compute(int x) { return Value * GScale + x; }\n"
			"}\n");

		const FString SourceB = TEXT(
			"int RunB() {\n"
			"    Foo F;\n"
			"    F.Set(10);\n"
			"    return F.Compute(12);\n"
			"}\n");

		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> SharedContext = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
		FSourceExecutionInput InputA(SourceA, SharedContext, nullptr);
		InputA.Options.StableScope = TEXT("module-a");
		asCBuilder BuilderA(InputA.Sources, InputA.Options);
		const bool bBuiltA = BuilderA.RunThrough();
		{ INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(BuilderA))); REQUIRE(bBuiltA); }

		FSourceExecutionInput InputB(SourceB, SharedContext, BuilderA.GetDefinitions());
		InputB.Options.StableScope = TEXT("module-b");
		asCBuilder BuilderB(InputB.Sources, InputB.Options);
		const bool bBuiltB = BuilderB.RunThrough();
		{ INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(BuilderB))); REQUIRE(bBuiltB); }

		TArray<uint8> DefsBytesA, BcBytesA;
		TArray<uint8> DefsBytesB, BcBytesB;
		REQUIRE(EncodeModuleArtifact(BuilderA, DefsBytesA, BcBytesA));
		REQUIRE(EncodeModuleArtifact(BuilderB, DefsBytesB, BcBytesB));

		// Restore both A and B into a clean engine purely from cached bytes.
		FNativeEngineOwner Engine;
		FCaptureMessages Msgs;
		Engine.Ptr->SetMessageCallback(asFUNCTION(FCaptureMessages::Callback), &Msgs, asCALL_CDECL);
		TUniquePtr<asCDefinitions> DecodedA;
		REQUIRE(asCDefinitionsCodec::Decode(DefsBytesA, {}, DecodedA) == asEDefinitionsCodecStatus::Succeeded);
		asCDefinitions* DepA = DecodedA.Get();
		TUniquePtr<asCDefinitions> DecodedB;
		REQUIRE(asCDefinitionsCodec::Decode(DefsBytesB, { DepA }, DecodedB) == asEDefinitionsCodecStatus::Succeeded);

		TUniquePtr<asCByteCodeImage> ImageA, ImageB;
		REQUIRE(asCByteCodeImageCodec::Decode(BcBytesA, ImageA) == asEByteCodeImageStatus::Succeeded);
		REQUIRE(asCByteCodeImageCodec::Decode(BcBytesB, ImageB) == asEByteCodeImageStatus::Succeeded);
		REQUIRE(asCByteCodeVerifier::Verify(*ImageA) == asEByteCodeVerifyStatus::Succeeded);
		REQUIRE(asCByteCodeVerifier::Verify(*ImageB) == asEByteCodeVerifyStatus::Succeeded);

		asCScriptFunction* RunBFn = FindFunctionByName(*DecodedB, "RunB");
		REQUIRE(RunBFn != nullptr);

		TArray<TUniquePtr<asCDefinitions>> Sets;
		Sets.Add(MoveTemp(DecodedA));
		Sets.Add(MoveTemp(DecodedB));
		asCEngineCompileRegistration Reg(*Engine.Ptr);
		const asERegistrationResult RegRes = Reg.Register(MoveTemp(Sets));
		INFO(TCHAR_TO_UTF8(*Msgs.Text));
		REQUIRE(RegRes == asERegistrationResult::Succeeded);

		asCExecutableSnapshot* SnapA = nullptr;
		asCExecutableSnapshot* SnapB = nullptr;
		REQUIRE(asLinkByteCodeImage(*Engine.Ptr, *ImageA, SnapA) == asEByteCodeLinkStatus::Succeeded);
		REQUIRE(asLinkByteCodeImage(*Engine.Ptr, *ImageB, SnapB) == asEByteCodeLinkStatus::Succeeded);

		FString DumpA, DumpB;
		asCByteCodeImageCodec::Dump(*ImageA, DumpA);
		asCByteCodeImageCodec::Dump(*ImageB, DumpB);
		INFO("DUMP_A:\n" << TCHAR_TO_UTF8(*DumpA) << "\nDUMP_B:\n" << TCHAR_TO_UTF8(*DumpB));

		CHECK(ExecuteIntFunction(*Engine.Ptr, RunBFn) == 42);
		if (SnapB) SnapB->Release();
		if (SnapA) SnapA->Release();
	}

	TEST_CASE("AngelscriptCore.VM.DefinitionsCodec.EarlyCutoffInterfaceAndSymbolDigests", "[VM][DefinitionsCodec]")
	{
		const FString SourceV1 = TEXT(
			"int Helper(int x) { return x + 1; }\n"
			"int Caller() { return Helper(10); }\n");

		// Implementation-only edit + comments + blank lines
		const FString SourceImplOnly = TEXT(
			"// Added comment and changed implementation body\n\n"
			"int Helper(int x) { int y = x * 2; return y + 5; }\n"
			"int Caller() { return Helper(20); }\n");

		// Added an unrelated exported function (Helper's own symbol contract must remain identical)
		const FString SourceUnrelatedAdd = TEXT(
			"int Helper(int x) { return x + 1; }\n"
			"int Caller() { return Helper(10); }\n"
			"int ExtraFunc(int a, int b) { return a + b; }\n");

		// Interface signature change on Helper
		const FString SourceSigChange = TEXT(
			"int Helper(int x, int y) { return x + y; }\n"
			"int Caller() { return Helper(10, 2); }\n");

		auto CompileSummary = [](const FString& Src, asSDefinitionsExportSummary& OutSummary, asSStableKey& OutHelperKey)
		{
			FSourceExecutionInput Input(Src);
			asCBuilder Builder(Input.Sources, Input.Options);
			REQUIRE(Builder.RunThrough());
			asCScriptFunction* HelperFn = FindFunctionByName(*Builder.GetDefinitions(), "Helper");
			REQUIRE(HelperFn != nullptr);
			OutHelperKey = HelperFn->GetStableKey();
			REQUIRE(asCDefinitionsCodec::ComputeExportSummary(*Builder.GetDefinitions(), OutSummary)
				== asEDefinitionsCodecStatus::Succeeded);
		};

		asSDefinitionsExportSummary Sum1, SumImpl, SumAdd, SumSig;
		asSStableKey HelperKey1, HelperKeyImpl, HelperKeyAdd, HelperKeySig;
		CompileSummary(SourceV1, Sum1, HelperKey1);
		CompileSummary(SourceImplOnly, SumImpl, HelperKeyImpl);
		CompileSummary(SourceUnrelatedAdd, SumAdd, HelperKeyAdd);
		CompileSummary(SourceSigChange, SumSig, HelperKeySig);

		// Implementation-only edit keeps ExportedInterfaceHash 100% identical (early cutoff!)
		CHECK(Sum1.InterfaceHash == SumImpl.InterfaceHash);
		CHECK(Sum1.TopLevelSymbolNames == SumImpl.TopLevelSymbolNames);

		// Adding unrelated symbol changes module InterfaceHash & TopLevelSymbolNames,
		// but preserves Helper's per-symbol contract digest (fine-grained early cutoff!).
		CHECK(Sum1.InterfaceHash != SumAdd.InterfaceHash);
		CHECK(SumAdd.TopLevelSymbolNames.Contains(TEXT("ExtraFunc")));
		const asSFingerprintDigest* HelperDigest1 = Sum1.SymbolContractDigests.Find(HelperKey1);
		const asSFingerprintDigest* HelperDigestAdd = SumAdd.SymbolContractDigests.Find(HelperKeyAdd);
		REQUIRE(HelperDigest1 != nullptr);
		REQUIRE(HelperDigestAdd != nullptr);
		CHECK(*HelperDigest1 == *HelperDigestAdd);

		// Signature change changes InterfaceHash and Helper's contract/key
		CHECK(Sum1.InterfaceHash != SumSig.InterfaceHash);
	}

	TEST_CASE("AngelscriptCore.VM.DefinitionsCodec.CorruptAndVersionMismatchRejected", "[VM][DefinitionsCodec]")
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 7; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough());

		TArray<uint8> Bytes;
		REQUIRE(asCDefinitionsCodec::Encode(*Builder.GetDefinitions(), Bytes) == asEDefinitionsCodecStatus::Succeeded);

		TUniquePtr<asCDefinitions> Out;

		// 1. Truncated
		CHECK(asCDefinitionsCodec::Decode(TConstArrayView<uint8>(Bytes.GetData(), 12), {}, Out)
			== asEDefinitionsCodecStatus::Truncated);
		CHECK(!Out.IsValid());

		// 2. Bad magic
		TArray<uint8> BadMagic = Bytes;
		BadMagic[0] = 'X';
		CHECK(asCDefinitionsCodec::Decode(BadMagic, {}, Out) == asEDefinitionsCodecStatus::BadMagic);
		CHECK(!Out.IsValid());

		// 3. Unknown version
		TArray<uint8> BadVersion = Bytes;
		BadVersion[4] = 99;
		CHECK(asCDefinitionsCodec::Decode(BadVersion, {}, Out) == asEDefinitionsCodecStatus::UnknownVersion);
		CHECK(!Out.IsValid());

		// 4. Flipped payload bit (CorruptChecksum)
		TArray<uint8> BadBit = Bytes;
		BadBit.Last() ^= 0x55;
		CHECK(asCDefinitionsCodec::Decode(BadBit, {}, Out) == asEDefinitionsCodecStatus::CorruptChecksum);
		CHECK(!Out.IsValid());

		// 5. Trailing garbage (fails checksum first or trailing data)
		TArray<uint8> Trailing = Bytes;
		Trailing.Add(0xAB);
		CHECK(asCDefinitionsCodec::Decode(Trailing, {}, Out) != asEDefinitionsCodecStatus::Succeeded);
		CHECK(!Out.IsValid());
	}

	TEST_CASE("AngelscriptCore.VM.DefinitionsCodec.RoundTripTypedefAccessAndMixin", "[VM][DefinitionsCodec]")
	{
		const FString Source = TEXT(
			"typedef int MyInt;\n"
			"class FAccessBox {\n"
			"    private MyInt Secret = 0;\n"
			"    protected MyInt Bias = 3;\n"
			"    void SetSecret(MyInt InValue) {\n"
			"        Secret = InValue;\n"
			"    }\n"
			"    MyInt Compute(MyInt Scale) const {\n"
			"        return Secret * Scale + Bias;\n"
			"    }\n"
			"}\n"
			"MyInt AddTen(const FAccessBox& Box) {\n"
			"    return Box.Compute(2) + 10;\n"
			"}\n"
			"int RunCodecExtended() {\n"
			"    FAccessBox Box;\n"
			"    Box.SetSecret(15);\n"
			"    return AddTen(Box);\n"
			"}\n");

		FSourceExecutionInput Input(Source);
		asCBuilder Builder(Input.Sources, Input.Options);
		{
			INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder)));
			REQUIRE(Builder.RunThrough());
		}

		TArray<uint8> DefsBytes;
		TArray<uint8> ByteCodeBytes;
		asSDefinitionsExportSummary Summary;
		REQUIRE(EncodeModuleArtifact(Builder, DefsBytes, ByteCodeBytes, &Summary));
		CHECK(!Summary.TopLevelSymbolNames.IsEmpty());

		TUniquePtr<asCDefinitions> DecodedDefs = DecodeModuleArtifact(DefsBytes, ByteCodeBytes, {});
		REQUIRE(DecodedDefs != nullptr);
		asCScriptFunction* RunFn = FindFunctionByName(*DecodedDefs, "RunCodecExtended");
		REQUIRE(RunFn != nullptr);

		FNativeEngineOwner Engine;
		FCaptureMessages Messages;
		Engine.Ptr->SetMessageCallback(asFUNCTION(FCaptureMessages::Callback), &Messages, asCALL_CDECL);
		asCEngineCompileRegistration Registration(*Engine.Ptr);
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(DecodedDefs));
		const asERegistrationResult RegResult = Registration.Register(MoveTemp(Units));
		INFO(TCHAR_TO_UTF8(*Messages.Text));
		REQUIRE(RegResult == asERegistrationResult::Succeeded);

		// 15 * 2 + 3 + 10 = 43
		CHECK(ExecuteIntFunction(*Engine.Ptr, RunFn) == 43);
	}
}
