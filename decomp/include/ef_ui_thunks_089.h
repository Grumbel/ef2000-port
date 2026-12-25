/* SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com> */
/* SPDX-License-Identifier: LicenseRef-EF2000-Derived */

#ifndef EF_UI_THUNKS_089_H
#define EF_UI_THUNKS_089_H

#include "ef_types.h"

void QuitEF2000(void);
void QuitEF2000Yes(void);
void guiStartupHelp(void);
void guiClosedownHelp(void);
void gnMainLoop(void);
void gnStartup(void);
void gnClosedown(void);
void gnSetNonEntryFlag(void);
void rxmissStartup(void);
void rxmissMainloop(void);
void rxmissClosedown(void);
void txmissStartup(void);
void txmissMainloop(void);
void txmissClosedown(void);
void InitPickweap(void);
void gpwUseDefaults(void);
void gpwGenerateCampaign(void);
void InitMainMenu(void);
void InitPickMiss(void);
void InitSim2(void);
uint32_t gpwExitSimulator(void);
void gpwArcadeAccepted(void);
void gpwContinueArcade(void);
void InitArcade(void);
void gpwExitCampaign(void);
void gpwCloseTargetView(void);
void gpwOpenDebrief(void);
void gpwCloseDebrief(void);
void mdMainloop(void);
void sumgengraph(void);
void sumaircraftgraph(void);
void sumgroundgraph(void);
void sumstaticgraph(void);
void sumdrawkey(void);
void sumgencamp(void);
void opengamesell(void);
void openservicesell(void);
void simNextFlight(void);
void WarWonLostStartup(void);
void simrecallmiss(void);
void InitCustom(void);
void AcceptCustom(void);
void gpwMissionAccepted(void);
void InitArcade2(void);
void kotsInitKOTS(void);
void kotsAccept(void);
void InitCampaign(void);
void gpwCampAccepted(void);
void gpwFlyMission(void);
void gpwAlterSize(void);
void gpwshowsummaryinfo(void);

#endif
