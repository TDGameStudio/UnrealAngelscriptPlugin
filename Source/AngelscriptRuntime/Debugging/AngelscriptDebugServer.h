#pragma once

#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include "Sockets.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"

#include "Debugging/AngelscriptDebugSession.h"

struct FAngelscriptEngine;
class FJsonObject;

/**
 * Serializes a JSON payload into a standard DAP wire frame:
 *   Content-Length: <utf8-byte-length>\r\n\r\n<utf8-json-payload>
 */
ANGELSCRIPTRUNTIME_API bool SerializeDapFrame(const FString& JsonPayload, TArray<uint8>& OutBuffer);

/**
 * Attempts to parse one complete DAP wire frame from InOutBuffer.
 * Returns false only on malformed framing (invalid header or length out of bounds).
 * When incomplete, returns true with bOutHasFrame = false and leaves InOutBuffer intact.
 */
ANGELSCRIPTRUNTIME_API bool TryParseDapFrame(
	TArray<uint8>& InOutBuffer,
	FString& OutJsonPayload,
	bool& bOutHasFrame,
	FString* OutError = nullptr);

/**
 * Standard Debug Adapter Protocol (DAP) TCP server for Angelscript.
 * Speaks Content-Length framed JSON over TCP directly to VS Code or any DAP client.
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptDebugServer
{
public:
	using FFileBreakpoints = FAngelscriptFileBreakpoints;
	static constexpr int32 DATA_BREAKPOINT_HARDWARE_LIMIT = FAngelscriptDebugSession::DATA_BREAKPOINT_HARDWARE_LIMIT;

	FAngelscriptDebugServer(FAngelscriptEngine* InOwnerEngine, int32 Port);
	~FAngelscriptDebugServer();

	FAngelscriptDebugServer(const FAngelscriptDebugServer&) = delete;
	FAngelscriptDebugServer& operator=(const FAngelscriptDebugServer&) = delete;

	FAngelscriptEngine* GetOwnerEngine() const { return OwnerEngine; }
	FAngelscriptEngine& GetEngine() const;
	uint16 GetListeningPort() const;
	bool IsListening() const;

	FAngelscriptDebugSession& GetSession() { return Session; }
	const FAngelscriptDebugSession& GetSession() const { return Session; }

	bool HasAnyClients() const { return Clients.Num() != 0; }
	bool HasConfiguredClient() const { return bHasConfiguredClient; }

	/**
	 * Blocks (pumping TCP messages) until a DAP client completes configurationDone
	 * or TimeoutSeconds elapses. Returns true if a client attached and configured.
	 */
	bool WaitForClientAttached(double TimeoutSeconds);

	void Tick();
	void ProcessMessages();
	void SleepForCommunicate(float Duration);

	// Forwarding hooks to FAngelscriptDebugSession.
	void ProcessScriptLine(asCContext* Context) { Session.ProcessScriptLine(Context); }
	void ProcessScriptStackPop(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd)
	{
		Session.ProcessScriptStackPop(Context, OldStackFrameStart, OldStackFrameEnd);
	}
	void ProcessException(asIScriptContext* Context) { Session.ProcessException(Context); }
	void PauseExecution(const FAngelscriptStoppedInfo* StopInfo = nullptr) { Session.PauseExecution(StopInfo); }
	void ReapplyBreakpoints() { Session.ReapplyBreakpoints(); }
	void ClearAllBreakpoints() { Session.ClearAllBreakpoints(); }
	void ClearAllDataBreakpoints() { Session.ClearAllDataBreakpoints(); }

	bool GetDebuggerValue(const FString& Path, FDebuggerValue& Value, int32* InOutFrame = nullptr, TArray<FDebuggerValue>* OutInnerValues = nullptr)
	{
		return Session.GetDebuggerValue(Path, Value, InOutFrame, OutInnerValues);
	}
	bool GetDebuggerScope(const FString& Path, FDebuggerScope& Scope)
	{
		return Session.GetDebuggerScope(Path, Scope);
	}

	/** Emits compiler diagnostics to connected DAP clients as standard DAP output events. */
	void EmitCompileDiagnostics(
		const FString& Filename,
		const TArray<FAngelscriptDebugDiagnosticEntry>& Diagnostics,
		FSocket* TargetClient = nullptr);

private:
	FAngelscriptEngine* OwnerEngine = nullptr;
	FAngelscriptDebugSession Session;

public:
	// Direct references to authoritative session state for runtime/JIT/StateDump callers.
	TAtomic<bool>& bBreakNextScriptLine;
	bool& bPauseRequested;
	bool& bIsPaused;
	bool& bIsEvaluatingDebuggerWatch;
	bool& bIsDebugging;
	float& MaxPauseTimeoutSeconds;
	int32& BreakpointCount;
	TMap<FString, TSharedPtr<FFileBreakpoints>>& Breakpoints;
	TArray<FAngelscriptDataBreakpoint>& DataBreakpoints;

private:
	struct FQueuedMessage
	{
		TArray<uint8> Buffer;
		double FirstTry = -1.0;
	};

	struct FVariableRefEntry
	{
		FString Path;
		int32 FrameId = 0;
	};

	FSocket* ListenSocket = nullptr;
	FIPv4Endpoint ListenEndpoint;
	TQueue<FSocket*, EQueueMode::Mpsc> PendingClients;
	TArray<FSocket*> Clients;
	TArray<FSocket*> ClientsThatAreDebugging;
	TMap<FSocket*, TArray<uint8>> ReceivedMessageBuffers;
	TMap<FSocket*, TArray<FQueuedMessage>> QueuedSends;

	int32 NextDapSeq = 1;
	int32 NextVariableReference = 1;
	TMap<int32, FVariableRefEntry> VariableReferences;
	bool bHasConfiguredClient = false;

	bool HandleConnectionAccepted(FSocket* ClientSocket, const FIPv4Endpoint& ClientEndpoint);
	void RemoveClientState(FSocket* Client, bool bResetDebugStateIfLastDebuggingClient);
	void CloseAndDestroyClient(FSocket*& Client);
	void ResetClientStateForShutdown();
	void TrySendingMessages(FSocket* Client);

	void HandleDapMessage(const FString& JsonPayload, FSocket* Client, bool& bOutShouldDisconnect);
	void SendDapJsonToClient(FSocket* Client, const TSharedRef<FJsonObject>& JsonObj);
	void SendDapJsonToAll(const TSharedRef<FJsonObject>& JsonObj);

	void SendDapResponse(
		FSocket* Client,
		int32 RequestSeq,
		const FString& Command,
		bool bSuccess,
		const TSharedPtr<FJsonObject>& Body = nullptr,
		const FString& ErrorMessage = FString());

	void SendDapEvent(
		FSocket* TargetClient,
		const FString& EventName,
		const TSharedPtr<FJsonObject>& Body = nullptr);

	int32 RegisterVariableReference(const FString& Path, int32 FrameId);
	void ClearVariableReferences();
};
