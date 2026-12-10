/**
 * @summary Audit PacketHandler component pipelines on active UNetConnections to verify encryption, handshake, and compression overhead.
 * @topic CodeMode, GameTest, Game, Networking, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin inspect-packet-handler-component-pipeline
 * @summary Inspect each UNetConnection PacketHandler state, active handler components, and reserved overhead bits per packet.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for PacketHandler pipeline audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

TArray<UNetConnection> Connections;
if (NetDriver.ServerConnection != nullptr)
{
	Connections.Add(NetDriver.ServerConnection);
}
for (int32 Index = 0; Index < NetDriver.ClientConnections.Num(); ++Index)
{
	if (NetDriver.ClientConnections[Index] != nullptr)
	{
		Connections.Add(NetDriver.ClientConnections[Index]);
	}
}

int32 MissingHandlerCount = 0;
FJsonArray Pipelines;

for (int32 Index = 0; Index < Connections.Num(); ++Index)
{
	UNetConnection Conn = Connections[Index];
	FPacketHandlerInfo HandlerInfo = NetDebug::InspectPacketHandler(Conn);

	FJsonObject Row;
	Row.SetStringField("address", Conn.LowLevelDescribe());
	Row.SetBoolField("hasHandler", HandlerInfo.bHasHandler);
	Row.SetBoolField("isInitialized", HandlerInfo.bIsInitialized);
	Row.SetNumberField("reservedPacketBits", HandlerInfo.MaxReservedPacketBits);

	FJsonArray ComponentNames;
	for (int32 CompIdx = 0; CompIdx < HandlerInfo.ComponentNames.Num(); ++CompIdx)
	{
		ComponentNames.AddString(HandlerInfo.ComponentNames[CompIdx]);
	}
	Row.SetArrayField("components", ComponentNames);
	Pipelines.AddObject(Row);

	if (!HandlerInfo.bHasHandler || !HandlerInfo.bIsInitialized)
	{
		MissingHandlerCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedConnections", Connections.Num());
Report.SetNumberField("uninitializedHandlerCount", MissingHandlerCount);
Report.SetArrayField("pipelines", Pipelines);

UE_LOGFMT(LogAngelscript, Log, "PacketHandler audit inspected {} connections ({} uninitialized or missing handlers).", Connections.Num(), MissingHandlerCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
