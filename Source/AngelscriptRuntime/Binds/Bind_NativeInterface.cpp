#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptTypeBindInfoReflection.h"
#include "Core/AngelscriptReflectionMetadata.h"
#include "Binds/BlueprintCallableReflectiveFallback.h"
#include "UObject/Interface.h"
#include "UObject/UnrealType.h"

namespace
{
    void CallNativeInterface(asIScriptGeneric* Call)
    {
        FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(Call->GetEngine());
        UFunction* Declaration = static_cast<UFunction*>(Call->GetAuxiliary());
        UObject* Object = static_cast<UObject*>(Call->GetObject());
        if (!IsInGameThread() || !Owner || !IsValid(Object) || !Declaration
            || !Object->GetClass()->ImplementsInterface(Declaration->GetOuterUClass()))
        {
            FAngelscriptEngine::Throw("Interface call requires a live implementing object and its owning runtime.");
            return;
        }
        FAngelscriptEngineScope Scope(*Owner, Object);
        UFunction* Function = Object->FindFunction(Declaration->GetFName());
        if (Function && !Function->IsSignatureCompatibleWith(Declaration))
        {
            FAngelscriptEngine::Throw("Interface implementation does not match the declared signature.");
            return;
        }
        // Script/Blueprint implementations have an object UFunction. Native-only
        // implementations use the interface thunk; UFunction::Invoke adjusts its
        // receiver to the native interface address, including nonzero offsets.
        if (!Function) Function = Declaration;
        if (!InvokeReflectionFallbackFromGenericCall(Call, Object, Function))
            FAngelscriptEngine::Throw("Interface reflected invocation failed.");
    }
}

AS_FORCE_LINK const FAngelscriptBind Bind_NativeInterfaceMethods(
    TEXT("UObject.NativeInterfaceMethods"), EAngelscriptBindPhase::ReflectionBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        FAngelscriptBindState& State = Binds.GetTargetBindState();
        TArray<UObject*> Interfaces;
        for (UClass* Class : State.UObjectTypeSnapshot)
            if (Class && Class->HasAnyClassFlags(CLASS_Interface)) Interfaces.Add(Class);
        if (Interfaces.IsEmpty()) return;
        FString Error;
        if (!FAngelscriptTypeBindInfoReflection::Capture(Interfaces, FAngelscriptBindRecordingPolicy{},
            State.NativeInterfaceSnapshot, Error))
        {
            State.bDirectBindFailed = true; State.DirectBindFailureDiagnostic = Error; return;
        }
        for (const auto& Type : State.NativeInterfaceSnapshot->GetTypes())
        {
            if (!Type.bEligible || Type.Kind != EAngelscriptReflectedKind::Interface
                || !Interfaces.Contains(Type.NativeType)) continue;
            for (const auto& Function : Type.Functions)
            {
                if (!Function.bEligible || Function.bStatic || !Function.NativeFunction
                    || Function.NativeFunction->NumParms > 16
                    || FAngelscriptReflectionMetadata::Has(Function.NativeFunction, TEXT("CustomThunk"))) continue;
                FString Declaration;
                if (!FAngelscriptTypeBindInfoReflection::MakeFunctionDeclaration(Function,
                    *State.NativeInterfaceSnapshot, Declaration, Error))
                {
                    State.bDirectBindFailed = true; State.DirectBindFailureDiagnostic = Error; return;
                }
                if (Function.NativeFunction->HasAnyFunctionFlags(FUNC_Const)) Declaration += TEXT(" const");
                // Other native modules can reference types outside the captured
                // Host surface. Admit only signatures this Host can materialize.
                if (!Binds.CanResolveHostFunctionSignature(TCHAR_TO_UTF8(*Declaration))) continue;
                Binds.BindMethodDirectForTarget(TCHAR_TO_UTF8(*Type.Declaration.Name), TCHAR_TO_UTF8(*Declaration),
                    asFUNCTION(CallNativeInterface), asCALL_GENERIC, ASAutoCaller::FunctionCaller::Make(), Function.NativeFunction);
                if (Binds.HasRegistrationFailure()) return;
            }
        }
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_NativeInterface() { return 1; } }
