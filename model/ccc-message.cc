/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ccc-message.h"

#include <ns3/log.h>

#include <boost/json.hpp>
#include <boost/json/src.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>

extern "C" {
#include "InitiatingMessage.h"
#include "ProtocolIE-Field.h"
#include "RICcontrolRequest.h"
}

namespace ns3 {

NS_LOG_COMPONENT_DEFINE("CccControlMessage");

namespace {

const boost::json::value*
JsonGet(const boost::json::object& object, const char* camel, const char* snake)
{
    auto it = object.find(camel);
    if (it != object.end())
    {
        return &it->value();
    }
    if (snake)
    {
        it = object.find(snake);
        if (it != object.end())
        {
            return &it->value();
        }
    }
    return nullptr;
}

const boost::json::object*
AsObject(const boost::json::value* value)
{
    if (!value || !value->is_object())
    {
        return nullptr;
    }
    return &value->as_object();
}

bool
AsString(const boost::json::value& value, std::string& out)
{
    if (!value.is_string())
    {
        return false;
    }
    const boost::json::string& text = value.as_string();
    out.assign(text.begin(), text.end());
    return true;
}

bool
AsUint32(const boost::json::value& value, uint32_t& out)
{
    if (!value.is_number())
    {
        return false;
    }
    const auto number = value.to_number<std::int64_t>();
    if (number < 0)
    {
        return false;
    }
    out = static_cast<uint32_t>(number);
    return true;
}

std::string
Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return text;
}

bool
ParseOnOff(const boost::json::value& value, bool& cellOn)
{
    if (value.is_bool())
    {
        cellOn = value.as_bool();
        return true;
    }
    std::string text;
    if (!AsString(value, text))
    {
        return false;
    }
    text = Lower(text);
    if (text == "on" || text == "unlocked" || text == "1" || text == "true")
    {
        cellOn = true;
        return true;
    }
    if (text == "off" || text == "locked" || text == "shuttingdown" || text == "0" ||
        text == "false")
    {
        cellOn = false;
        return true;
    }
    return false;
}

const boost::json::object*
AttributeObject(const boost::json::object& values)
{
    auto nested = values.find("ranConfigurationStructure");
    if (nested != values.end() && nested->value().is_object())
    {
        return &nested->value().as_object();
    }
    return &values;
}

bool
ReadStyle(const boost::json::object& object, uint32_t& style)
{
    if (const boost::json::value* direct = JsonGet(object, "ricStyleType", "ric_style_type"))
    {
        return AsUint32(*direct, style);
    }
    if (const boost::json::object* format1 = AsObject(JsonGet(object, "format1", nullptr)))
    {
        if (const boost::json::value* nested = JsonGet(*format1, "ricStyleType", "ric_style_type"))
        {
            return AsUint32(*nested, style);
        }
    }
    if (const boost::json::object* wrapped =
            AsObject(JsonGet(object, "E2SM-CCC-ControlHeaderFormat1", nullptr)))
    {
        if (const boost::json::value* nested = JsonGet(*wrapped, "ricStyleType", "ric_style_type"))
        {
            return AsUint32(*nested, style);
        }
    }
    if (const boost::json::object* ricHeader = AsObject(JsonGet(object, "RIC-Control-Header", nullptr)))
    {
        return ReadStyle(*ricHeader, style);
    }
    return false;
}

} // namespace

CccControlMessage::CccControlMessage(E2AP_PDU_t* pdu)
{
    DecodeRicControl(pdu);
}

CccControlMessage::CccControlMessage(const std::string& headerJson, const std::string& messageJson)
{
    DecodeHeader(reinterpret_cast<const uint8_t*>(headerJson.data()), headerJson.size());
    DecodeMessage(reinterpret_cast<const uint8_t*>(messageJson.data()), messageJson.size());
}

CccControlMessage::~CccControlMessage()
{
}

uint32_t
CccControlMessage::GetRicStyleType() const
{
    return m_ricStyleType;
}

long
CccControlMessage::GetRanFunctionId() const
{
    return m_ranFunctionId;
}

long
CccControlMessage::GetRicRequestorId() const
{
    return m_ricRequestorId;
}

long
CccControlMessage::GetRicInstanceId() const
{
    return m_ricInstanceId;
}

const std::vector<CccCellCommand>&
CccControlMessage::GetCells() const
{
    return m_cells;
}

std::vector<CccCellCommand>
CccControlMessage::GetAsmCommands() const
{
    std::vector<CccCellCommand> commands;
    for (const auto& cell : m_cells)
    {
        if (cell.hasAsmMode)
        {
            commands.push_back(cell);
        }
    }
    return commands;
}

void
CccControlMessage::DecodeRicControl(E2AP_PDU_t* pdu)
{
    if (!pdu || pdu->present != E2AP_PDU_PR_initiatingMessage || !pdu->choice.initiatingMessage)
    {
        NS_LOG_ERROR("CCC control PDU is not an initiating message");
        return;
    }
    InitiatingMessage_t* initiating = pdu->choice.initiatingMessage;
    auto* request = reinterpret_cast<RICcontrolRequest_t*>(&initiating->value.choice.RICcontrolRequest);
    const int count = request->protocolIEs.list.count;
    for (int i = 0; i < count; ++i)
    {
        RICcontrolRequest_IEs_t* ie = request->protocolIEs.list.array[i];
        if (!ie)
        {
            continue;
        }
        switch (ie->value.present)
        {
        case RICcontrolRequest_IEs__value_PR_RICrequestID:
            m_ricRequestorId = ie->value.choice.RICrequestID.ricRequestorID;
            m_ricInstanceId = ie->value.choice.RICrequestID.ricInstanceID;
            break;
        case RICcontrolRequest_IEs__value_PR_RANfunctionID:
            m_ranFunctionId = ie->value.choice.RANfunctionID;
            break;
        case RICcontrolRequest_IEs__value_PR_RICcontrolHeader:
            DecodeHeader(ie->value.choice.RICcontrolHeader.buf, ie->value.choice.RICcontrolHeader.size);
            break;
        case RICcontrolRequest_IEs__value_PR_RICcontrolMessage:
            DecodeMessage(ie->value.choice.RICcontrolMessage.buf,
                          ie->value.choice.RICcontrolMessage.size);
            break;
        default:
            break;
        }
    }
}

void
CccControlMessage::DecodeHeader(const uint8_t* buffer, size_t size)
{
    if (!buffer || size == 0)
    {
        NS_LOG_ERROR("Empty CCC control header");
        return;
    }
    try
    {
        const std::string text(reinterpret_cast<const char*>(buffer), size);
        const boost::json::value parsed = boost::json::parse(text);
        const boost::json::object* root = AsObject(&parsed);
        if (!root)
        {
            NS_LOG_ERROR("CCC control header is not a JSON object");
            return;
        }
        uint32_t style = 0;
        if (ReadStyle(*root, style))
        {
            m_ricStyleType = style;
            NS_LOG_INFO("CCC RIC style type " << m_ricStyleType);
        }
    }
    catch (const std::exception& error)
    {
        NS_LOG_ERROR("CCC control header JSON error: " << error.what());
    }
}

void
CccControlMessage::DecodeMessage(const uint8_t* buffer, size_t size)
{
    if (!buffer || size == 0)
    {
        NS_LOG_ERROR("Empty CCC control message");
        return;
    }
    try
    {
        const std::string text(reinterpret_cast<const char*>(buffer), size);
        const boost::json::value parsed = boost::json::parse(text);
        const boost::json::object* root = AsObject(&parsed);
        if (!root)
        {
            NS_LOG_ERROR("CCC control message is not a JSON object");
            return;
        }
        int format = 2;
        if (const boost::json::value* formatValue = JsonGet(*root, "format", nullptr))
        {
            uint32_t parsedFormat = 0;
            if (AsUint32(*formatValue, parsedFormat))
            {
                format = static_cast<int>(parsedFormat);
            }
        }
        if (format != 2)
        {
            NS_LOG_WARN("Unsupported CCC control message format " << format);
            return;
        }
        const boost::json::value* cellsValue =
            JsonGet(*root, "listOfCellsControlled", "list_of_cells_controlled");
        if (!cellsValue || !cellsValue->is_array())
        {
            NS_LOG_ERROR("CCC control message has no listOfCellsControlled");
            return;
        }
        for (const auto& cellValue : cellsValue->as_array())
        {
            if (!cellValue.is_object())
            {
                continue;
            }
            CccCellCommand cell;
            const boost::json::object& cellObject = cellValue.as_object();
            if (const boost::json::object* cgi =
                    AsObject(JsonGet(cellObject, "cellGlobalId", "cell_global_id")))
            {
                const boost::json::object* nrCgi = AsObject(JsonGet(*cgi, "nR-CGI", "nrCgi"));
                if (!nrCgi)
                {
                    nrCgi = cgi;
                }
                if (const boost::json::value* plmn =
                        JsonGet(*nrCgi, "pLMNIdentity", "plmnIdentity"))
                {
                    AsString(*plmn, cell.plmnIdentity);
                }
                if (const boost::json::value* nci =
                        JsonGet(*nrCgi, "nRCellIdentity", "nrCellIdentity"))
                {
                    AsString(*nci, cell.nrCellIdentity);
                }
            }
            const boost::json::value* structuresValue =
                JsonGet(cellObject, "listOfConfigurationStructures", "list_of_configuration_structures");
            if (structuresValue && structuresValue->is_array())
            {
                for (const auto& structureValue : structuresValue->as_array())
                {
                    if (!structureValue.is_object())
                    {
                        continue;
                    }
                    const boost::json::object& structure = structureValue.as_object();
                    std::string name;
                    if (const boost::json::value* nameValue =
                            JsonGet(structure, "ranConfigurationStructureName",
                                    "ran_configuration_structure_name"))
                    {
                        AsString(*nameValue, name);
                    }
                    const boost::json::object* values =
                        AsObject(JsonGet(structure, "newValuesOfAttributes", "new_values_of_attributes"));
                    if (!values)
                    {
                        continue;
                    }
                    const boost::json::object* attributes = AttributeObject(*values);
                    if (name == "O-NESPolicy")
                    {
                        NS_LOG_WARN("Ignoring O-NESPolicy.antennaMask; mmWave CCC applies ASM mode");
                    }
                    else if (name == "AsmMode")
                    {
                        const boost::json::value* modeValue = JsonGet(*attributes, "asmMode", "asm_mode");
                        uint32_t mode = 0;
                        if (modeValue && AsUint32(*modeValue, mode) && mode >= 1 && mode <= 6)
                        {
                            cell.hasAsmMode = true;
                            cell.asmMode = static_cast<uint8_t>(mode);
                            NS_LOG_INFO("CCC ASM mode " << mode << " for NR cell " << cell.nrCellIdentity);
                        }
                        else
                        {
                            NS_LOG_WARN("ASM mode must be an integer 1..6");
                        }
                    }
                    else if (name == "CellOnOff" || name == "O-NrCellDu")
                    {
                        const boost::json::value* state = JsonGet(*attributes, "administrativeState",
                                                                  "administrative_state");
                        if (!state)
                        {
                            state = JsonGet(*attributes, "cellState", "cell_state");
                        }
                        bool cellOn = false;
                        if (state && ParseOnOff(*state, cellOn))
                        {
                            cell.hasAsmMode = true;
                            cell.asmMode = cellOn ? 1 : 6;
                            NS_LOG_INFO("CCC on/off stores ASM mode " << unsigned(cell.asmMode)
                                                                      << " for NR cell " << cell.nrCellIdentity);
                        }
                    }
                }
            }
            m_cells.push_back(cell);
        }
        NS_LOG_INFO("CCC decoded " << m_cells.size() << " cells");
    }
    catch (const std::exception& error)
    {
        NS_LOG_ERROR("CCC control message JSON error: " << error.what());
    }
}

} // namespace ns3
