#include "CoreMinimal.h"

struct FAngelscriptFPlatformApplicationMiscBinds
{
	static void ClipboardCopy(const FString& String);
};

#include "AngelscriptBinds.h"

#include "HAL/PlatformApplicationMisc.h"

/**
 * FPlatformApplicationMisc namespace binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void FPlatformApplicationMisc::ClipboardCopy(const FString& Str);                          | Copies Str to the platform clipboard.                                                                                |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void FPlatformApplicationMisc::ClipboardPaste(FString& Dest);                              | Reads platform clipboard text.                                                                                       |
 * |                                                                                            | @param Dest Receives the clipboard contents.                                                                         |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_FPlatformApplicationMisc(
	TEXT("FPlatformApplicationMisc"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (Binds.IsHostTarget()) return;
		FAngelscriptBinds::FNamespace Namespace(Binds, "FPlatformApplicationMisc");
		Binds.BindGlobalFunctionForTarget("void ClipboardCopy(const FString& Str)", &FAngelscriptFPlatformApplicationMiscBinds::ClipboardCopy);
		Binds.BindGlobalFunctionForTarget("void ClipboardPaste(FString&\tDest)", &FPlatformApplicationMisc::ClipboardPaste)
			.NativeFunction("FPlatformApplicationMisc::ClipboardPaste", true);
	});

#include "HAL/PlatformApplicationMisc.h"

void FAngelscriptFPlatformApplicationMiscBinds::ClipboardCopy(const FString& String)
{
	FPlatformApplicationMisc::ClipboardCopy(*String);
}

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FPlatformApplicationMisc() { return 1; } }
