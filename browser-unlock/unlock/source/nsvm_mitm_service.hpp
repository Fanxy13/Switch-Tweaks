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
#pragma once
#include <stratosphere.hpp>

namespace ams::mitm::nsvm {

    /* GetSafeSystemVersionCheckInfo reply. Firmware 18.0.0-21.2.0 returns 0x10
     * bytes, firmware 22.0.0+ returns 0x20. We always reply with the larger
     * block (extra bytes are ignored by callers expecting the shorter one).
     * The first byte is the check "state". */
    struct SafeSystemVersionCheckInfo {
        u8 data[0x20];
    };
    static_assert(sizeof(SafeSystemVersionCheckInfo) == 0x20);

}

/* The two ns:vm commands the web applets consult before opening a page:
 *   1200 NeedsUpdateVulnerability      - older applets (Switch 1 style)
 *   3100 GetSafeSystemVersionCheckInfo - newer applets (firmware 22+)
 * Every other command is forwarded to the real ns unchanged.
 *
 * (The interface is defined at global scope, taking its fully-qualified
 * namespace as the first argument, matching Atmosphère's own mitm services.) */
#define AMS_NSVM_MITM_INTERFACE_INFO(C, H)                                                                                         \
    AMS_SF_METHOD_INFO(C, H, 1200, Result, NeedsUpdateVulnerability,      (sf::Out<u8> out),                        (out))          \
    AMS_SF_METHOD_INFO(C, H, 3100, Result, GetSafeSystemVersionCheckInfo, (sf::Out<ams::mitm::nsvm::SafeSystemVersionCheckInfo> out), (out))

AMS_SF_DEFINE_MITM_INTERFACE(ams::mitm::nsvm::impl, INsVmMitmInterface, AMS_NSVM_MITM_INTERFACE_INFO, 0x0B720001)

namespace ams::mitm::nsvm {

    class NsVmMitmService : public sf::MitmServiceImplBase {
        public:
            using MitmServiceImplBase::MitmServiceImplBase;
        public:
            static bool ShouldMitm(const sm::MitmProcessInfo &client_info) {
                /* Only intercept the web applets (Web, OfflineWeb, LoginShare,
                 * WifiWebAuth, and the firmware 22+ SystemWeb / OpenWeb). */
                return ncm::IsWebAppletId(client_info.program_id);
            }
        public:
            Result NeedsUpdateVulnerability(sf::Out<u8> out);
            Result GetSafeSystemVersionCheckInfo(sf::Out<SafeSystemVersionCheckInfo> out);
    };
    static_assert(impl::IsINsVmMitmInterface<NsVmMitmService>);

}
