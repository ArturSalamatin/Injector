Injector\Grids\Map\Grids1DMap.hpp:32: struct GridDualStencilsMap
Injector\Grids\Map\Grids1DMap.hpp:35: using cMarginMap1D = Eigen::Map<const DualNodesContainer::Base>;
Injector\Grids\Map\Grids1DMap.hpp:98: struct AxesGridMap
Injector\Grids\Map\Grids1DMap.hpp:101: using cMarginMap1D = Eigen::Map<const ControlVolumesContainer>;
Injector\Grids\Map\Grids1DMap.hpp:104: using Axes = CoordinateType_t; ///< Псевдоним типа координатной оси.
Injector\Grids\Map\Grids2DMap.hpp:40: struct Grid2DMap : public CoordinateSystem2D<typename Grid2D_t::Axes1, typename Grid2D_t::Axes2>
Injector\Grids\Map\Grids2DMap.hpp:44: using cMarginMap2D   = Eigen::Map<const CellVolumeContainer2D>;
Injector\Grids\Map\Grids2DMap.hpp:45: using cMarginMap1D   = Eigen::Map<const typename Grid2D_t::FaceAreaAxes1>;
Injector\Grids\Map\Grids2DMap.hpp:46: using cMarginMap1D_T = Eigen::Map<const typename Grid2D_t::FaceAreaAxes2>;
Injector\Grids\Map\Grids2DMap.hpp:49: using Base = CoordinateSystem2D<typename Grid2D_t::Axes1, typename Grid2D_t::Axes2>;
Injector\Grids\Map\Grids2DMap.hpp:53: using OriginalGrid = Grid2D_t; ///< Тип исходной двумерной сетки.
Injector\Grids\Map\Grids2DMap.hpp:178: using FaceAreaAxes1 = cMarginMap1D;              ///< Тип отображения площадей граней по первой оси.
Injector\Grids\Map\Grids2DMap.hpp:179: using FaceAreaAxes2 = Grid2D_t::FaceAreaAxes2;  ///< Тип площадей граней по второй оси (без обрезки).
Injector\Grids\Map\Grids2DMap.hpp:191: using Axes1Coordinate_t = decltype(its_first_coord);  ///< Тип осевой сетки по первой оси.
Injector\Grids\Map\Grids2DMap.hpp:192: using Axes2Coordinate_t = decltype(its_second_coord); ///< Тип отображения осевой сетки по второй оси.
Injector\Grids\Map\Grids2DMap.hpp:201: using CylinderGridRock =
Injector\Grids\ConcreteGrids.hpp:24: struct RGrid : public AxesGrid<CoordinateTypes::R_CylCoord>{};
Injector\Grids\ConcreteGrids.hpp:30: struct ZGrid : public AxesGrid<CoordinateTypes::Z>{};
Injector\Grids\ConcreteGrids.hpp:36: struct XGrid : public AxesGrid<CoordinateTypes::X>{};
Injector\Grids\ConcreteGrids.hpp:42: struct YGrid : public AxesGrid<CoordinateTypes::Y>{};
Injector\Grids\CoordinateSystem.hpp:19: struct X;           ///< Декартова ось X. @see CoordinateTypes::X
Injector\Grids\CoordinateSystem.hpp:20: struct Y;           ///< Декартова ось Y. @see CoordinateTypes::Y
Injector\Grids\CoordinateSystem.hpp:21: struct Z;           ///< Декартова ось Z. @see CoordinateTypes::Z
Injector\Grids\CoordinateSystem.hpp:22: struct R_CylCoord;  ///< Радиальная ось цилиндрической системы. @see CoordinateTypes::R_CylCoord
Injector\Grids\CoordinateSystem.hpp:36: struct CoordinateSystem2D
Injector\Grids\CoordinateSystem.hpp:46: using Axes1 = Axes1_t; ///< Тип первой координатной оси.
Injector\Grids\CoordinateSystem.hpp:47: using Axes2 = Axes2_t; ///< Тип второй координатной оси.
Injector\Grids\CoordinateSystem.hpp:53: struct Cartesian2DCoordinates : public
Injector\Grids\CoordinateSystem.hpp:64: struct CylinderCoordinates : public
Injector\Grids\CoordinateSystem.hpp:80: struct CoordinateSystem3D
Injector\Grids\CoordinateSystem.hpp:90: using Axes1 = Axes1_t; ///< Тип первой координатной оси.
Injector\Grids\CoordinateSystem.hpp:91: using Axes2 = Axes2_t; ///< Тип второй координатной оси.
Injector\Grids\CoordinateSystem.hpp:92: using Axes3 = Axes3_t; ///< Тип третьей координатной оси.
Injector\Grids\CoordinateSystem.hpp:98: struct Cartesian3DCoordinates : public
Injector\Grids\CoordinateSystem.hpp:120: concept IStructuredGrid2D = requires {
Injector\Grids\CoordinateTypes.h:32: struct GeneralCoordinate
Injector\Grids\CoordinateTypes.h:86: struct CartesianCoordinate : public GeneralCoordinate
Injector\Grids\CoordinateTypes.h:190: struct X : public CartesianCoordinate
Injector\Grids\CoordinateTypes.h:198: struct Y : public CartesianCoordinate
Injector\Grids\CoordinateTypes.h:206: struct Z : public CartesianCoordinate
Injector\Grids\CoordinateTypes.h:218: struct R_CylCoord : public GeneralCoordinate
Injector\Grids\Defines.h:33: struct custom_vector : public std::vector<T>
Injector\Grids\Defines.h:101: using RealType = double;
Injector\Grids\Defines.h:104: using MeshNodesContainer = Eigen::ArrayX<RealType>;
Injector\Grids\Defines.h:107: using MeshNodesContainerT = Eigen::Array<RealType, 1, -1>;
Injector\Grids\Defines.h:110: using LogValuesContainer = MeshNodesContainer;
Injector\Grids\Defines.h:113: using StepPropertyContainer = Eigen::ArrayX<RealType>;
Injector\Grids\Defines.h:116: using InternalFaceValues = Eigen::ArrayX<RealType>;
Injector\Grids\Defines.h:119: using InternalFaceValuesT = Eigen::Array<RealType, 1, -1>;
Injector\Grids\Defines.h:127: struct DualNodesContainer : public MeshNodesContainer
Injector\Grids\Defines.h:129: using Base = MeshNodesContainer;
Injector\Grids\Defines.h:134: using MeshStepsContainer = MeshNodesContainer;
Injector\Grids\Defines.h:142: struct DualStepsContainer : public MeshNodesContainer
Injector\Grids\Defines.h:159: using ControlVolumesContainer = MeshNodesContainer;
Injector\Grids\Defines.h:162: using CellVolumeContainer2D = Eigen::ArrayXX<RealType>;
Injector\Grids\Defines.h:165: using CellNodesContainer2D = CellVolumeContainer2D;
Injector\Grids\Defines.h:168: using FluxComponentContainer = Eigen::ArrayXX<RealType>;
Injector\Grids\Defines.h:176: using GridNodeValues2D = Eigen::ArrayXX<RealType>;
Injector\Grids\Defines.h:179: using cMapGridNodeValues2D = Eigen::Map<const GridNodeValues2D>;
Injector\Grids\Defines.h:182: using FaceValuesContainer = GridNodeValues2D;
Injector\Grids\Defines.h:189: using ptr = std::shared_ptr<T>;
Injector\Grids\Defines.h:196: using cptr = std::shared_ptr<T>;
Injector\Grids\Defines.h:201: struct Gravity
Injector\Grids\Defines.h:228: struct ScalarParameter
Injector\Grids\Defines.h:263: struct LogParameter
Injector\Grids\Defines.h:298: struct Segment
Injector\Grids\Defines.h:319: struct Box
Injector\Grids\Defines.h:338: struct Steps
Injector\Grids\Defines.h:341: struct Step_R
Injector\Grids\Defines.h:347: struct Step_Z
Injector\Grids\Defines.h:376: struct ICFunctorBase
Injector\Grids\Defines.h:393: struct ICFunctorBase1D
Injector\Grids\GridRefiners.hpp:33: struct EmptyRefiner
Injector\Grids\GridRefiners.hpp:80: struct RefinerVerticle
Injector\Grids\GridRefiners.hpp:205: struct RefinerVerticle_CrossFlow
Injector\Grids\GridRefiners.hpp:377: struct AbstractRefinerRadial
Injector\Grids\GridRefiners.hpp:484: struct RefinerRadial_UniformWellHoles
Injector\Grids\GridRefiners.hpp:485: : public AbstractRefinerRadial
Injector\Grids\GridRefiners.hpp:535: struct RefinerRadial_LogWellHoles
Injector\Grids\GridRefiners.hpp:536: : public AbstractRefinerRadial
Injector\Grids\Grids1D.hpp:38: struct GridDualStencils
Injector\Grids\Grids1D.hpp:171: struct GridDual
Injector\Grids\Grids1D.hpp:372: struct AxesGrid : public GridDual
Injector\Grids\Grids1D.hpp:374: using Axes = CoordinateType_t; ///< Псевдоним типа координатной оси.
Injector\Grids\Grids2D.hpp:44: struct StructuredGrid2D : public CoordinateSystem_t
Injector\Grids\Grids2D.hpp:53: using CoordinateSystem = CoordinateSystem_t;
Injector\Grids\Grids2D.hpp:57: using FaceAreaAxes1 = Eigen::ArrayX<RealType>;
Injector\Grids\Grids2D.hpp:60: using FaceAreaAxes2 = Eigen::Array<RealType, 1, -1>;
Injector\Grids\Grids2D.hpp:65: struct Point
Injector\Grids\Grids2D.hpp:139: StructuredGrid2D(
Injector\Grids\Grids2D.hpp:205: using Axes1Coordinate_t = decltype(its_first_coord); ///< Тип осевой сетки по первой оси.
Injector\Grids\Grids2D.hpp:206: using Axes2Coordinate_t = decltype(its_second_coord); ///< Тип осевой сетки по второй оси.
Injector\Grids\Grids2D.hpp:220: struct StructuredCylinderGrid2DAxisymmetric
Injector\Grids\Grids2D.hpp:221: : public StructuredGrid2D<CylinderCoordinates>
Injector\Grids\Grids2D.hpp:234: StructuredCylinderGrid2DAxisymmetric(
Injector\Grids\Grids2D.hpp:294: struct StructuredXYGrid2D : public StructuredGrid2D<Cartesian2DCoordinates>
Injector\Grids\Grids2D.hpp:306: struct CylinderGridFactory
Injector\Grids\GridsFactory.hpp:31: struct Factory
Injector\History\History.hpp:35: struct InjectorRate
Injector\History\History.hpp:36: : public StepPropertyGrid
Injector\History\History.hpp:55: struct InjectorTemperature
Injector\History\History.hpp:56: : public StepPropertyGrid,
Injector\History\History.hpp:77: struct BottomholePressure
Injector\History\History.hpp:78: : public StepPropertyGrid,
Injector\History\History.hpp:99: struct SurfacePressure
Injector\History\History.hpp:100: : public StepPropertyGrid
Injector\History\History.hpp:124: struct History
Injector\History\History.hpp:132: struct SomeProperty
Injector\History\History.hpp:139: struct Pressure : public SomeProperty {};
Injector\History\History.hpp:142: struct Rate : public SomeProperty {};
Injector\History\History.hpp:145: struct TimeStep : public SomeProperty {};
Injector\History\History.hpp:148: struct StartTime : public SomeProperty {};
Injector\History\History.hpp:160: struct Record
Injector\History\History.hpp:404: struct HistoryFactory
Injector\History\InjectorRegimes.hpp:16: struct InjectorRegimes
Injector\History\TemporalGrid.hpp:27: struct Time : public GeneralCoordinate
Injector\History\TemporalGrid.hpp:63: struct TemporalGridDualStencils : public GridDualStencils
Injector\History\TemporalGrid.hpp:76: struct TemporalGridDual : public GridDual
Injector\History\ZeroRatesFactory.hpp:33: struct ZeroRatesFactory
Injector\Model\Collector\GasCollector.hpp:32: using BaseHydrodynamics =
Injector\Model\Collector\GasCollector.hpp:40: using Hydrodynamics =
Injector\Model\Collector\GasCollector.hpp:57: struct GasRocksProps : public Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>
Injector\Model\Collector\GasCollector.hpp:59: using Base = Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>;
Injector\Model\Collector\GasCollector.hpp:60: using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Collector\GasCollector.hpp:87: using RocksProps = GasProperties::Rocks::GasRocksProps<
Injector\Model\Collector\GasCollector.hpp:105: struct RocksFaceProps
Injector\Model\Collector\LiquidCollector.hpp:32: struct BaseHydrodynamics
Injector\Model\Collector\LiquidCollector.hpp:33: : public Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>
Injector\Model\Collector\LiquidCollector.hpp:35: using Base = Logs::Hydrodynamics::BaseHydrodynamics<Grid1D_t>;
Injector\Model\Collector\LiquidCollector.hpp:70: using Hydrodynamics =
Injector\Model\Collector\LiquidCollector.hpp:88: struct LiquidRocksProps : public Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>
Injector\Model\Collector\LiquidCollector.hpp:90: using Base = Properties::Rocks::CommonBaseRocksProps<Grid2D_t, Base_t>;
Injector\Model\Collector\LiquidCollector.hpp:91: using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Collector\LiquidCollector.hpp:126: using RocksProps = LiquidProperties::Rocks::LiquidRocksProps<Grid2D_t,
Injector\Model\Collector\LiquidCollector.hpp:143: struct RocksFaceProps
Injector\Model\Collector\MediumProperties.hpp:27: struct MediumProperties;
Injector\Model\Collector\MediumProperties.hpp:36: struct MediumProperties<PhasePointProperties::PointGas, Grid2D_Rocks_t>
Injector\Model\Collector\MediumProperties.hpp:38: using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
Injector\Model\Collector\MediumProperties.hpp:115: struct MediumProperties<PhaseFieldProperties::FieldGas, Grid2D_Rocks_t>
Injector\Model\Collector\MediumProperties.hpp:117: using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:33: struct IsPermeableLog
Injector\Model\Collector\SomeCollector.hpp:59: struct CoreSampleLogs
Injector\Model\Collector\SomeCollector.hpp:124: struct HeatSolidLogs
Injector\Model\Collector\SomeCollector.hpp:172: struct HeatMediumLogs : public HeatSolidLogs<Grid1D_t>
Injector\Model\Collector\SomeCollector.hpp:174: using Base = HeatSolidLogs<Grid1D_t>;
Injector\Model\Collector\SomeCollector.hpp:216: using HeatLogs = HeatMediumLogs<Grid1D_t>;
Injector\Model\Collector\SomeCollector.hpp:227: using BaseHydrodynamics = Rocks::CoreSampleLogs<Grid1D_t>;
Injector\Model\Collector\SomeCollector.hpp:236: struct Hydrodynamics
Injector\Model\Collector\SomeCollector.hpp:237: : public Base_t /*BaseHydrodynamics<Grid1D_t>*/
Injector\Model\Collector\SomeCollector.hpp:239: using Base = Base_t /*BaseHydrodynamics<Grid1D_t>*/;
Injector\Model\Collector\SomeCollector.hpp:278: struct CollectorPorosityPermeability
Injector\Model\Collector\SomeCollector.hpp:280: using Grid1D_t = std::decay_t<typename Grid2D_rocks_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:319: struct CommonBaseRocksProps
Injector\Model\Collector\SomeCollector.hpp:321: using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:370: struct HeatProps
Injector\Model\Collector\SomeCollector.hpp:519: struct CollectorFacePermeability
Injector\Model\Collector\SomeCollector.hpp:521: using Grid1D_t = std::decay_t<typename Grid2D_rocks_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:564: struct HeatFaceProps
Injector\Model\Collector\SomeCollector.hpp:625: struct CollectorDataFactory
Injector\Model\Collector\SomeCollector.hpp:627: using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:628: using fluid_type = Gas_t;
Injector\Model\Collector\SomeCollector.hpp:646: struct CollectorDataFactory<GPN::PhasePropertiesJT, Grid2D_Rocks_t>
Injector\Model\Collector\SomeCollector.hpp:648: using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:649: using fluid_type = GPN::PhasePropertiesJT;
Injector\Model\Collector\SomeCollector.hpp:816: struct CollectorDataFactory<PhasePointProperties::PointGas, Grid2D_Rocks_t>
Injector\Model\Collector\SomeCollector.hpp:818: using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:819: using fluid_type = PhasePointProperties::PointGas;
Injector\Model\Collector\SomeCollector.hpp:977: struct CollectorDataFactory<PhaseFieldProperties::FieldGas, Grid2D_Rocks_t>
Injector\Model\Collector\SomeCollector.hpp:979: using Grid1D_t = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:980: using fluid_type = PhaseFieldProperties::FieldGas;
Injector\Model\Collector\SomeCollector.hpp:1137: struct BaseCollectorHeatDataFactory
Injector\Model\Collector\SomeCollector.hpp:1139: using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:1308: struct FaceValueAxes2
Injector\Model\Collector\SomeCollector.hpp:1346: struct FaceValueAxes1
Injector\Model\Collector\SomeCollector.hpp:1387: struct CollectorHeatDataFactory
Injector\Model\Collector\SomeCollector.hpp:1388: : public BaseCollectorHeatDataFactory<Grid2D_t>
Injector\Model\Collector\SomeCollector.hpp:1390: using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
Injector\Model\Collector\SomeCollector.hpp:1391: using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:1392: using fluid_type = Gas_t;
Injector\Model\Collector\SomeCollector.hpp:1577: struct CollectorHeatDataFactory<PhasePointProperties::PointGas, Grid2D_t>
Injector\Model\Collector\SomeCollector.hpp:1578: : public BaseCollectorHeatDataFactory<Grid2D_t>
Injector\Model\Collector\SomeCollector.hpp:1580: using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
Injector\Model\Collector\SomeCollector.hpp:1581: using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:1582: using fluid_type = PhasePointProperties::PointGas;
Injector\Model\Collector\SomeCollector.hpp:1793: struct CollectorHeatDataFactory<PhasePropertiesJT, Grid2D_t>
Injector\Model\Collector\SomeCollector.hpp:1794: : public BaseCollectorHeatDataFactory<Grid2D_t>
Injector\Model\Collector\SomeCollector.hpp:1796: using Base = BaseCollectorHeatDataFactory<Grid2D_t>;
Injector\Model\Collector\SomeCollector.hpp:1797: using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Collector\SomeCollector.hpp:1798: using fluid_type = PhasePropertiesJT;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:27: struct CompressibleGasTempSolverFactory
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:36: struct Capacity
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:93: using FaceValueAxes2 = GPN::FaceValueAxes2;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:96: using FaceValueAxes1 = GPN::FaceValueAxes1;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:107: struct SomeLaplace : public FaceValueAxes_t
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:109: using Base = FaceValueAxes_t;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:158: struct Laplace
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:161: using LaplaceAxes1 = SomeLaplace<FaceValueAxes1, CollectorHeatDataFactory_t>;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:163: using LaplaceAxes2 = SomeLaplace<FaceValueAxes2, CollectorHeatDataFactory_t>;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:203: struct SomeConvection : public FaceValueAxes_t
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:205: using Base = FaceValueAxes_t;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:210: struct ConvectionFieldPair
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:332: struct Convection
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:335: using ConvectionAxes1 = SomeConvection<FaceValueAxes1, RatesFactory_t>;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:337: using ConvectionAxes2 = SomeConvection<FaceValueAxes2, RatesFactory_t>;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:375: struct JT
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:449: using Solver_t = typename TemperatureField_t::Solver_t;
Injector\Model\Heat\CompressibleGasTempSolverFactory.hpp:450: using JT_t = typename TemperatureField_t::JT_t;
Injector\Model\Heat\HeatBoundaryConditions.hpp:31: struct HeatBC : public BoundaryConditions::GeneralBC
Injector\Model\Heat\HeatSolver.hpp:40: struct NonlinearTemporalTerm
Injector\Model\Heat\HeatSolver.hpp:42: using Field_t = Eigen::ArrayXX<RealType>;
Injector\Model\Heat\HeatSolver.hpp:111: struct NonlinearLaplaceTerm
Injector\Model\Heat\HeatSolver.hpp:113: using Field_t = Eigen::ArrayXX<RealType>;
Injector\Model\Heat\HeatSolver.hpp:159: struct NonlinearConvectionTerm
Injector\Model\Heat\HeatSolver.hpp:161: using Field_t = Eigen::ArrayXX<RealType>;
Injector\Model\Heat\HeatSolver.hpp:218: struct FullImplicitSolver : public GPN::EqSolver::BaseNonlinearSolver
Injector\Model\Heat\HeatSolver.hpp:220: using Base = GPN::EqSolver::BaseNonlinearSolver;
Injector\Model\Heat\HeatSolver.hpp:489: struct Solution
Injector\Model\Heat\TemperatureField.hpp:48: struct TemperatureField
Injector\Model\Heat\TemperatureField.hpp:54: struct Solution
Injector\Model\Heat\TemperatureField.hpp:77: using JT_t = std::conditional_t<
Injector\Model\Heat\TemperatureField.hpp:85: using Solver_t = GPN::EqSolver::Heat::FullImplicit::FullImplicitSolver<
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasFluid.hpp:45: struct CompressibleGasField
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasFluid.hpp:46: : public Hydrodynamic::SomeFluidField<
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasFluid.hpp:51: using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasFluid.hpp:53: using Base = Hydrodynamic::SomeFluidField<
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasFluid.hpp:56: using pressure_bc_type = typename Well_t::pressure_bc_type;
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasFluid.hpp:64: using Solver_t =
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasRatesFactory.hpp:52: struct CompressibleGasRatesFactory
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasRatesFactory.hpp:53: : public FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasRatesFactory.hpp:56: using Base = FaceProperties::SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
Injector\Model\Hydrodynamic\Compressible\Gas\CompressibleGasSolver.hpp:25: using CompressibleGasSolver = Hydrodynamic::CompressibleFluidSolver<Solver_t>;
Injector\Model\Hydrodynamic\Compressible\CompressibleFluid.hpp:50: struct CompressibleFluidField
Injector\Model\Hydrodynamic\Compressible\CompressibleFluid.hpp:51: : public Hydrodynamic::SomeFluidField<
Injector\Model\Hydrodynamic\Compressible\CompressibleFluid.hpp:56: using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
Injector\Model\Hydrodynamic\Compressible\CompressibleFluid.hpp:58: using Base = Hydrodynamic::SomeFluidField<
Injector\Model\Hydrodynamic\Compressible\CompressibleFluid.hpp:65: using hydro_bc_type = typename Well_t::hydro_bc_type;
Injector\Model\Hydrodynamic\Compressible\CompressibleFluid.hpp:72: using Solver_t =
Injector\Model\Hydrodynamic\Compressible\CompressibleFluidSolver.hpp:27: struct CompressibleFluidSolver
Injector\Model\Hydrodynamic\Compressible\CompressibleRatesFactory.hpp:45: struct CompressibleRatesFactory
Injector\Model\Hydrodynamic\Compressible\CompressibleRatesFactory.hpp:46: : public SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
Injector\Model\Hydrodynamic\Compressible\CompressibleRatesFactory.hpp:49: using Base = SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
Injector\Model\Hydrodynamic\Incompressible\IncompressibleFluid.hpp:42: struct IncompressibleFluidField
Injector\Model\Hydrodynamic\Incompressible\IncompressibleFluid.hpp:43: : public Hydrodynamic::SomeFluidField<
Injector\Model\Hydrodynamic\Incompressible\IncompressibleFluid.hpp:48: using OriginalGrid = typename Grid2D_Rocks_t::OriginalGrid;
Injector\Model\Hydrodynamic\Incompressible\IncompressibleFluid.hpp:50: using Base = Hydrodynamic::SomeFluidField<
Injector\Model\Hydrodynamic\Incompressible\IncompressibleRatesFactory.hpp:49: struct IncompressibleRatesFactory
Injector\Model\Hydrodynamic\Incompressible\IncompressibleRatesFactory.hpp:50: : public SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>
Injector\Model\Hydrodynamic\Incompressible\IncompressibleRatesFactory.hpp:53: using Base = SomeRatesFactory<Grid2D_t, Well_t, History_t, Fluid_t, Hydrodynamics_t>;
Injector\Model\Hydrodynamic\Incompressible\IncompressibleRatesFactory.hpp:125: struct HorizontalRatesFactory
Injector\Model\Hydrodynamic\SomeFluidField.hpp:40: struct SomeFluidField
Injector\Model\Hydrodynamic\SomeFluidField.hpp:43: using Grid2D_t = typename Grid2D_Rocks_t::OriginalGrid;
Injector\Model\Hydrodynamic\SomeFluidField.hpp:45: using Axes1 = std::decay_t<typename Grid2D_Rocks_t::Axes1Coordinate_t>;
Injector\Model\Hydrodynamic\SomeRatesFactory.hpp:35: struct HeatCapacityMultiplier
Injector\Model\Hydrodynamic\SomeRatesFactory.hpp:74: struct SomeRatesFactory
Injector\Model\Hydrodynamic\SomeRatesFactory.hpp:77: using OriginalGrid = typename Grid2D_t::OriginalGrid;
Injector\Model\Hydrodynamic\SomeRatesFactory.hpp:85: struct Solution
Injector\Model\Phases\FluidFactory.hpp:22: struct FluidFactory
Injector\Model\Phases\GasFactory.hpp:25: struct GasPointFactory
Injector\Model\Phases\GasFactory.hpp:62: struct GasFieldFactory
Injector\Model\Phases\GasFactory.hpp:295: struct TableLinearPropertyFactory
Injector\Model\Phases\GasPhaseProperties.hpp:36: struct BaseGas
Injector\Model\Phases\GasPhaseProperties.hpp:88: struct Gas : public BaseGas<Viscosity_t, Density_t, SpecificHeatCapacity_t, HeatConductivity_t>
Injector\Model\Phases\GasPhaseProperties.hpp:91: using Base = BaseGas<Viscosity_t, Density_t, SpecificHeatCapacity_t, HeatConductivity_t>;
Injector\Model\Phases\GasPhaseProperties.hpp:141: struct SomePhasePointProperty : public PointTD::TDProperty
Injector\Model\Phases\GasPhaseProperties.hpp:181: struct Viscosity : public SomePhasePointProperty
Injector\Model\Phases\GasPhaseProperties.hpp:188: struct Density : public SomePhasePointProperty
Injector\Model\Phases\GasPhaseProperties.hpp:195: struct K : public SomePhasePointProperty
Injector\Model\Phases\GasPhaseProperties.hpp:212: struct SpecificHeatCapacity : public SomePhasePointProperty
Injector\Model\Phases\GasPhaseProperties.hpp:220: struct VolumetricHeatCapacity : public SomePhasePointProperty
Injector\Model\Phases\GasPhaseProperties.hpp:237: struct JouleThomson : public SomePhasePointProperty
Injector\Model\Phases\GasPhaseProperties.hpp:244: struct AdiabaticFactor : public SomePhasePointProperty
Injector\Model\Phases\GasPhaseProperties.hpp:252: struct HeatConductivity : public SomePhasePointProperty
Injector\Model\Phases\GasPhaseProperties.hpp:260: using PointGas = Phases::Gas<
Injector\Model\Phases\GasPhaseProperties.hpp:280: struct SomePhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:546: struct SomeRatioOfPhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:647: struct SomeProductOfPhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:751: struct Viscosity : public SomePhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:768: struct Density : public SomePhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:784: struct JouleThomson : public SomePhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:800: struct AdiabaticFactor : public SomePhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:816: struct SpecificHeatCapacity : public SomePhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:832: struct HeatConductivity : public SomePhaseTableProperty
Injector\Model\Phases\GasPhaseProperties.hpp:849: struct K
Injector\Model\Phases\GasPhaseProperties.hpp:850: : public SomeRatioOfPhaseTableProperty<
Injector\Model\Phases\GasPhaseProperties.hpp:868: struct VolumetricHeatcapacity
Injector\Model\Phases\GasPhaseProperties.hpp:869: : public SomeProductOfPhaseTableProperty<
Injector\Model\Phases\GasPhaseProperties.hpp:888: using FieldGas = Phases::Gas<
Injector\Model\Phases\PhaseProperties.hpp:19: struct SomeProperty
Injector\Model\Phases\PhaseProperties.hpp:29: struct Viscosity : public SomeProperty
Injector\Model\Phases\PhaseProperties.hpp:35: struct Density : public SomeProperty
Injector\Model\Phases\PhaseProperties.hpp:41: struct SpecificHeatCapacity : public SomeProperty
Injector\Model\Phases\PhaseProperties.hpp:47: struct HeatConductivity : public SomeProperty
Injector\Model\Phases\PhaseProperties.hpp:55: struct JouleThomson : public SomeProperty
Injector\Model\Phases\PhaseProperties.hpp:69: struct AdiabaticExpansion : public SomeProperty
Injector\Model\Phases\PhaseProperties.hpp:79: struct StationaryPhaseProperties
Injector\Model\Phases\PhaseProperties.hpp:115: struct PhaseProperties : public StationaryPhaseProperties
Injector\Model\Phases\PhaseProperties.hpp:144: struct PhasePropertiesJT
Injector\Model\Phases\PhaseProperties.hpp:145: : public PhaseProperties
Injector\Model\Phases\PhaseProperties.hpp:189: struct Water : public PhaseProperties
Injector\Model\Phases\PhaseProperties.hpp:204: struct WaterJT : public PhasePropertiesJT
Injector\Model\Phases\ThermodynamicParameters.hpp:25: struct TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:64: struct T : public TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:81: struct P : public TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:109: struct TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:210: struct T : public TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:218: struct P : public TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:235: struct TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:328: struct T : public TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:336: struct P : public TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:353: struct TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:390: struct T : public TDProperty
Injector\Model\Phases\ThermodynamicParameters.hpp:398: struct P : public TDProperty
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:40: struct CompressibleFluidSolverFactory
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:55: using Grid2D_t = Well_t::grid_type;
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:104: using Well_t = Wells::BotHoleRateControl::WellBottomHoleRateControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:106: using hydro_bc_type = typename Well_t::hydro_bc_type;
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:108: using Solver_t =
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:150: using Well_t = Wells::BotHolePresControl::WellBottomHolePressureControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:152: using hydro_bc_type = typename Well_t::hydro_bc_type;
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:154: using Solver_t =
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:197: using Well_t = Wells::ResFlowProfileControl::WellReservoirFlowProfileControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:199: using hydro_bc_type = typename Well_t::hydro_bc_type;
Injector\Model\ReservoirProduction\CompressibleFluidSolverFactory.hpp:201: using Solver_t =
Injector\Model\ReservoirProduction\CompressibleGasSolverFactory.hpp:27: struct CompressibleGasSolverFactory
Injector\Model\ReservoirProduction\CompressibleGasSolverFactory.hpp:41: struct Capacity
Injector\Model\ReservoirProduction\CompressibleGasSolverFactory.hpp:164: struct Laplace
Injector\Model\ReservoirProduction\CompressibleGasSolverFactory.hpp:309: using Solver_t = typename FluidField_t::Solver_t;
Injector\Model\ReservoirProduction\SolverUtils.hpp:18: struct Utils
Injector\Model\Well\GasWell\SomeWell.hpp:39: struct SomeWell : public CrossFlow_t
Injector\Model\Well\GasWell\SomeWell.hpp:42: using Base = CrossFlow_t;
Injector\Model\Well\GasWell\SomeWell.hpp:45: using Grid1D_t = std::decay_t<typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Well\GasWell\SomeWell.hpp:48: struct Solution1D
Injector\Model\Well\GasWell\SomeWell.hpp:78: struct SolutionPoint
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:39: struct BHPFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:42: using AdamovPressureFactory_t =
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:146: struct BHPControlBC : public BoundaryConditions::GeneralBC
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:149: using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:200: struct WellBHPControl
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:201: : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:204: using This = WellBHPControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:206: using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:208: using functor_type = BHPFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:209: using hydro_bc_type = BHPControlBC;
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:210: using pressure_bc_type = hydro_bc_type;
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:211: using grid_type = Grid2D_t;
Injector\Model\Well\GasWell\WellBottomHolePressureControl.hpp:218: using solver_type =
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:45: struct RFPControlFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:141: struct RFPControlBC : public BoundaryConditions::GeneralBC
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:144: using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:192: struct WellReservoirFlowProfileControl
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:193: : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:196: using This = WellReservoirFlowProfileControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:198: using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:201: using functor_type = RFPControlFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:202: using hydro_bc_type = RFPControlBC;
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:203: using pressure_bc_type = hydro_bc_type;
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:204: using grid_type = Grid2D_t;
Injector\Model\Well\GasWell\WellReservoirFlowProfileControl.hpp:211: using solver_type =
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:40: struct SurfacePressureFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:43: using PressureFactory_t =
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:151: struct SurfacePressureControlBC : public BoundaryConditions::GeneralBC
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:154: using PressureFactory_t =
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:158: using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:358: struct WellSurfacePressureControl
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:359: : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:362: using This = WellSurfacePressureControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:364: using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:366: using functor_type = SurfacePressureFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:367: using pressure_bc_type = SurfacePressureControlBC<History_t, Fluid_t, Grid2D_t>;
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:368: using grid_type = Grid2D_t;
Injector\Model\Well\GasWell\WellSurfacePressureControl.hpp:371: using solver_type = EqSolver::IterativeSolvers::SimpleIterationSolver<G, C, L, B>;
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:39: struct SurfaceRateFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:42: using AdamovPressureFactory_t =
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:151: struct SurfaceRateControlBC : public BoundaryConditions::GeneralBC
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:154: using AdamovPressureFactory_t =
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:158: using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:320: struct WellSurfaceRateControl
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:321: : public GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:324: using This = WellSurfaceRateControl<History_t, Fluid_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:326: using Base = GasWells::SomeWell<Fluid_t, History_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:328: using functor_type = SurfaceRateFunctorBC<This, History_t, Fluid_t, Grid2D_t>;
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:329: using hydro_bc_type = SurfaceRateControlBC<History_t, Fluid_t, Grid2D_t>;
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:330: using pressure_bc_type = hydro_bc_type;
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:331: using grid_type = Grid2D_t;
Injector\Model\Well\GasWell\WellSurfaceRateControl.hpp:334: using solver_type = EqSolver::IterativeSolvers::SimpleIterationSolver<G, C, L, B>;
Injector\Model\Well\CrossFlow.hpp:28: struct SingleCrossFlow
Injector\Model\Well\CrossFlow.hpp:101: struct CrossFlowsHandler
Injector\Model\Well\CrossFlow.hpp:281: struct CrossFlows
Injector\Model\Well\DefaultWellNmerics.hpp:19: struct DefaultWellNumerics
Injector\Model\Well\SomeWell.hpp:33: struct SomeWell : public CrossFlow_t
Injector\Model\Well\SomeWell.hpp:36: using Base = CrossFlow_t;
Injector\Model\Well\SomeWell.hpp:39: struct Solution1D
Injector\Model\Well\SomeWell.hpp:69: struct SolutionPoint
Injector\Model\Well\Well.hpp:35: struct IWellDesign
Injector\Model\Well\Well.hpp:56: using Grid_t = Logs::StepPropertyGrid::Grid_t;
Injector\Model\Well\Well.hpp:118: struct Well_Explicit
Injector\Model\Well\Well.hpp:119: : public IWellDesign
Injector\Model\Well\Well.hpp:223: struct Well_KH
Injector\Model\Well\Well.hpp:224: : public Well_Explicit
Injector\Model\Well\WellBottomHolePressureControl.hpp:36: struct BotHolePresFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
Injector\Model\Well\WellBottomHolePressureControl.hpp:40: using HydrostaticPressureFactory_t = Logs::HydrostaticPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Well\WellBottomHolePressureControl.hpp:123: struct BotHolePresBC : public BoundaryConditions::GeneralBC
Injector\Model\Well\WellBottomHolePressureControl.hpp:161: struct WellBottomHolePressureControl
Injector\Model\Well\WellBottomHolePressureControl.hpp:162: : public DefaultWellNumerics<0ll>,
Injector\Model\Well\WellBottomHolePressureControl.hpp:166: using Base = SomeWell<History_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\WellBottomHolePressureControl.hpp:168: using functor_type = BotHolePresFunctorBC<Fluid_t, History_t, Grid2D_t>;
Injector\Model\Well\WellBottomHolePressureControl.hpp:169: using hydro_bc_type = BotHolePresBC;
Injector\Model\Well\WellBottomHolePressureControl.hpp:170: using grid_type = Grid2D_t;
Injector\Model\Well\WellBottomHolePressureControl.hpp:177: using solver_type =
Injector\Model\Well\WellBottomHoleRateControl.hpp:36: struct BotHoleRateFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
Injector\Model\Well\WellBottomHoleRateControl.hpp:40: using HydrostaticPressureFactory_t = Logs::HydrostaticPressureFactory<Fluid_t, typename Grid2D_t::Axes1Coordinate_t>;
Injector\Model\Well\WellBottomHoleRateControl.hpp:124: struct BotHoleRateBC : public BoundaryConditions::GeneralBC
Injector\Model\Well\WellBottomHoleRateControl.hpp:158: struct WellBottomHoleRateControl
Injector\Model\Well\WellBottomHoleRateControl.hpp:159: : public DefaultWellNumerics<1ll>,
Injector\Model\Well\WellBottomHoleRateControl.hpp:163: using Base = SomeWell<History_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\WellBottomHoleRateControl.hpp:165: using functor_type = BotHoleRateFunctorBC<Fluid_t, History_t, Grid2D_t>;
Injector\Model\Well\WellBottomHoleRateControl.hpp:166: using hydro_bc_type = BotHoleRateBC;
Injector\Model\Well\WellBottomHoleRateControl.hpp:167: using grid_type = Grid2D_t;
Injector\Model\Well\WellBottomHoleRateControl.hpp:174: using solver_type =
Injector\Model\Well\WellFactory.hpp:15: struct WellHolesFactory
Injector\Model\Well\WellHoles.hpp:17: struct TubeInnerRadius : public SomeProperty
Injector\Model\Well\WellHoles.hpp:21: struct ColumnOuterRadius : public SomeProperty
Injector\Model\Well\WellHoles.hpp:25: struct SandfaceRadius : public SomeProperty
Injector\Model\Well\WellHoles.hpp:33: struct WellHoles
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:36: struct RFPControlFunctorBC : public BoundaryConditions::GeneralBC::BCFunctorBase
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:108: struct RFPControlBC : public BoundaryConditions::GeneralBC
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:143: struct WellReservoirFlowProfileControl
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:144: : public DefaultWellNumerics<0ll>,
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:148: using Base = SomeWell<History_t, Grid2D_t, CrossFlow_t>;
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:150: using functor_type = RFPControlFunctorBC<History_t, Grid2D_t>;
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:151: using hydro_bc_type = RFPControlBC;
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:152: using grid_type = Grid2D_t;
Injector\Model\Well\WellReservoirFlowProfileControl.hpp:159: using solver_type =
Injector\Model\Completion.hpp:38: struct MaterialType
Injector\Model\Completion.hpp:58: struct Thickness : public SomeProperty
Injector\Model\Completion.hpp:64: struct InnerRadius : public SomeProperty
Injector\Model\Completion.hpp:70: struct OuterRadius : public SomeProperty
Injector\Model\Completion.hpp:76: struct Depth : public SomeProperty
Injector\Model\Completion.hpp:85: struct SomePropertyVar
Injector\Model\Completion.hpp:128: struct Density : public SomePropertyVar
Injector\Model\Completion.hpp:134: struct SpecificHeatCapacity : public SomePropertyVar
Injector\Model\Completion.hpp:140: struct VolumetricHeatCapacity : public SomePropertyVar
Injector\Model\Completion.hpp:146: struct HeatConductivity : public SomePropertyVar
Injector\Model\Completion.hpp:153: struct VarThickness : public SomePropertyVar
Injector\Model\Completion.hpp:159: struct VarInnerRadius : public SomePropertyVar
Injector\Model\Completion.hpp:166: struct VarDepth : public SomePropertyVar
Injector\Model\Completion.hpp:175: struct VariableStationaryPhaseProperties
Injector\Model\Completion.hpp:232: struct Flow : public StationaryPhaseProperties
Injector\Model\Completion.hpp:240: struct Tube : public StationaryPhaseProperties
Injector\Model\Completion.hpp:248: struct Annulus : public StationaryPhaseProperties
Injector\Model\Completion.hpp:256: struct Column : public StationaryPhaseProperties
Injector\Model\Completion.hpp:264: struct Cement : public StationaryPhaseProperties
Injector\Model\Completion.hpp:272: struct VarCement : public VariableStationaryPhaseProperties
Injector\Model\Completion.hpp:280: struct VarColumn : public VariableStationaryPhaseProperties
Injector\Model\Completion.hpp:288: struct VarAnnulus : public VariableStationaryPhaseProperties
Injector\Model\Completion.hpp:296: struct VarTube : public VariableStationaryPhaseProperties
Injector\Model\Completion.hpp:304: struct VarFlow : public VariableStationaryPhaseProperties
Injector\Model\Completion.hpp:315: struct Ring
Injector\Model\Completion.hpp:316: : public StationaryPhaseProperties
Injector\Model\Completion.hpp:319: using value_type = RealType;
Injector\Model\Completion.hpp:437: struct VarRingSimple
Injector\Model\Completion.hpp:440: using value_type = Eigen::ArrayX<RealType>;
Injector\Model\Completion.hpp:507: struct VarRing : public VarRingSimple
Injector\Model\Completion.hpp:510: using value_type = Eigen::ArrayX<RealType>;
Injector\Model\Completion.hpp:649: struct FactoryVarRing
Injector\Model\Completion.hpp:1072: struct FlowRing : public Ring_t
Injector\Model\Completion.hpp:1083: struct TubeRing : public Ring_t
Injector\Model\Completion.hpp:1094: struct AnnulusRing : public Ring_t
Injector\Model\Completion.hpp:1105: struct ColumnRing : public Ring_t
Injector\Model\Completion.hpp:1116: struct CementRing : public Ring_t
Injector\Model\Completion.hpp:1195: struct Casing
Injector\Model\Completion.hpp:1198: using value_type = Ring_t::value_type;
Injector\Model\Completion.hpp:1370: struct ExtrudedRing : public VarRing
Injector\Model\Completion.hpp:1389: using value_type = Eigen::ArrayX<RealType>;
Injector\Model\Completion.hpp:1441: struct VarExtrudedRing
Injector\Model\Completion.hpp:1444: using value_type = Eigen::ArrayX<RealType>;
Injector\Model\Completion.hpp:1573: struct ExtrudedCasing
Injector\Model\Completion.hpp:1903: struct VarExtrudedCasingFactory
Injector\Model\ExtrudedCasingFactory.hpp:26: struct ExtrudedRingFactory
Injector\Model\ExtrudedCasingFactory.hpp:181: struct ExtrudedCasingFactory
Injector\Properties\FaceProperties.hpp:23: struct FaceInterpolator
Injector\Properties\FaceProperties.hpp:36: using CoordinateType_t = typename Grid_t::Axes;
Injector\Properties\FaceProperties.hpp:62: using CoordinateType_t = typename Grid_t::Axes;
Injector\Properties\FaceProperties.hpp:85: struct FaceInterpolator
Injector\Properties\FaceProperties.hpp:149: struct FaceInterpolatedField
Injector\Properties\FaceProperties.hpp:177: struct FaceInterpolatedFieldFactory
Injector\Properties\FaceProperties.hpp:243: using HeatConductivity = FaceInterpolatedField<Grid_t>;
Injector\Properties\FaceProperties.hpp:247: using MediumHeatConductivity = FaceInterpolatedField<Grid_t>;
Injector\Properties\FaceProperties.hpp:251: using Mobility = FaceInterpolatedField<Grid_t>;
Injector\Properties\FaceProperties.hpp:255: using Permeability = FaceInterpolatedField<Grid_t>;
Injector\Properties\Factory.hpp:22: struct RawDataFactory
Injector\Properties\FlowField.hpp:25: struct ZFlowRateLog
Injector\Properties\FlowField.hpp:26: : public StepPropertyGrid,
Injector\Properties\FlowField.hpp:45: struct ZFlowRateLogFactory
Injector\Properties\FlowField.hpp:96: struct FlowFieldFactory
Injector\Properties\FlowField.hpp:157: struct ReservoirFlowField
Injector\Properties\FlowField.hpp:250: struct FlowFactory
Injector\Properties\FlowField.hpp:380: struct HeatFlowField
Injector\Properties\FlowField.hpp:381: : public ReservoirFlowField
Injector\Properties\JT_FieldFactory.hpp:26: struct JT_FieldFactory
Injector\Properties\Logs.hpp:27: struct InterpolatedDataContainer : private StepPropertyContainer
Injector\Properties\Logs.hpp:42: struct StepProperty
Injector\Properties\Logs.hpp:114: struct StepPropertyGrid
Injector\Properties\Logs.hpp:117: using Grid_t = Grids::GridDual; // AxesGrid<CoordinateTypes::Z>;
Injector\Properties\Logs.hpp:323: struct AssertNonNegative
Injector\Properties\Logs.hpp:346: struct IndicatorProperty
Injector\Properties\Logs.hpp:347: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:370: struct IsPermeable : public IndicatorProperty
Injector\Properties\Logs.hpp:380: struct IsPerforated : public IndicatorProperty
Injector\Properties\Logs.hpp:390: struct IsGhostLayer : public IndicatorProperty
Injector\Properties\Logs.hpp:400: struct IsDamaged : public IndicatorProperty
Injector\Properties\Logs.hpp:412: struct ExternalPressure
Injector\Properties\Logs.hpp:413: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:439: struct HydrostaticPressure
Injector\Properties\Logs.hpp:440: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:459: struct AdamovPressure
Injector\Properties\Logs.hpp:460: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:483: struct RateWeights
Injector\Properties\Logs.hpp:484: : public StepPropertyGrid
Injector\Properties\Logs.hpp:529: struct RFP
Injector\Properties\Logs.hpp:530: : public StepPropertyGrid
Injector\Properties\Logs.hpp:553: struct RFP_weights
Injector\Properties\Logs.hpp:554: : public RFP
Injector\Properties\Logs.hpp:573: struct WFP
Injector\Properties\Logs.hpp:574: : public StepPropertyGrid
Injector\Properties\Logs.hpp:597: struct WFP_weights
Injector\Properties\Logs.hpp:598: : public WFP
Injector\Properties\Logs.hpp:617: struct Permeability
Injector\Properties\Logs.hpp:618: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:645: struct MediumCompressibility
Injector\Properties\Logs.hpp:646: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:672: struct SkinFactor
Injector\Properties\Logs.hpp:673: : public StepPropertyGrid
Injector\Properties\Logs.hpp:699: struct Porosity
Injector\Properties\Logs.hpp:700: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:730: struct Geotherma
Injector\Properties\Logs.hpp:731: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:750: struct SolidDensity
Injector\Properties\Logs.hpp:751: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:770: struct SolidSpecificHeatCapacity
Injector\Properties\Logs.hpp:771: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:791: struct SolidVolumetricHeatCapacity
Injector\Properties\Logs.hpp:792: : public StepPropertyGrid
Injector\Properties\Logs.hpp:817: struct MediumHeatVolumetricCapacity
Injector\Properties\Logs.hpp:818: : public StepPropertyGrid
Injector\Properties\Logs.hpp:835: struct HeatConductivity
Injector\Properties\Logs.hpp:836: : public StepPropertyGrid,
Injector\Properties\Logs.hpp:852: using MediumHeatConductivity = HeatConductivity;
Injector\Properties\Logs.hpp:859: struct ThermalDiffusivity
Injector\Properties\Logs.hpp:860: : public StepPropertyGrid,
Injector\Properties\LogsFactory.hpp:34: struct IsPermeableFactory
Injector\Properties\LogsFactory.hpp:100: struct IsGhostLayerFactory
Injector\Properties\LogsFactory.hpp:148: struct IsPerforatedFactory
Injector\Properties\LogsFactory.hpp:216: struct IsDamagedFactory
Injector\Properties\LogsFactory.hpp:286: struct MediumCompressibilityFactory
Injector\Properties\LogsFactory.hpp:315: struct PermeabilityFactory
Injector\Properties\LogsFactory.hpp:344: struct PorosityFactory
Injector\Properties\LogsFactory.hpp:372: struct GeothermaFactory
Injector\Properties\LogsFactory.hpp:469: struct HydrostaticPressureFactory
Injector\Properties\LogsFactory.hpp:580: struct HydrostaticPressureFactory<PhasePropertiesJT, Grid_t>
Injector\Properties\LogsFactory.hpp:669: struct PhysicallyUnfeasibleRegime : public std::runtime_error
Injector\Properties\LogsFactory.hpp:711: struct AdamovPressureFactory
Injector\Properties\LogsFactory.hpp:855: struct RateWeightsFactory
Injector\Properties\LogsFactory.hpp:883: struct SkinFactory
Injector\Properties\LogsFactory.hpp:910: struct ExtPressureFactory
Injector\Properties\LogsFactory.hpp:938: struct HeatConductivityFactory
Injector\Properties\LogsFactory.hpp:979: struct SolidDensityFactory
Injector\Properties\LogsFactory.hpp:1003: struct ThermalDiffusivityFactory
Injector\Properties\LogsFactory.hpp:1026: struct SolidSpecificHeatCapacityFactory
Injector\Properties\LogsFactory.hpp:1051: struct SolidVolumetricHeatCapacityFactory
Injector\Properties\LogsFactory.hpp:1094: struct MediumHeatVolumetricCapacityFactory
Injector\Properties\LogsFactory.hpp:1143: struct RFPFactory
Injector\Properties\LogsFactory.hpp:1168: struct WFPFactory
Injector\Properties\LogsFactory.hpp:1196: struct HydrodynamicLogsFactory : public IsPermeableFactory
Injector\Properties\LogsFactory.hpp:1317: struct HeatLogsFactory
Injector\Properties\PhysicalField.hpp:37: struct Field
Injector\Properties\PhysicalField.hpp:40: using Grid_type = Grid2D_t;
Injector\Properties\PhysicalField.hpp:180: struct FieldFactory
Injector\Properties\PhysicalField.hpp:290: using Porosity = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:294: using Permeability = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:298: using Mobility = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:303: using Pressure = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:307: using MediumCompressibility = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:312: using MediumHeatVolumetricCapacity = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:316: using SolidHeatVolumetricCapacity = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:320: using FluidHeatVolumetricCapacity = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:324: using HeatConductivity = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:328: using SolidHeatConductivity = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:332: using FluidHeatConductivity = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:336: using MediumHeatConductivity = HeatConductivity<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:345: struct ThermalDiffusivity
Injector\Properties\PhysicalField.hpp:346: : public Field<Grid2D_t>
Injector\Properties\PhysicalField.hpp:363: using JT_SpatialComponent = Field<Grid2D_t>;
Injector\Properties\PhysicalField.hpp:367: using JT_TemporalComponent = Field<Grid2D_t>;
Injector\Solver\FullImplicit\SimpleIterationSolver.hpp:40: struct NonlinearTemporalTerm
Injector\Solver\FullImplicit\SimpleIterationSolver.hpp:43: using Field_t = Eigen::ArrayXX<RealType>;
Injector\Solver\FullImplicit\SimpleIterationSolver.hpp:113: struct NonlinearLaplaceTerm
Injector\Solver\FullImplicit\SimpleIterationSolver.hpp:116: using Field_t = Eigen::ArrayXX<RealType>;
Injector\Solver\FullImplicit\SimpleIterationSolver.hpp:172: struct SimpleIterationSolver : public GPN::EqSolver::BaseNonlinearSolver
Injector\Solver\FullImplicit\SimpleIterationSolver.hpp:175: using Base = GPN::EqSolver::BaseNonlinearSolver;
Injector\Solver\FullImplicit\SimpleIterationSolver.hpp:455: struct Solution
Injector\Solver\FullImplicit\Solver.hpp:51: struct Solver
Injector\Solver\FullImplicit\Solver.hpp:54: using cRHS_t = const Eigen::VectorX<RealType>;
Injector\Solver\FullImplicit\Solver.hpp:56: using RHS_t = Eigen::VectorX<RealType>;
Injector\Solver\FullImplicit\Solver.hpp:252: struct Solution
Injector\Solver\FullImplicit\WellRateControlSolver.hpp:56: struct WellRateControlSolver
Injector\Solver\FullImplicit\WellRateControlSolver.hpp:59: using cRHS_t = const Eigen::VectorX<RealType>;
Injector\Solver\FullImplicit\WellRateControlSolver.hpp:61: using RHS_t = Eigen::VectorX<RealType>;
Injector\Solver\FullImplicit\WellRateControlSolver.hpp:271: struct Solution
Injector\Solver\SplittingMethod\BaseSplit.hpp:26: using VectSpMatrix = std::vector<SpMatrix>;
Injector\Solver\SplittingMethod\BaseSplit.hpp:34: struct BaseSplit
Injector\Solver\SplittingMethod\Solver.hpp:48: struct Solver
Injector\Solver\SplittingMethod\Solver.hpp:51: using BC_t = BoundaryConditions::GeneralBC;
Injector\Solver\SplittingMethod\Solver.hpp:55: using Map1D =
Injector\Solver\SplittingMethod\Solver.hpp:59: using cMap1D =
Injector\Solver\SplittingMethod\Solver.hpp:64: using Stride_t = Eigen::InnerStride<Eigen::Dynamic>;
Injector\Solver\SplittingMethod\Solver.hpp:67: using cMap1D_Stride =
Injector\Solver\SplittingMethod\Solver.hpp:74: using Map1D_Stride =
Injector\Solver\SplittingMethod\Solver.hpp:81: using RHS_t = Eigen::VectorX<RealType>;
Injector\Solver\SplittingMethod\Solver.hpp:236: struct Solution
Injector\Solver\SplittingMethod\SplitX.hpp:38: struct SplitX
Injector\Solver\SplittingMethod\SplitX.hpp:39: : public BaseSplit
Injector\Solver\SplittingMethod\SplitX.hpp:135: struct ConvectionX
Injector\Solver\SplittingMethod\SplitY.hpp:37: struct SplitY
Injector\Solver\SplittingMethod\SplitY.hpp:38: : public BaseSplit
Injector\Solver\BoundaryConditions.hpp:26: struct GeneralBC
Injector\Solver\BoundaryConditions.hpp:31: struct BoundaryCondition
Injector\Solver\BoundaryConditions.hpp:61: struct BCFunctorBase
Injector\Solver\BoundaryConditions.hpp:70: struct BC_descriptor
Injector\Solver\BoundaryConditions.hpp:128: using BCType = BoundaryConditions::GeneralBC::BoundaryCondition::BCType;
Injector\Solver\CapacityTerm.hpp:24: struct TemporalTerm
Injector\Solver\CapacityTerm.hpp:27: using Field_t = Eigen::ArrayXX<RealType>;
Injector\Solver\EquationView.hpp:27: using SpMatrix = Eigen::SparseMatrix<RealType>;
Injector\Solver\EquationView.hpp:29: using TripletContainer = std::vector<Eigen::Triplet<RealType, ptrdiff_t>>;
Injector\Solver\EquationView.hpp:35: struct EmptyConvectionField
Injector\Solver\EquationView.hpp:44: struct EmptyJT
Injector\Solver\EquationView.hpp:80: struct EquationView
Injector\Solver\EquationView.hpp:83: using Matrix_t = Eigen::SparseMatrix<RealType>;
Injector\Solver\EquationView.hpp:185: struct BaseSolverData
Injector\Solver\EquationView.hpp:188: using RHS_t = Eigen::VectorX<RealType>;
Injector\Solver\EquationView.hpp:244: struct BaseNonlinearSolver : public BaseSolverData
Injector\Solver\EquationView.hpp:247: using Base = BaseNonlinearSolver;
Injector\Solver\EquationView.hpp:249: using Map_t = Eigen::Map<GridNodeValues2D>;
Injector\Solver\InitialCondition.hpp:27: struct InitialCondition : public State::State2D
Injector\Solver\InitialCondition.hpp:47: struct FunctorIC : public GPN::InitialConditions::ICFunctorBase
Injector\Solver\SolverManager.hpp:30: struct SolverManager
Injector\Solver\SolverManager.hpp:96: struct SolverManagerGas
Injector\Solver\State1D.hpp:26: struct State1D
Injector\Solver\State1D.hpp:29: using State_Container =
Injector\Solver\State2D.hpp:27: struct State2D
Injector\Solver\State2D.hpp:30: using State_Container =
