#pragma once

namespace TD { class OP_Inputs; class OP_ParameterManager; }
using TD::OP_Inputs;
using TD::OP_ParameterManager;



// Names of the parameters

constexpr static char PageMainName[] = "Lidar Settings";
constexpr static char PageConnectionsName[] = "Connection Settings";
constexpr static char PageOutputName[] = "Output Settings";

constexpr static char StandartModeName[] = "Standartmode";
constexpr static char StandartModeLabel[] = "Standart Mode";

constexpr static char ActiveName[] = "Active";
constexpr static char ActiveLabel[] = "Active";

constexpr static char ConnectName[] = "Connectiontype";
constexpr static char ConnectLabel[] = "Serial / TCP";

constexpr static char PortName[] = "Comport";
constexpr static char PortLabel[] = "COM Port";

constexpr static char BaudrateName[] = "Baudrate";
constexpr static char BaudrateLabel[] = "Baudrate";

constexpr static char NetworkTypeName[] = "Networktype";
constexpr static char NetworkTypeLabel[] = "TCP / UDP";

constexpr static char IpName[] = "Ipaddress";
constexpr static char IpLabel[] = "IP Address";

constexpr static char NetworkPortName[] = "Ipport";
constexpr static char NetworkPortLabel[] = "Network port";

constexpr static char CoordsName[] = "Coordsystem";
constexpr static char CoordsLabel[] = "Coordinate System";

constexpr static char PrecisionName[] = "Precision";
constexpr static char PrecisionLabel[] = "Precision";

constexpr static char QualityName[] = "Quality";
constexpr static char QualityLabel[] = "Quality Check";

constexpr static char DistanceName[] = "Distance";
constexpr static char DistanceLabel[] = "Distance (m)";





enum class CoordMenuItems
{
	Polar, 
	Cartesian
};





class Parameters
{
public:
	static void				setup(OP_ParameterManager*);

	// Active
	static int				evalActive(const OP_Inputs* input);
	static int				evalStandart(const OP_Inputs* input);
	static int				evalQuality(const OP_Inputs* input);

	static int				evalConnectionType(const OP_Inputs* input);
	static int				evalNetworkType(const OP_Inputs* input);
	
	static int				evalPrecision(const OP_Inputs* input);

	// Coordinate system
	static CoordMenuItems	evalCoord(const OP_Inputs* input);

};
