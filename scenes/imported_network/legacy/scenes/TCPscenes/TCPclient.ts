@plugins:
    assist_sofa, NetworkPlugin, OptiTrackPlugin
    assist_tcpip
@assist:
    SofaRoot0 : SofaRoot
        @xml [
            <?xml version="1.0"?>
            
            <Node name="root" dt="0.01" gravity="0 0 0" >
            
                
            <!--    -->
                    <VisualStyle displayFlags="showCollisionModels" />
            
            <!-- 	<UDPclient name="server" host="192.168.1.41" port="1234" printLog="1" /> -->
            <!--         <TCPclient name="server" host="192.168.122.28" port="1234" /> -->
            		<TCPclient name="server" host="127.0.01" port="1234" />
                    <SceneReceiver socket="@server.socket" />
            
            <!--        <RemoteObject name="rigid">-->
            
            </Node>
        ]
