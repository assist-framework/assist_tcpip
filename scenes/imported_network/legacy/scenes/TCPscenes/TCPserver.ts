@plugins:
    assist_sofa, NetworkPluin, Sofa.GL.Component.Rendering3D
@assist:
    SofaRoot0 : SofaRoot
        @xml [
            <?xml version="1.0"?>
            
            <Node name="root" dt="0.01" gravity="0 0 0" >
                
            
            <!-- 	<UDPserver name = "server" port= "1234" socket="socket" /> -->
                <TCPserver name = "server" port= "1234" socket="socket" />
            
            	<SceneStreamer socket="@server.socket" />
            
            	<Node name="Liver">
            		<EulerImplicitSolver name="EulerImplicit" rayleighMass="0.1" rayleighStiffness="0.1" />
            		<CGLinearSolver name="CGLinearSolver" template="EigenSparseMatrixd" iterations="100" tolerance="1e-09" threshold="1e-09" />
            		
            		<MeshGmshLoader name="loader" filename="../../assets/mesh/liver.msh"/>
            		<MeshTopology name="Topology" tetrahedra="@loader.tetrahedra" />
            		<MechanicalObject name="State3D" position="@loader.position" />
            
                    <TetrahedronFEMForceField name="TetrahedronFEMForceField" poissonRatio="0.4" youngModulus="5000" />
            		<BoxConstraint name="BoxConstraint" box="0 -10 -10 10 10 10"/>
            		<UniformMass name="UniformMass" vertexMass="1"/>
            
            		<Node name="Surface">
            				<MeshOBJLoader name="loader" filename="../../assets/mesh/liver.obj"/>
            				<OglModel name="visu" color="0 1 0" position="@loader.position" triangles="@loader.triangles"/>
            				<BarycentricMapping name="BarycentricMapping"/>
            				
            		</Node>
            		
            		<NetworkPosition networkName="liver" position="@Surface/visu.position" />
            		<NetworkTriangle networkName="liver" triangles="@Surface/loader.triangles" />
            	</Node>
            	
            	
            	<Node name="Rigid">
            		<NetworkRigid networkName="rigid" rigidBody="1 2 4 0 0 0 1" />
            	</Node>
            </Node>
        ]
