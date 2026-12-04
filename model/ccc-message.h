/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#ifndef CCC_MESSAGE_H
#define CCC_MESSAGE_H

#include "ns3/object.h"

#include <string>
#include <vector>

extern "C" {
#include "E2AP-PDU.h"
}

namespace ns3 {

/**
 * One cell inside an E2SM-CCC Control Message Format 2.
 *
 * asmMode is the ASM state machine, not a duty-symbol ratio:
 * 1 Active, 2 ASM1, 3 ASM2, 4 ASM3, 5 ASM4, 6 OFF.
 */
struct CccCellCommand
{
    std::string plmnIdentity;
    std::string nrCellIdentity;
    bool hasAsmMode = false;
    uint8_t asmMode = 0;
};

/**
 * Decode an E2SM-CCC RIC Control Request.
 *
 * The E2AP procedure is RIC Control. The header and message octet strings
 * are JSON. Accepted header keys are format1.ric_style_type, ric_style_type,
 * ricStyleType, and E2SM-CCC-ControlHeaderFormat1.ricStyleType.
 *
 * Format 2 lists cells. The applied configuration structures are:
 *
 * - AsmMode, attribute asmMode: integer 1 through 6.
 * - CellOnOff or O-NrCellDu, attribute administrativeState: "on" stores
 *   mode 1 and "off" stores mode 6. "Unlocked" is on, "Locked" is off.
 *
 * O-NESPolicy.antennaMask is ignored. This mmWave model has no port-power
 * actuator for that attribute.
 */
class CccControlMessage : public SimpleRefCount<CccControlMessage>
{
  public:
    static constexpr uint32_t STYLE_ASM_MODE = 2;
    static constexpr uint32_t STYLE_CELL_ON_OFF = 3;

    CccControlMessage(E2AP_PDU_t* pdu);
    CccControlMessage(const std::string& headerJson, const std::string& messageJson);
    ~CccControlMessage();

    uint32_t GetRicStyleType() const;
    long GetRanFunctionId() const;
    long GetRicRequestorId() const;
    long GetRicInstanceId() const;
    const std::vector<CccCellCommand>& GetCells() const;
    std::vector<CccCellCommand> GetAsmCommands() const;

  private:
    void DecodeHeader(const uint8_t* buffer, size_t size);
    void DecodeMessage(const uint8_t* buffer, size_t size);
    void DecodeRicControl(E2AP_PDU_t* pdu);

    uint32_t m_ricStyleType = 0;
    long m_ranFunctionId = 0;
    long m_ricRequestorId = 0;
    long m_ricInstanceId = 0;
    std::vector<CccCellCommand> m_cells;
};

} // namespace ns3

#endif /* CCC_MESSAGE_H */
