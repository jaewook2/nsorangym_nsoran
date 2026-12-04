/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/ccc-function-description.h"
#include "ns3/ccc-message.h"
#include "ns3/core-module.h"

#include <iostream>
#include <string>

using namespace ns3;

static int
Fail(const std::string& reason)
{
    std::cerr << reason << std::endl;
    return 1;
}

int
main(int argc, char* argv[])
{
    CommandLine cmd;
    cmd.Parse(argc, argv);

    Ptr<CccFunctionDescription> description = Create<CccFunctionDescription>(true, true);
    const std::string advertised(static_cast<char*>(description->m_buffer), description->m_size);
    if (advertised.find("E2SM-CCC") == std::string::npos ||
        advertised.find("AsmMode") == std::string::npos ||
        advertised.find("CellOnOff") == std::string::npos ||
        advertised.find("antennaMask") != std::string::npos)
    {
        return Fail("function description does not advertise the controls ns-3 enabled");
    }

    Ptr<CccFunctionDescription> asmOnly = Create<CccFunctionDescription>(true, false);
    const std::string asmAdvertised(static_cast<char*>(asmOnly->m_buffer), asmOnly->m_size);
    if (asmAdvertised.find("AsmMode") == std::string::npos ||
        asmAdvertised.find("CellOnOff") != std::string::npos)
    {
        return Fail("ASM-only description still advertises on/off");
    }

    Ptr<CccFunctionDescription> onOffOnly = Create<CccFunctionDescription>(false, true);
    const std::string onOffAdvertised(static_cast<char*>(onOffOnly->m_buffer), onOffOnly->m_size);
    if (onOffAdvertised.find("CellOnOff") == std::string::npos ||
        onOffAdvertised.find("AsmMode") != std::string::npos)
    {
        return Fail("on/off-only description still advertises ASM mode");
    }

    const std::string header = R"({"format1":{"ric_style_type":2}})";
    const std::string message = R"({
      "format": 2,
      "listOfCellsControlled": [
        {
          "cellGlobalId": {"nR-CGI": {"pLMNIdentity": "00101", "nRCellIdentity": "2"}},
          "listOfConfigurationStructures": [
            {
              "ranConfigurationStructureName": "CellOnOff",
              "newValuesOfAttributes": {"administrativeState": "off"}
            },
            {
              "ranConfigurationStructureName": "O-NESPolicy",
              "newValuesOfAttributes": {"antennaMask": "1010"}
            }
          ]
        },
        {
          "cellGlobalId": {"nR-CGI": {"pLMNIdentity": "00101", "nRCellIdentity": "3"}},
          "listOfConfigurationStructures": [
            {
              "ranConfigurationStructureName": "AsmMode",
              "newValuesOfAttributes": {"asmMode": 4}
            }
          ]
        },
        {
          "cell_global_id": {"nR-CGI": {"pLMNIdentity": "00101", "nRCellIdentity": "4"}},
          "list_of_configuration_structures": [
            {
              "ran_configuration_structure_name": "O-NrCellDu",
              "new_values_of_attributes": {"administrative_state": "Unlocked"}
            }
          ]
        }
      ]
    })";

    Ptr<CccControlMessage> control = Create<CccControlMessage>(header, message);
    if (control->GetRicStyleType() != CccControlMessage::STYLE_ASM_MODE)
    {
        return Fail("style type was not read");
    }

    const auto commands = control->GetAsmCommands();
    if (commands.size() != 3 || commands[0].nrCellIdentity != "2" || commands[0].asmMode != 6 ||
        commands[1].nrCellIdentity != "3" || commands[1].asmMode != 4 ||
        commands[2].nrCellIdentity != "4" || commands[2].asmMode != 1)
    {
        return Fail("ASM modes were not decoded");
    }

    std::cout << "CCC decode ok: ASM commands " << commands.size() << std::endl;
    return 0;
}
