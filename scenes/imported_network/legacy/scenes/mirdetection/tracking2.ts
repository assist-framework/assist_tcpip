@plugins:
    assist_sofa, Sofa.Component.Mapping.Linear, ConectToRobotPlugin, ConstraintGeometry, NeedleConstraint, OptiTrackPlugin, ConectPlugin, SofaCUDA, SofaCUDADev, SofaAsyncSolvers, SofaCUDASolvers, RegistrationConstraint, NetworkPlugin, Sofa.GL.Component.Rendering3D, Sofa.Component.Constraint.Lagrangian.Solver, assist_tcpip
@assist:
    SofaRoot0 : SofaRoot
        @xml [
            <?xml version="1.0"?>
            
            <Node name="root" dt="0.01" gravity="0 0 0" >
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    <NetworkServer />
                    <!--  -->
            
                    <VisualStyle displayFlags="showVisualModels hideBehaviorModels showCollisionModels hideMappings hideForceFields hideWireframe" />
            	<FreeMotionAnimationLoop />
            	<BlockGaussSeidelConstraintSolver tolerance="0.0001" maxIterations="5000" printLog="false" />
                
            	<ConnectToOptiTrack name="motiveData" drawScale="0.002" />     
            	<!-- <LightManager name="lights" ambient="1 1 1 1" listening="true" />            -->
            
            	<!-- <QuaternionHandler name="handler" position="0 0 0 0 0 0 1"/> -->
            	<!-- <MechanicalObject name="ms" template="Rigid" position="@handler.position" showObject="true" /> -->
            
            	<Node name="markers" >
                            <PointSetTopologyContainer name="Container" position="@../motiveData.trackedMarkers"/>
            		<PointSetTopologyModifier name="Modifier" />	
            		<MechanicalObject template="Vec3d" name="MO" position=" "/>        
            		<PointGeometry name="markers" />
            		<EngineToTopology name="pointsTopo" position="@../motiveData.trackedMarkers" />        
            		<SphereCollisionModel radius="0.001" color="1 0 1 1" />
            	</Node>
            	
            	<Node name="FEM">         		 
            		<EulerImplicitIntegrationScheme />
                            <PreconditionedMatrixFreeSystem name="assistPcgSystem1" assemblingRate="10" />
                            <PCGLinearSolver iterations="20" tolerance="1e-9" preconditioner="@solver" use_precond="true" linearSystem="@assistPcgSystem1" />
            		<CudaSparseLDLSolver name="solver" template="CompressedRowSparseMatrixMat3x3f"/>
            
                            <MeshVTKLoader name="loader" filename="../../assets/recovered/liver000.vtu"  />
                            <TetrahedronSetTopologyContainer name="Container" src="@loader" />
                            <TetrahedronSetTopologyModifier name="Modifier"/>
                                    
                            <MechanicalObject name="mstate" template="Vec3d" />
                            <LinearSolverConstraintCorrection linearSolver="@solver" />
                            <TetrahedronFEMForceField name="forceField" youngModulus="1300" poissonRatio="0.4" />
                            <UniformMass totalMass="0.007" /> 
                                    
                            <RWTransform name="transform" filename="calibGel.dat" write="false" />
                            <ObjectHandler rotateAroundBarycenter="false" transform="@transform.transform"  listening="1" drawScale="0.1" />
                     
                            <Node name="markersPosOnGel" >
                                    <VisualStyle displayFlags="showCollisionModels" />
                                    <MeshOBJLoader name="loader" filename="data/meshes/markers_registered_scaled.obj" />
                                    <PointSetTopologyContainer position="@loader.position" />
                                    <MechanicalObject name="dofs" />                   
                                    <PointGeometry name="markersOngel" />
                                    <SphereCollisionModel radius="0.001" color="0 1 0 1" />
                                    <BarycentricMapping listening="true" />                 
                            </Node >
            
                            <!-- <Node name="Visu" tags="Visual" >
                                        <OglModel  name="VisualModel" color="0.6000 0.3000 0.3000 0.9"  filename="data/meshes/parenchyma_scaled.obj" />
                                        <BarycentricMapping name="visual mapping" input="@../mo" output="@VisualModel" />
                            </Node>  -->
                            
            		<Node name="visual" >			
            			<VisualStyle displayFlags="showCollisionModels showWireframe" />
            			<MeshTopology filename="data/meshes/parenchyma_scaled.obj" name="loader" />
            			<!-- <OglModel color="1.000 1.000 1.000 0.6" name="visualModel" /> -->
            			<MechanicalObject name="mo" />
                                    <RemoteObject name="liver" state="mo" />
            			<!-- <Triangle color="1 1 1 0.3" /> -->			
            			<Node >
            				<OglModel color="0.6000 0.3000 0.3000 1" name="visualModel" position="@../mo.position" triangles="@../loader.triangles" />
            				<IdentityMapping />
            			</Node>             
            			<BarycentricMapping />   
                            </Node >
            
                    <!-- <OglModel color="1.000 1.000 1.000 0.6" name="visualModel" position="@visual/mo.position" quads="@visual/loader.quads" /> -->
                        
            		<Node name="tumor1" >
            			<MeshTopology filename="data/meshes/tumor1_registered_scaled.obj" name="loader" />
            			<MechanicalObject name="mo" />			
            			<Node>
                                        <OglModel color="1.000 0.000 1.000 1" name="visualModel" position="@../mo.position" triangles="@../loader.triangles" />
                                        <IdentityMapping />
            			</Node>
            			<BarycentricMapping />
                            </Node >
            
            		<Node name="tumor2" >
            			<MeshTopology filename="data/meshes/tumor2_registered_scaled.obj" name="loader" />
            			<MechanicalObject name="mo" />		
            			<Node >
            				<OglModel color="1.000 0.000 1.000 1" name="visualModel" position="@../mo.position" triangles="@../loader.triangles" />
            				<IdentityMapping />
            			</Node>
            			<BarycentricMapping />                 
                            </Node >
            
                            <Node name="vein1" >
            			<MeshTopology filename="../../assets/recovered/hepatic_veins_scaled_centered.obj" name="loader" />
            			<MechanicalObject name="mo" />		
            			<Node >
                                        <OglModel color="0.000 0.000 1.000 1" name="visualModel" position="@../mo.position" triangles="@../loader.triangles" />
                                        <IdentityMapping />
            			</Node>
            			<BarycentricMapping />                 
                            </Node >        
            	
            		<Node name="vein2" >
                                <MeshTopology filename="../../assets/recovered/arteries_scaled_centered.obj" name="loader" />
                                <MechanicalObject name="mo" />		
                                <Node >
                                    <OglModel color="1.000 0.000 0.000 1" name="visualModel" position="@../mo.position" triangles="@../loader.triangles" />
                                    <IdentityMapping />
                                </Node>
                                <BarycentricMapping />                 
                            </Node >   
            
            		  
                    </Node >
            <!--  	<PointCloudConstraintReinit listening="1" dst="FEM/markersPosOnGel/markersOngel" from="../markers/markers" maxForce="0.005" distBinding="0.01" distBindingInit="0.01"  draw_normal_scale="0.02" />  -->
            <!--         <HybridBindConstraint listening="1" dst="FEM/markersPosOnGel/markersOngel" from="../markers/markers" maxForce="0.005" minDist="0.01" minScore="0.01"  draw_normal_scale="0.02"/> -->
                   
                    <PointCloudConstraint listening="1" dst="FEM/markersPosOnGel/markersOngel" from="../markers/markers"  maxForce="0.005" draw_normal_scale="0.02" distBinding="0.03" />
            <!--         <ManualBindConstraint listening="1" dst="FEM/markersPosOnGel/markersOngel" from="../markers/markers"  maxForce="0.005" draw_normal_scale="0.02" distBinding="0.03" /> -->
            </Node>
        ]
