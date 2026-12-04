/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#ifndef CCC_FUNCTION_DESCRIPTION_H
#define CCC_FUNCTION_DESCRIPTION_H

#include <ns3/function-description.h>

namespace ns3 {

/**
 * JSON RAN Function Definition for E2SM-CCC.
 *
 * ns-3 chooses which controls this node offers. AsmMode is the state machine
 * (1 Active, 2 ASM1, 3 ASM2, 4 ASM3, 5 ASM4, 6 OFF). CellOnOff is the on/off
 * form of that control: on is mode 1, off is mode 6.
 */
class CccFunctionDescription : public FunctionDescription
{
  public:
    CccFunctionDescription(bool supportAsmMode, bool supportOnOff);

    bool SupportsAsmMode() const;
    bool SupportsOnOff() const;

  private:
    void FillAndEncode();

    bool m_supportAsmMode;
    bool m_supportOnOff;
};

} // namespace ns3

#endif /* CCC_FUNCTION_DESCRIPTION_H */
