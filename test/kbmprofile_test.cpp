// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
// Profile tests (needs Qt6 Core).
#include "kbmprofile.h"
#include "settings.h"
#include <chiaki/controller.h>
#include <cstdio>
int main(){
  auto p = KbmDefaultGta6Profiles();
  int fails=0;
  auto chk=[&](bool c,const char*m){ if(!c){printf("FAIL %s\n",m);fails++;} };
  chk(p.size()==3,"3 profiles");
  chk(p[0].keys.value(Qt::Key_E)==CHIAKI_CONTROLLER_BUTTON_PYRAMID && p[0].keys.value(Qt::Key_F)==CHIAKI_CONTROLLER_BUTTON_PYRAMID,"E and F -> triangle");
  chk(p[0].keys.value(Qt::Key_Escape)==CHIAKI_CONTROLLER_BUTTON_OPTIONS,"esc -> options");
  chk(p[1].keys.value(Qt::Key_Space)==CHIAKI_CONTROLLER_BUTTON_BOX,"combat inherits jump");
  chk(p[2].keys.value(Qt::Key_Z)==CHIAKI_CONTROLLER_ANALOG_BUTTON_R2 && !p[2].aim_on_l2,"drive Z accel");
  chk(p[0].switch_key==Qt::Key_F1 && p[1].switch_key==Qt::Key_F2 && p[2].switch_key==Qt::Key_F3,"switch keys");
  QList<KbmProfile> back;
  chk(KbmProfilesFromJson(KbmProfilesToJson(p), &back),"json parse");
  chk(back.size()==3 && back[2].keys==p[2].keys && back[0].mouse_buttons==p[0].mouse_buttons && back[2].aim_on_l2==false,"roundtrip");
  chk(!KbmProfilesFromJson("{garbage", &back) && back.size()==3,"bad json rejected");
  printf(fails? "profile tests FAILED\n":"profile tests passed\n"); return fails;
}
