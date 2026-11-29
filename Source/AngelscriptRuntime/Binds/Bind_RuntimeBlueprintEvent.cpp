#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "AngelscriptType.h"
#include "UObject/GCObject.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace
{
    // A complete call owns its values. Nested ProcessEvent calls never share a
    // pending argument stack, and GC can see objects in the reflected buffer.
    struct FBlueprintEventParameters final : FGCObject
    {
        TObjectPtr<UObject> Object;
        TObjectPtr<UFunction> Function;
        FStructOnScope Values;

        FBlueprintEventParameters(UObject* InObject, UFunction* InFunction)
            : Object(InObject), Function(InFunction), Values(InFunction) {}

        void AddReferencedObjects(FReferenceCollector& Collector) override
        {
            Collector.AddReferencedObject(Object);
            Collector.AddReferencedObject(Function);
            Collector.AddPropertyReferences(Function.Get(), Values.GetStructMemory(), Object.Get());
        }
        FString GetReferencerName() const override { return TEXT("Angelscript Blueprint event parameters"); }
    };

    struct FBlueprintEventArgument
    {
        FProperty* Property;
        void* Address;
        int32 TypeId;

        void Copy(void* Buffer, bool bToScript) const
        {
            void* Native = Property->ContainerPtrToValuePtr<void>(Buffer);
            if (const auto* Boolean = CastField<FBoolProperty>(Property))
            {
                if (bToScript) *static_cast<bool*>(Address) = Boolean->GetPropertyValue(Native);
                else Boolean->SetPropertyValue(Native, *static_cast<bool*>(Address));
            }
            else if (const auto* Object = CastField<FObjectPropertyBase>(Property))
            {
                if (bToScript) *static_cast<UObject**>(Address) = Object->GetObjectPropertyValue(Native);
                else Object->SetObjectPropertyValue(Native, *static_cast<UObject**>(Address));
            }
            else if (Property->IsA<FFloatProperty>() && TypeId == asTYPEID_FLOAT64)
            {
                if (bToScript) *static_cast<double*>(Address) = *static_cast<float*>(Native);
                else *static_cast<float*>(Native) = static_cast<float>(*static_cast<double*>(Address));
            }
            else Property->CopyCompleteValue(bToScript ? Address : Native, bToScript ? Native : Address);
        }
    };

    template<bool HasReturn>
    void InvokeBlueprintEvent(asIScriptGeneric* Call)
    {
        auto Fail = [](const char* Message) { FAngelscriptEngine::Throw(Message); };
        FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(Call->GetEngine());
        if (!IsInGameThread() || !Owner)
        {
            Fail("Blueprint events require the owning runtime on the game thread.");
            return;
        }
        UObject* Object = static_cast<UObject*>(Call->GetArgObject(0));
        const FName* Name = static_cast<const FName*>(Call->GetArgAddress(1));
        UFunction* Function = IsValid(Object) && Name ? Object->FindFunction(*Name) : nullptr;
        // RPCs use the same generated wrapper while remaining non-overridable.
        // Their FUNC_Net flag selects native ProcessEvent callspace routing.
        if (!Function || !Function->HasAnyFunctionFlags(FUNC_BlueprintEvent | FUNC_Net) || Function->HasAnyFunctionFlags(FUNC_Static))
        {
            Fail("Blueprint event target is missing or is not an instance event.");
            return;
        }

        FAngelscriptEngineScope Scope(*Owner, Object);
        TArray<FBlueprintEventArgument, TInlineAllocator<17>> Arguments;
        int32 Index = 2;
        FProperty* ReturnProperty = Function->GetReturnProperty();
        if ((ReturnProperty != nullptr) != HasReturn)
        {
            Fail("Blueprint event return signature does not match the script call.");
            return;
        }
        for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
        {
            FProperty* Property = *It;
            const bool IsReturn = Property == ReturnProperty;
            const int32 ArgumentIndex = IsReturn ? Call->GetArgCount() - 1 : Index++;
            if (ArgumentIndex < 2 || ArgumentIndex >= Call->GetArgCount() - (HasReturn && !IsReturn ? 1 : 0))
            {
                Fail("Blueprint event argument count does not match the script call.");
                return;
            }
            const int32 TypeId = Call->GetArgTypeId(ArgumentIndex);
            FAngelscriptTypeUsage Type = FAngelscriptTypeUsage::FromTypeId(TypeId);
            Type.bIsReference = !IsReturn && Property->HasAnyPropertyFlags(CPF_ReferenceParm);
            Type.bIsConst = Property->HasAnyPropertyFlags(CPF_ConstParm);
            void* Address = Call->GetArgAddress(ArgumentIndex);
            const auto Match = IsReturn ? FAngelscriptType::EPropertyMatchType::OverrideReturnValue
                : FAngelscriptType::EPropertyMatchType::OverrideArgument;
            if (!Address || !Type.IsValid() || !Type.MatchesProperty(Property, Match))
            {
                Fail("Blueprint event argument type does not match its reflected property.");
                return;
            }
            Arguments.Add({Property, Address, TypeId});
        }
        if (Index + (HasReturn ? 1 : 0) != Call->GetArgCount())
        {
            Fail("Blueprint event argument count does not match the script call.");
            return;
        }

        FBlueprintEventParameters Parameters(Object, Function);
        void* Buffer = Parameters.Values.GetStructMemory();
        for (const auto& Argument : Arguments)
            if (Argument.Property != ReturnProperty) Argument.Copy(Buffer, false);
        Object->ProcessEvent(Function, Buffer);
        for (const auto& Argument : Arguments)
            if (Argument.Property == ReturnProperty || (Argument.Property->HasAnyPropertyFlags(CPF_OutParm)
                && !Argument.Property->HasAnyPropertyFlags(CPF_ConstParm))) Argument.Copy(Buffer, true);
    }
}

AS_FORCE_LINK const FAngelscriptBind Bind_RuntimeBlueprintEvents(
    TEXT("BlueprintEvents.RuntimeInvocation"), EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        FString Arguments;
        for (int32 Count = 0; Count <= 16; ++Count)
        {
            const FString VoidSignature = TEXT("void __AS_InvokeBlueprintEvent(const UObject Object, const FName& Name") + Arguments + TEXT(")");
            const FString ReturnSignature = TEXT("void __AS_InvokeBlueprintEventReturn(const UObject Object, const FName& Name") + Arguments + TEXT(", ?&inout Result)");
            Binds.BindGlobalFunctionDirectForTarget(TCHAR_TO_UTF8(*VoidSignature), asFUNCTION(InvokeBlueprintEvent<false>),
                asCALL_GENERIC, ASAutoCaller::FunctionCaller::Make(), nullptr);
            Binds.BindGlobalFunctionDirectForTarget(TCHAR_TO_UTF8(*ReturnSignature), asFUNCTION(InvokeBlueprintEvent<true>),
                asCALL_GENERIC, ASAutoCaller::FunctionCaller::Make(), nullptr);
            Arguments += FString::Printf(TEXT(", ?&inout Arg%d"), Count);
        }
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_RuntimeBlueprintEvent() { return 1; } }
