#include <array>
#include <stdexcept>
#include "TDHeaders.h"
#include "Parameters.h"
#include "drvlogic/Receiver.h"

using namespace TD;

namespace
{

OP_NumericParameter
numericParameter(const char* name, const char* label, const char* page)
{
	OP_NumericParameter parameter(name);
	parameter.label = label;
	parameter.page = page;
	return parameter;
}

OP_StringParameter
stringParameter(const char* name, const char* label, const char* page, const char* defaultValue)
{
	OP_StringParameter parameter(name);
	parameter.label = label;
	parameter.page = page;
	parameter.defaultValue = defaultValue;
	return parameter;
}

void
requireAppendSuccess(OP_ParAppendResult result)
{
	if (result != OP_ParAppendResult::Success)
		throw std::runtime_error("Cannot create Slamtec parameter");
}

} // namespace

int
Parameters::evalActive(const OP_Inputs* input)
{
	return input->getParInt(ActiveName);
}

int
Parameters::evalStandart(const OP_Inputs* input)
{
	return input->getParInt(StandartModeName);
}

int
Parameters::evalQuality(const OP_Inputs* input)
{
	return input->getParInt(QualityName);
}

int
Parameters::evalConnectionType(const OP_Inputs* input)
{
	return input->getParInt(ConnectName);
}

int
Parameters::evalNetworkType(const OP_Inputs* input)
{
	return input->getParInt(NetworkTypeName);
}

int
Parameters::evalPrecision(const OP_Inputs* input)
{
	return input->getParInt(PrecisionName);
}

CoordMenuItems
Parameters::evalCoord(const OP_Inputs* input)
{
	return static_cast<CoordMenuItems>(input->getParInt(CoordsName));
}

void
Parameters::setup(OP_ParameterManager* manager)
{
	const auto appendToggle = [manager](const char* name, const char* label, const char* page, bool enabled)
	{
		auto parameter = numericParameter(name, label, page);
		parameter.defaultValues[0] = enabled;
		requireAppendSuccess(manager->appendToggle(parameter));
	};

	appendToggle(ActiveName, ActiveLabel, PageMainName, false);
	appendToggle(StandartModeName, StandartModeLabel, PageMainName, false);

	appendToggle(ConnectName, ConnectLabel, PageConnectionsName, false);

#ifdef _WIN32
	constexpr auto defaultPort = "COM3";
#else
	constexpr auto defaultPort = "/dev/cu.SLAB_USBtoUART";
#endif
	requireAppendSuccess(manager->appendString(
		stringParameter(PortName, PortLabel, PageConnectionsName, defaultPort)));

	auto baudNames = slamtec::BaudNames;
	requireAppendSuccess(manager->appendMenu(
		stringParameter(BaudrateName, BaudrateLabel, PageConnectionsName, "1000000"),
		static_cast<int>(baudNames.size()), baudNames.data(), baudNames.data()));

	appendToggle(NetworkTypeName, NetworkTypeLabel, PageConnectionsName, true);

	requireAppendSuccess(manager->appendString(
		stringParameter(IpName, IpLabel, PageConnectionsName, "192.168.11.2")));
	requireAppendSuccess(manager->appendString(
		stringParameter(NetworkPortName, NetworkPortLabel, PageConnectionsName, "8089")));

	auto precision = numericParameter(PrecisionName, PrecisionLabel, PageOutputName);
	precision.minSliders[0] = 1;
	precision.maxSliders[0] = 4;
	precision.minValues[0] = 1;
	precision.maxValues[0] = 4;
	precision.clampMins[0] = true;
	precision.clampMaxes[0] = true;
	precision.defaultValues[0] = 2;
	requireAppendSuccess(manager->appendInt(precision));

	appendToggle(QualityName, QualityLabel, PageOutputName, false);

	auto distance = numericParameter(DistanceName, DistanceLabel, PageOutputName);
	distance.minValues[0] = 0;
	distance.maxValues[0] = 40;
	distance.clampMins[0] = true;
	distance.defaultValues[0] = 0;

	distance.minValues[1] = 0;
	distance.maxValues[1] = 40;
	distance.clampMins[1] = true;
	distance.defaultValues[1] = 40;
	requireAppendSuccess(manager->appendFloat(distance, 2));

	std::array<const char*, 2> coordNames = {"Polar", "Cartesian"};
	auto coordLabels = coordNames;
	requireAppendSuccess(manager->appendMenu(
		stringParameter(CoordsName, CoordsLabel, PageOutputName, "Polar"),
		static_cast<int>(coordNames.size()), coordNames.data(), coordLabels.data()));
}
