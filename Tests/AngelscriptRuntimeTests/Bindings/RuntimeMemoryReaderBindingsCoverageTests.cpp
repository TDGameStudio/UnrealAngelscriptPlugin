#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Serialization/MemoryReader.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeMemoryReaderBindingsCoverageTests_MemoryReaderBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }

    static bool ExecuteFunctionExpectingScriptException(FAutomationTestBase& Test,asIScriptModule& Module,const TCHAR* Declaration,const TCHAR* Label,const TCHAR* Expected)
    {
        Test.AddInfo(Label);auto* Function=AngelscriptBoundValueTest::FindOriginalGlobal(Module,Declaration);
        if(!Test.TestNotNull(TEXT("Original memory-reader exception function"),Function) || !Test.TestEqual(TEXT("Original exception function is void"),Function->GetReturnTypeId(),int32(asTYPEID_VOID)) || !Test.TestEqual(TEXT("Original exception function has no arguments"),Function->GetParamCount(),asUINT(0)))return false;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Module.GetEngine());if(!Test.TestNotNull(TEXT("New Runtime owns memory-reader exception"),Owner))return false;
        FAngelscriptEngineScope Scope(*Owner);auto* Context=Module.GetEngine()->CreateContext();if(!Test.TestNotNull(TEXT("Actual memory-reader exception context"),Context))return false;
        ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare original memory-reader exception"),Context->Prepare(Function),int32(asSUCCESS)) || !Test.TestEqual(TEXT("Out-of-bounds skip executes and raises actual SDK exception"),Context->Execute(),int32(asEXECUTION_EXCEPTION)))return false;
        const ANSICHAR* Message=Context->GetExceptionString();
        const bool Matches=Test.TestTrue(TEXT("Original exact memory-reader bounds message"),Message && FString(UTF8_TO_TCHAR(Message)).Contains(Expected));
        const bool Clean=Test.TestEqual(TEXT("Clean reader and byte-array native values after exception"),Context->Unprepare(),int32(asSUCCESS));return Matches && Clean;
    }

public:
	void ReadOperations()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASMemoryReader_ReadOps"), TEXT(R"AS(
			TArray<uint8> MakeTestData()
			{
				TArray<uint8> Data;
				Data.Add(0x41); Data.Add(0x42); Data.Add(0x10); Data.Add(0x00);
				Data.Add(0x78); Data.Add(0x56); Data.Add(0x34); Data.Add(0x12);
				Data.Add(0x43); Data.Add(0x44); Data.Add(0x45); Data.Add(0x46);
				return Data;
			}

			int MemReader_TotalSize()
			{
				TArray<uint8> Data = MakeTestData();
				FMemoryReader Reader(Data);
				return (Reader.TotalSize() == 12) ? 1 : 0;
			}

			int MemReader_InitialTell()
			{
				TArray<uint8> Data = MakeTestData();
				FMemoryReader Reader(Data);
				return (Reader.Tell() == 0) ? 1 : 0;
			}

			int MemReader_ReadUInt8()
			{
				TArray<uint8> Data = MakeTestData();
				FMemoryReader Reader(Data);
				return (Reader.ReadUInt8() == 0x41 && Reader.Tell() == 1) ? 1 : 0;
			}

			int MemReader_ReadUInt16()
			{
				TArray<uint8> Data = MakeTestData();
				FMemoryReader Reader(Data);
				Reader.ReadUInt8();
				return (Reader.ReadUInt16() == 0x1042 && Reader.Tell() == 3) ? 1 : 0;
			}

			int MemReader_SeekAndReadInt32()
			{
				TArray<uint8> Data = MakeTestData();
				FMemoryReader Reader(Data);
				Reader.Seek(4);
				return (Reader.Tell() == 4 && Reader.ReadInt32() == 0x12345678 && Reader.Tell() == 8) ? 1 : 0;
			}

			int MemReader_ReadBytes()
			{
				TArray<uint8> Data = MakeTestData();
				FMemoryReader Reader(Data);
				Reader.Seek(8);
				TArray<uint8> TailBytes = Reader.ReadBytes(4);
				if (TailBytes.Num() != 4)
				{
					return 0;
				}
				if (TailBytes[0] != 0x43 || TailBytes[1] != 0x44 || TailBytes[2] != 0x45 || TailBytes[3] != 0x46)
				{
					return 0;
				}
				return (Reader.Tell() == 12) ? 1 : 0;
			}

			int MemReader_Skip()
			{
				TArray<uint8> Data = MakeTestData();
				FMemoryReader Reader(Data);
				Reader.Seek(2);
				Reader.Skip(2);
				return (Reader.Tell() == 4) ? 1 : 0;
			}

			int MemReader_ReadAnsiString()
			{
				TArray<uint8> Data = MakeTestData();
				FMemoryReader Reader(Data);
				Reader.Seek(8);
				return (Reader.ReadAnsiString(4) == "CDEF" && Reader.Tell() == 12) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MemReader_TotalSize()"), TEXT("TotalSize should return 12 for 12-byte buffer"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MemReader_InitialTell()"), TEXT("Tell should return 0 on a fresh reader"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MemReader_ReadUInt8()"), TEXT("ReadUInt8 should read first byte and advance cursor"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MemReader_ReadUInt16()"), TEXT("ReadUInt16 should read two bytes and advance cursor"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MemReader_SeekAndReadInt32()"), TEXT("Seek + ReadInt32 should read four bytes at offset"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MemReader_ReadBytes()"), TEXT("ReadBytes should read tail bytes correctly"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MemReader_Skip()"), TEXT("Skip should advance cursor without reading"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int MemReader_ReadAnsiString()"), TEXT("ReadAnsiString should read ASCII characters correctly"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void OutOfBoundsSkip()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASMemoryReader_InvalidSkip"), TEXT(R"AS(
			void MemReader_TriggerInvalidSkip()
			{
				TArray<uint8> Data;
				for (uint8 i = 0; i < 8; i++)
				{
					Data.Add(i);
				}
				FMemoryReader Reader(Data);
				Reader.Seek(7);
				Reader.Skip(2);
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();


		ASSERT_THAT(IsTrue(
			ExecuteFunctionExpectingScriptException(*TestRunner, M,
			TEXT("void MemReader_TriggerInvalidSkip()"),
			TEXT("out-of-bounds skip should surface a runtime exception"),
			TEXT("Skipping past array bounds"))));
	}
};

TEST_CASE("AngelscriptBind.Bindings.MemoryReaderBindingsCoverage.ReadOperations", "[Bindings][MemoryReaderBindingsCoverage]")
{
	FBindFixture_RuntimeMemoryReaderBindingsCoverageTests_MemoryReaderBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ReadOperations();
}
TEST_CASE("AngelscriptBind.Bindings.MemoryReaderBindingsCoverage.OutOfBoundsSkip", "[Bindings][MemoryReaderBindingsCoverage]")
{
	FBindFixture_RuntimeMemoryReaderBindingsCoverageTests_MemoryReaderBindingsCoverage_0 FixtureInstance;
	FixtureInstance.OutOfBoundsSkip();
}

#endif
