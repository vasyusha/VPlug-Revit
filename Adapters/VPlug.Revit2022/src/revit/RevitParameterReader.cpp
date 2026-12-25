#include "RevitParameterReader.hpp"
#include "ParameterReader.hpp"

namespace VPlug::Revit2022::Revit
{

RevitParameterReader::RevitParameterReader(
    Autodesk::Revit::DB::Element^ element)
    : element_(element)
{
}

std::optional<model::Parameter> RevitParameterReader::read(
    const audit::config::ParameterCondition& condition)
{
    return ReadParameter(element_, condition);
}

}