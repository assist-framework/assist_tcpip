@plugins:
    assist_sofa, Sofa.Component.Mapping.Linear, NetworkPlugin, assist_tcpip
@assist:
    SofaRoot0 : SofaRoot
        @xml [
            <?xml version="1.0"?>
            <Node name="root" gravity="0 -10 0" dt="0.1"  >
                <VisualStyle displayFlags="showCollisionModels" />
            
                
                
                
                <NetworkServer listening="true" port="13001" address="127.0.0.1" />
            
                <TCPserver name ="server" socket = "socket" />
            
            
                <RemoteObjectStreamer socket="server.socket" />
                  
            
                <Node name="Patient1" activated="true" >
                    <EulerImplicitIntegrationScheme rayleighStiffness="0.1"  rayleighMass="0.1" vdamping="2" />
                    <CGLinearSolver name="solver" iterations="150" tolerance="1e-5" threshold="1e-5" />
                    
                    <MeshGmshLoader name="loader" filename="../../assets/mesh/liver.msh"/>
                    <TetrahedronSetTopologyContainer name="Topology" src="@loader" />
                    
                    <MechanicalObject name="State3D" position="@loader.position" />
                    
                    <UniformMass totalMass="5"/>
                    <MTetrahedronFEMForceField name="TetrahedronFEMForceField" poissonRatio="0.4" youngModulus="5000" />
                    
                    <BoxROI name="assistBoxROI1" box="0 -10 -10 10 10 10" />
                    <FixedProjectiveConstraint name="BoxConstraint" indices="@assistBoxROI1.indices" />
                    <UniformMass name="UniformMass" vertexMass="1"/>
                    
                    <Node name="CollisionSurface">
                        <MeshOBJLoader name="loader" filename="../../assets/mesh/liver.obj"/>
                        <TriangleSetTopologyContainer name="Container" src="@loader" />
                        
                        <MechanicalObject name="surfaceDOFs" />            
                        <RemotePositionObject objectName="Liver" position="@surfaceDOFs.position" />
            			<RemoteTriangleObject objectName="Liver" triangles="@Container.triangles" activate="false" />
            			
                        <TriangleCollisionModel />
                        
                        <BarycentricMapping />
                    </Node>
                    
                    
                </Node>
            </Node>
        ]
