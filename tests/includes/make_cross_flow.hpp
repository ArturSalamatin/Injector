/**
 * @file make_cross_flow.hpp
 * @brief The file describes the CrossFlow object creation from a json data
 *
 * @author Arthur Salamatin
 * @date 2026-03-22
 */

#pragma once

#include <vector>
#include <string>

#include <nlohmann/json.hpp>

#include <Injector/Grids/Defines.h>
#include <Injector/Properties/Logs.hpp>
#include <Injector/Properties/LogsFactory.hpp>
#include <Injector/Model/Well/CrossFlow.hpp>

#include "transfer_to_eigen.hpp"
#include "set_is_permeable_stencils.hpp"

using VR = std::vector<GPN::RealType>;

/**
 * @brief Создаёт объект CrossFlows (межпластовые перетоки) из JSON-конфигурации.
 * @details Выбор типа управления скважиной: RFP (по расходу), BHP (по забойному давлению),
 *          BHR или THP (по устьевому давлению). Для RFP дополнительно считываются веса RFP.
 * @param data             JSON-объект с параметрами коллектора, скважины и истории.
 * @param standard_density Стандартная плотность флюида [кг/м³].
 * @param is_permeable     Маска проницаемых пластов.
 * @param is_perforated    Маска перфорированных пластов.
 * @return Объект CrossFlows — набор параметров межпластовых перетоков.
 */
auto make_cross_flow(
    const json &data,
    const GPN::RealType standard_density,
    const GPN::Logs::IsPermeable &is_permeable,
    const GPN::Logs::IsPerforated &is_perforated)
{
    using namespace GPN;
    using namespace GPN::Logs;
    using namespace GPN::CrossFlow;

    const auto from_coords{data["collector"]["cross_flow"]["from_coord"].get<VR>()};
    const auto to_layers{data["collector"]["cross_flow"]["to_layers"].get<std::vector<std::ptrdiff_t>>()};

    const std::string control_type{data["history"].value<std::string>("control_type", "RFP")};
    const RealType d{data["well"]["tube_diameter"]};
    const RealType f{data["well"]["friction_factor"]};
    const RealType rho_m{data["well"].value("rho_m", 0.0)};
    const RealType p_m{data["well"].value("p_m", 0.0) * 1e5};
    if ((control_type == "RFP"))
    {
        const auto RFP_weights_stencils{
            transfer_to_eigen(data["collector"]["explicit"]["weights"].get<VR>())};
        const RFP_weights volume_rfp_weights{
            RFPFactory::create_from_container<Logs::RFP_weights>(
                StepProperty{RFP_weights_stencils},
                is_permeable)};
        return CrossFlows{
            from_coords, to_layers, volume_rfp_weights, is_perforated,
            standard_density, rho_m, p_m, d, f};
    }
    else if ((control_type == "BHP") || (control_type == "BHR") || (control_type == "THP"))
    {
        return CrossFlows{
            from_coords, to_layers, is_perforated,
            standard_density, rho_m, p_m, d, f};
    }
    else
        throw std::runtime_error("Incorrect history control type.");
}

/**
 * @brief Перегрузка: создаёт CrossFlows из CoreSampleLogs (извлекает is_permeable и is_perforated автоматически).
 * @param data             JSON-объект с параметрами коллектора, скважины и истории.
 * @param standard_density Стандартная плотность флюида [кг/м³].
 * @param core_logs        Каротаж пород (CoreSampleLogs<AxesGrid<Z>>).
 * @return Объект CrossFlows.
 */
auto make_cross_flow(
    const json &data,
    const GPN::RealType standard_density,
    const auto /*GPN::Logs::Rocks::CoreSampleLogs<GPN::Grids::AxesGrid<GPN::CoordinateTypes::Z>>*/ &core_logs)
{
    return make_cross_flow(data, standard_density, core_logs.is_permeable, core_logs.is_perforated);
}