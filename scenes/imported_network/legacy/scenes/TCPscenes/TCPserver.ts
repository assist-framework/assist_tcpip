@plugins:
    assist_sofa, Sofa.Component.Mapping.Linear, assist_optitrack, Sofa.GL.Component.Rendering3D, assist_tcpip
@assist:
    SofaRoot0 : SofaRoot
        @xml [
            <?xml version="1.0"?>
            
            <Node name="root" dt="0.01" gravity="0 0 0" >
                
            
            <!-- 	<UDPserver name = "server" port= "1234" socket="socket" /> -->
                <!-- Historical TCPserver ported to TcpGeometrySceneStreamer: <TCPserver name = "server" port= "1234" socket="socket" /> -->
            
                <!-- Historical SceneStreamer ported to TcpGeometrySceneStreamer: <SceneStreamer socket="@server.socket" /> -->
            
                <Node name="Liver">
                    <EulerImplicitIntegrationScheme name="EulerImplicit" rayleighMass="0.1" rayleighStiffness="0.1" />
                    <CGLinearSolver name="CGLinearSolver" template="CompressedRowSparseMatrixMat3x3d" iterations="100" tolerance="1e-09" threshold="1e-09" />
                    
                    <MeshGmshLoader name="loader" filename="../../assets/mesh/liver.msh"/>
                    <TetrahedronSetTopologyContainer name="Topology" src="@loader" />
		<TetrahedronSetTopologyModifier name="TopologyModifier" />
                    <MechanicalObject name="State3D" position="@loader.position" />
            
                    <TetrahedronFEMForceField name="TetrahedronFEMForceField" poissonRatio="0.4" youngModulus="5000" />
                    <BoxROI name="BoxROI" box="0 -10 -10 10 10 10" />
		<FixedConstraint name="BoxConstraint" indices="@BoxROI.indices" />
                    <UniformMass name="UniformMass" vertexMass="1"/>
            
                    <Node name="Surface">
                            <MeshOBJLoader name="loader" filename="../../assets/mesh/liver.obj"/>
                            <OglModel name="visu" color="0 1 0" position="@loader.position" triangles="@loader.triangles"/>
                            <BarycentricMapping name="BarycentricMapping"/>
                            
                    </Node>
                    
                    <!-- Historical NetworkPosition ported to TcpGeometrySceneStreamer: <NetworkPosition networkName="liver" position="@Surface/visu.position" /> -->
                    <!-- Historical NetworkTriangle ported to TcpGeometrySceneStreamer: <NetworkTriangle networkName="liver" triangles="@Surface/loader.triangles" /> -->
                </Node>
                
                
                <Node name="Rigid">
                    <!-- Historical NetworkRigid ported to TcpGeometrySceneStreamer: <NetworkRigid networkName="rigid" rigidBody="1 2 4 0 0 0 1" /> -->
                </Node>
            </Node>
        ]
        ./Liver/Surface/visu.position > positions
        ./Liver/Surface/loader.triangles > triangles

    // Native replacement for the historical TCPserver, SceneStreamer,
    // NetworkPosition, NetworkTriangle and NetworkRigid objects.
    // A socket is NEVER opened while the scene is loaded at zero steps.
    NativeTcpServer : TcpGeometrySceneStreamer
        .enable_network = false
        .port = 1234
        .rigid_pose = "1 2 4 0 0 0 1"
        .positions ~ SofaRoot0.positions
        .triangles ~ SofaRoot0.triangles
        .signal ~ NativeSofaSignal.fwd

    NativeSofaSignal : SofaSignal
        .visitors = sofa::simulation::UpdateMappingVisitor
        .signal ~ SofaRoot0.root
