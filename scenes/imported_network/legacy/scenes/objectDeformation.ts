@plugins:
    assist_sofa, Sofa.Component.Mapping.Linear, RegistrationConstraint, ConstraintGeometry, CollisionAlgorithm, SperryPlugin, ConectPlugin, Sofa.Component.Engine.Select, Sofa.Component.Constraint.Projective, assist_tcpip
@assist:
    SofaRoot0 : SofaRoot
        @xml [
            <?xml version="1.0"?>
            <Node name="root" gravity="0 -10 0" dt="0.1"  >
                <VisualStyle displayFlags="showCollisionModels showBehaviorModels showForceFieldsModels" />
                
                
                
                
                
                
            
            
            <!--    <NetworkServer listening="true" port="13001" address="127.0.0.1" />-->
            
            
            
                <Node name="CoarseGrid" >
                        <RegularGridTopology name="HexaTop" n="10 10 10" min="-0.050 -0.050 -0.100" max="0.050 0.050 0" />
                        <TetrahedronSetTopologyContainer name="TetraContainer" position="@HexaTop.position" />
                        <TetrahedronSetTopologyModifier name="Modifier"/>
                        <MechanicalObject name="mstate" template="Vec3d" showIndices="false" />
                        <Hexa2TetraTopologicalMapping input="@HexaTop" output="@TetraContainer" swapping="true" />
                </Node>
            
                <Node name="Mesh1">
                <VisualStyle displayFlags="showCollisionModels" />
                    <EulerImplicitIntegrationScheme rayleighMass="0.1" rayleighStiffness="0.1"/>
                    <SparseLDLSolver name="ldl" template="CompressedRowSparseMatrixMat3x3d" printLog="false"/>
            
                    <TetrahedronSetTopologyContainer position="@../CoarseGrid/HexaTop.position" tetrahedra="@../CoarseGrid/TetraContainer.tetrahedra" name="Container"  />
                    <TetrahedronSetTopologyModifier name="Modifier"/>
                    <!-- Legacy TetrahedronSetTopologyAlgorithms was removed in SOFA 20.12.
                         Topology container, modifier and geometry algorithms are retained.
                         Migration pending official load-only regression. -->
                    <TetrahedronSetGeometryAlgorithms />
            
                    <MechanicalObject name="mstate" src="@Container" template="Vec3d" showIndices="false" />
                    <CurrentStrain name="CurrentStrain" mstate="@mstate" topology="@Container" />
                    <MeshMatrixMass totalMass="1.0"/>
                    <PointGeometry name='WholeGeom' mstate="@mstate" drawRadius="0"/>
                    <TetrahedronFEMForceField name="ForceField" youngModulus="6000" poissonRatio="0.49" listening="true" method="svd" computeVonMisesStress="0"/>
            
                    <Node name='Point'>
                        <PointSetTopologyContainer name='Container'/>
                        <MechanicalObject name="mstate" position='0 0 0' template="Vec3d" showIndices="false" />
            
                        <BarycentricMapping/>
                    </Node>
                    <MaxMotionForcefield name="Quant" forceN="0 0 1" drawScale='0'  maxIter="100000000" youngModulus='6000'  strain="0.30" method="0" start='0' posMarkers="@mstate.position" register="./saveDataValidation.bin" />
                <!--            <DrawTrianglesComponent maxVonMisesPerNode="@Quant.moveQuant" triangles="@Container.triangles" maxStress="0.01" />-->
            
                    <!-- BoxConstraint used to fix the DOFs inside this spatial box. -->
                    <BoxROI name='ROI' box="-0.055 -0.055 -0.105  0.055 0.055 -0.095" drawBoxes="true" />
                    <FixedProjectiveConstraint name='ROIConstraint' indices="@ROI.indices" />
                    <BoxROI name='ROITop' box="-0.055 -0.055 -0.005  0.055 0.055 0.005" drawBoxes="true" />
                    <SubsetGeometry name='TopLayerGeom' wholeGeometry='@WholeGeom' indices='@ROITop.indices' />
                    <LinearSolverConstraintCorrection linearSolver="@ldl" />
                </Node>
            
            </Node>
        ]
