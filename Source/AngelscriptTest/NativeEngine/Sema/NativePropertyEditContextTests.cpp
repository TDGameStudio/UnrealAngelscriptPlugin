#include "CQTest.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace NativePropertyEditContextTests
{
    bool Compile(const FString& Source, FString& Error)
    {
        FDetachedDefinitionFixture Host;
        Host.Scope=TEXT("native-property-edit-context");
        auto* Type=Host.DefineType(TEXT("NativeEditCarrier"),TEXT(""),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS);
        if(!Type||Host.Set->SetNativeLayout(*Type,16,4)!=asEDefinitionResult::Succeeded)return false;
        const char* Names[]={"DefaultOnly","RuntimeOnly","EditOnly","ConstField"};
        for(int32 Index=0;Index<4;++Index)
        {
            asSNativePropertyAddress Address;Address.Mode=asENativeAddressMode::Direct;Address.Offset=Index*4;
            asCObjectProperty* Property=nullptr;
            auto PropertyType=Host.Set->Primitive(ttInt);if(Index==3)PropertyType.MakeReadOnly(true);
            if(Host.Set->DefineNativeProperty(*Type,Names[Index],PropertyType,Address,Property)!=asEDefinitionResult::Succeeded||!Property)return false;
            asSNativePropertyFacts Facts;Facts.Readable=Index!=2;Facts.Writeable=Index==1;Facts.Editable=Index!=1;
            if(Index==3){Facts.Readable=true;Facts.Writeable=true;Facts.Editable=true;}
            if(Host.Set->SetNativePropertyFacts(*Type,*Property,Facts)!=asEDefinitionResult::Succeeded)return false;
        }
        if(!Host.FinalizeAndFreeze())return false;
        FSourceExecutionInput Input(Source,Host.Context,Host.Set.Get());asCBuilder Builder(Input.Sources,Input.Options);
        const bool Result=Builder.RunThrough();Error=DescribeBuilderFailure(Builder);return Result;
    }
    TEST_CLASS_WITH_FLAGS(NativePropertyEditContexts,"Angelscript.UnitTest.NativeEngine.Sema",
        EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
    {
        TEST_METHOD(EditableReadonlyAndEditOnlyMembersAllowDefaults)
        {
            for(const TCHAR* Field:{TEXT("DefaultOnly"),TEXT("EditOnly")})
            {
                FString Error;const bool Built=Compile(FString::Printf(TEXT("int Run(NativeEditCarrier&inout Value) defaults { Value.%s=17; return Value.%s; }"),Field,Field),Error);
                TestRunner->TestTrue(*FString::Printf(TEXT("Editable native %s must support real defaults assignment/read: %s"),Field,*Error),Built);
            }
        }
        TEST_METHOD(RuntimeWritableNoneditableMemberRejectsDefaultsWrite)
        {
            FString Error;const bool Built=Compile(TEXT("int Run(NativeEditCarrier&inout Value) defaults { Value.RuntimeOnly=17; return Value.RuntimeOnly; }"),Error);
            TestRunner->TestFalse(TEXT("Native runtime write permission does not grant defaults edit permission"),Built);
        }
        TEST_METHOD(OrdinaryReadonlyAndEditOnlyMembersStayRestricted)
        {
            FString Error;
            TestRunner->TestFalse(TEXT("Native read-only member rejects ordinary assignment"),Compile(TEXT("int Run(NativeEditCarrier&inout Value){ Value.DefaultOnly=17; return Value.DefaultOnly; }"),Error));
            TestRunner->TestFalse(TEXT("Native edit-only member rejects ordinary read"),Compile(TEXT("int Run(NativeEditCarrier&inout Value){ return Value.EditOnly; }"),Error));
        }
        TEST_METHOD(NativeConstFieldCannotBeWrittenInDefaults)
        {
            FString Error;
            TestRunner->TestFalse(TEXT("Editable metadata does not remove const from a native property type"),Compile(TEXT("int Run(NativeEditCarrier&inout Value) defaults { Value.ConstField=17; return Value.ConstField; }"),Error));
        }
        TEST_METHOD(OrdinaryWritesAndConstDefaultsReceiversKeepTheirBoundaries)
        {
            FString Error;
            TestRunner->TestTrue(TEXT("Ordinary writable member retains runtime writes"),Compile(TEXT("int Run(NativeEditCarrier&inout Value){ Value.RuntimeOnly=17; return Value.RuntimeOnly; }"),Error));
            TestRunner->TestFalse(TEXT("Defaults permission cannot mutate a const receiver"),Compile(TEXT("int Run(const NativeEditCarrier&in Value) defaults { Value.DefaultOnly=17; return Value.DefaultOnly; }"),Error));
        }
    };
}
#endif
