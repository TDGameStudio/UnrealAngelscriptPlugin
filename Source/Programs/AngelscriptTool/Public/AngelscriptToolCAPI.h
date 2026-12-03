#pragma once

#if defined(_WIN32)
	#if defined(ANGELSCRIPTTOOL_EXPORTS)
		#define AS_TOOL_CAPI __declspec(dllexport)
	#else
		#define AS_TOOL_CAPI __declspec(dllimport)
	#endif
#else
	#define AS_TOOL_CAPI __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * Create a resident AngelScript tool workspace.
 * @param HostOrPackPath Optional UTF-8 path to ModuleCache.aspack or HostSnapshot.asdef (nullptr or "" for auto-discovery)
 * @param ScriptRoot     Optional UTF-8 path to project Script/ directory
 * @param OutError       Optional output pointer receiving a heap-allocated UTF-8 error string on failure (free with as_tool_free_string)
 * @return Opaque workspace handle, or nullptr on failure
 */
AS_TOOL_CAPI void* as_tool_create(const char* HostOrPackPath, const char* ScriptRoot, char** OutError);

/**
 * Run static type checking and optional AST static checks.
 * @param Handle              Workspace handle from as_tool_create
 * @param TargetFilesJson     Optional UTF-8 JSON array of file paths (e.g. "[\"Foo.as\"]"), or nullptr/""/"[]" to check all files under ScriptRoot
 * @param bEnableStaticChecks Non-zero to run AST static checks, zero to skip
 * @return Heap-allocated UTF-8 JSON string (free with as_tool_free_string)
 */
AS_TOOL_CAPI char* as_tool_check(void* Handle, const char* TargetFilesJson, int bEnableStaticChecks);

/**
 * Inspect a type, function, or global symbol.
 * @param Handle     Workspace handle from as_tool_create
 * @param SymbolName UTF-8 symbol name (e.g. "FVector", "AActor")
 * @return Heap-allocated UTF-8 JSON string (free with as_tool_free_string)
 */
AS_TOOL_CAPI char* as_tool_inspect(void* Handle, const char* SymbolName);

/**
 * List symbols matching an optional wildcard filter.
 * @param Handle     Workspace handle from as_tool_create
 * @param FilterGlob Optional UTF-8 wildcard pattern (e.g. "FVector*"), or nullptr/"" for all
 * @param MaxResults Maximum number of symbols to return (<= 0 uses default 500)
 * @return Heap-allocated UTF-8 JSON string (free with as_tool_free_string)
 */
AS_TOOL_CAPI char* as_tool_symbols(void* Handle, const char* FilterGlob, int MaxResults);

/**
 * Free a UTF-8 string returned by any as_tool_* function.
 */
AS_TOOL_CAPI void as_tool_free_string(char* Str);

/**
 * Destroy a workspace handle created by as_tool_create.
 */
AS_TOOL_CAPI void as_tool_destroy(void* Handle);

#ifdef __cplusplus
}
#endif
