#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "as_builder.h"

namespace NativePropertyEditContextTests
{
    struct FSourceExecutionInput
    {
        TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
        AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;

        explicit FSourceExecutionInput(
            const FString& Source,
            TSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> TypeContext,
            asCDefinitions* Host)
        {
            Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("Main.as"), Source));
            Options.StableScope = TEXT("vm-source");
            if (TypeContext.IsValid())
            {
                Options.TypeContext = TypeContext;
            }
            if (Host)
            {
                Options.Dependencies.Add(Host);
            }
        }
    };

    inline FString DescribeBuilderFailure(const asCBuilder& Builder)
    {
        FString Out = FString::Printf(TEXT("stage=%d"), int32(Builder.GetStage()));
        for (uint8 Stage = 0; Stage < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Stage)
        {
            if (const auto* Result = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage)))
            {
                Out += FString::Printf(TEXT(" | %d succ=%d err=%s text=%s"),
                    int32(Stage), Result->Succeeded ? 1 : 0, *Result->Error, *Result->Text);
            }
        }
        return Out;
    }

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
    TEST_CASE("AngelscriptCore.Sema.NativePropertyEditContexts.EditableReadonlyAndEditOnlyMembersAllowDefaults", "[Sema][NativePropertyEditContexts]")
{
            for(const TCHAR* Field:{TEXT("DefaultOnly"),TEXT("EditOnly")})
            {
                FString Error;const bool Built=Compile(FString::Printf(TEXT("int Run(NativeEditCarrier&inout Value) defaults { Value.%s=17; return Value.%s; }"),Field,Field),Error);
                {
                	INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("Editable native %s must support real defaults assignment/read: %s"),Field,*Error)));
                	CHECK(Built);
                }
            }
        }

    TEST_CASE("AngelscriptCore.Sema.NativePropertyEditContexts.RuntimeWritableNoneditableMemberRejectsDefaultsWrite", "[Sema][NativePropertyEditContexts]")
{
            FString Error;const bool Built=Compile(TEXT("int Run(NativeEditCarrier&inout Value) defaults { Value.RuntimeOnly=17; return Value.RuntimeOnly; }"),Error);
            {
            	INFO(TCHAR_TO_UTF8(TEXT("Native runtime write permission does not grant defaults edit permission")));
            	CHECK_FALSE(Built);
            }
        }

    TEST_CASE("AngelscriptCore.Sema.NativePropertyEditContexts.OrdinaryReadonlyAndEditOnlyMembersStayRestricted", "[Sema][NativePropertyEditContexts]")
{
            FString Error;
            {
            	INFO(TCHAR_TO_UTF8(TEXT("Native read-only member rejects ordinary assignment")));
            	CHECK_FALSE(Compile(TEXT("int Run(NativeEditCarrier&inout Value){ Value.DefaultOnly=17; return Value.DefaultOnly; }"),Error));
            }
            {
            	INFO(TCHAR_TO_UTF8(TEXT("Native edit-only member rejects ordinary read")));
            	CHECK_FALSE(Compile(TEXT("int Run(NativeEditCarrier&inout Value){ return Value.EditOnly; }"),Error));
            }
        }

    TEST_CASE("AngelscriptCore.Sema.NativePropertyEditContexts.NativeConstFieldCannotBeWrittenInDefaults", "[Sema][NativePropertyEditContexts]")
{
            FString Error;
            {
            	INFO(TCHAR_TO_UTF8(TEXT("Editable metadata does not remove const from a native property type")));
            	CHECK_FALSE(Compile(TEXT("int Run(NativeEditCarrier&inout Value) defaults { Value.ConstField=17; return Value.ConstField; }"),Error));
            }
        }

    TEST_CASE("AngelscriptCore.Sema.NativePropertyEditContexts.OrdinaryWritesAndConstDefaultsReceiversKeepTheirBoundaries", "[Sema][NativePropertyEditContexts]")
{
            FString Error;
            {
            	INFO(TCHAR_TO_UTF8(TEXT("Ordinary writable member retains runtime writes")));
            	CHECK(Compile(TEXT("int Run(NativeEditCarrier&inout Value){ Value.RuntimeOnly=17; return Value.RuntimeOnly; }"),Error));
            }
            {
            	INFO(TCHAR_TO_UTF8(TEXT("Defaults permission cannot mutate a const receiver")));
            	CHECK_FALSE(Compile(TEXT("int Run(const NativeEditCarrier&in Value) defaults { Value.DefaultOnly=17; return Value.DefaultOnly; }"),Error));
            }
        }

}
