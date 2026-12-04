/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ccc-function-description.h"

#include <ns3/log.h>

#include <boost/json.hpp>

#include <cstring>
#include <cstdlib>

namespace ns3 {

NS_LOG_COMPONENT_DEFINE("CccFunctionDescription");

CccFunctionDescription::CccFunctionDescription(bool supportAsmMode, bool supportOnOff)
    : m_supportAsmMode(supportAsmMode),
      m_supportOnOff(supportOnOff)
{
    m_buffer = nullptr;
    m_size = 0;
    FillAndEncode();
}

bool
CccFunctionDescription::SupportsAsmMode() const
{
    return m_supportAsmMode;
}

bool
CccFunctionDescription::SupportsOnOff() const
{
    return m_supportOnOff;
}

void
CccFunctionDescription::FillAndEncode()
{
    NS_LOG_FUNCTION(this);

    boost::json::object asmAction;
    asmAction["ricControlActionId"] = 1;
    asmAction["ricControlActionName"] = "AsmMode";
    boost::json::array asmParams;
    boost::json::object asmMode;
    asmMode["ranParameterName"] = "asmMode";
    asmMode["ranParameterType"] = "integer";
    asmParams.push_back(asmMode);
    asmAction["ranParameterList"] = asmParams;

    boost::json::object asmStyle;
    asmStyle["ricControlStyleType"] = 2;
    asmStyle["ricControlStyleName"] = "ASM Mode";
    asmStyle["ricControlHeaderFormatType"] = 1;
    asmStyle["ricControlMessageFormatType"] = 2;
    boost::json::array asmActions;
    asmActions.push_back(asmAction);
    asmStyle["listOfControlActions"] = asmActions;

    boost::json::object onOff;
    onOff["ricControlActionId"] = 2;
    onOff["ricControlActionName"] = "CellOnOff";
    boost::json::array onOffParams;
    boost::json::object state;
    state["ranParameterName"] = "administrativeState";
    state["ranParameterType"] = "string";
    onOffParams.push_back(state);
    onOff["ranParameterList"] = onOffParams;

    boost::json::object onOffStyle;
    onOffStyle["ricControlStyleType"] = 3;
    onOffStyle["ricControlStyleName"] = "Cell On Off";
    onOffStyle["ricControlHeaderFormatType"] = 1;
    onOffStyle["ricControlMessageFormatType"] = 2;
    boost::json::array onOffActions;
    onOffActions.push_back(onOff);
    onOffStyle["listOfControlActions"] = onOffActions;

    boost::json::array styles;
    if (m_supportAsmMode)
    {
        styles.push_back(asmStyle);
    }
    if (m_supportOnOff)
    {
        styles.push_back(onOffStyle);
    }
    if (styles.empty())
    {
        NS_LOG_WARN("CCC function description has no control styles");
    }

    boost::json::object controlService;
    controlService["listOfSupportedControlStyles"] = styles;
    boost::json::object ricServices;
    ricServices["controlService"] = controlService;

    boost::json::object ranFunctionName;
    ranFunctionName["ranFunctionShortName"] = "E2SM-CCC";
    ranFunctionName["ranFunctionServiceModelOID"] = "1.3.6.1.4.1.53148.1.2.2.4";
    ranFunctionName["ranFunctionDescription"] = "Cell Configuration and Control";
    ranFunctionName["ranFunctionInstance"] = 1;

    boost::json::object root;
    root["ranFunctionName"] = ranFunctionName;
    root["ricServices"] = ricServices;

    const std::string encoded = boost::json::serialize(root);
    m_size = encoded.size();
    m_buffer = std::malloc(m_size);
    if (!m_buffer)
    {
        m_size = 0;
        NS_LOG_ERROR("CCC function description allocation failed");
        return;
    }
    std::memcpy(m_buffer, encoded.data(), m_size);
    NS_LOG_INFO("CCC function description size " << m_size);
}

} // namespace ns3
