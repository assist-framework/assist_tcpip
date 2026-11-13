@plugins:
    assist_sofa, ConectToRobotPlugin, ConstraintGeometry, NeedleConstraint, ConectToOptiTrack, ConectPlugin, SofaCUDA, SofaCUDADev, SofaAsyncSolvers, SofaCUDASolvers, RegistrationConstraint, NetworkPluin, BoundaryConditionsPlugin
    assist_tcpip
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
            
            	<Node name="markers" >
                            <PointSetTopologyContainer name="Container" position="@../motiveData.trackedMarkers"/>
            		<PointSetTopologyModifier name="Modifier" />	
            		<MechanicalObject template="Vec3d" name="MO" position=" "/>     
            		<PointGeometry name="markers" />
                            <MirDetect name="MirData" listening= "1" from="markers"/>
                            <RemoteMir name="MIR" state="MO" matrix="@MirData.rotationMatrix" center="@MirData.Center"/>
            		<EngineToTopology name="pointsTopo" position="@../motiveData.trackedMarkers" />        
            		<SphereCollisionModel radius="0.001" color="1 0 1 1" />
            	</Node>
                    
            </Node>
        ]
