/*
 * browser-unlock - re-enables the Nintendo Switch web browser on newer firmware.
 *
 * Copyright (c) 2026
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 */
#include <stratosphere.hpp>
#include "nsvm_mitm_service.hpp"

namespace ams::mitm::nsvm {

    Result NsVmMitmService::NeedsUpdateVulnerability(sf::Out<u8> out) {
        /* Report "no pending security update". The web applets refuse to open
         * when this is non-zero and the online check cannot confirm it (blocked
         * Nintendo servers, long offline, or a ban). */
        out.SetValue(0);
        R_SUCCEED();
    }

    Result NsVmMitmService::GetSafeSystemVersionCheckInfo(sf::Out<SafeSystemVersionCheckInfo> out) {
        /* The firmware 22+ web applets (SystemWeb / OpenWeb) read this before
         * opening a page. State 0 means "not checked yet" and makes them launch
         * an online check against Nintendo's servers and wait for it; when those
         * servers are unreachable that wait ends in "This feature is not
         * available". State 3 means "checked, no update required", so report
         * that with an otherwise-zeroed block and the browser opens at once. */
        SafeSystemVersionCheckInfo info = {};
        info.data[0] = 3;
        out.SetValue(info);
        R_SUCCEED();
    }

}
