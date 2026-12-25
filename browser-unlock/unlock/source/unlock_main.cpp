/*
 * browser-unlock - re-enables the Nintendo Switch web browser on newer firmware.
 *
 * A small Atmosphère system module. It intercepts the console's own ns:vm
 * service for the web applets only and answers the "do we need a system update
 * / is the safe system version checked" questions locally, so the built-in
 * browser opens even when the console cannot reach Nintendo's servers (90DNS, a
 * DNS blocker, long offline, or a ban). Every other ns:vm call is forwarded to
 * the real service unchanged, and non-web processes are never touched.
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

namespace ams {

    namespace {

        /* Small heap for the few session objects we allocate. */
        constexpr size_t MallocBufferSize = 512_KB;
        alignas(os::MemoryPageSize) constinit u8 g_malloc_buffer[MallocBufferSize];

        constexpr sm::ServiceName NsVmMitmServiceName = sm::ServiceName::Encode("ns:vm");

        enum PortIndex {
            PortIndex_Mitm,
            PortIndex_Count,
        };

        struct ServerOptions {
            static constexpr size_t PointerBufferSize   = 0x400;
            static constexpr size_t MaxDomains          = 0x10;
            static constexpr size_t MaxDomainObjects    = 0x40;
            static constexpr bool CanDeferInvokeRequest = false;
            static constexpr bool CanManageMitmServers  = true;
        };

        constexpr size_t MaxSessions = 4;

        class ServerManager final : public sf::hipc::ServerManager<PortIndex_Count, ServerOptions, MaxSessions> {
            private:
                virtual Result OnNeedsToAccept(int port_index, Server *server) override;
        };

        ServerManager g_server_manager;

        Result ServerManager::OnNeedsToAccept(int port_index, Server *server) {
            /* Acknowledge the mitm session and build our service over the real one. */
            std::shared_ptr<::Service> fsrv;
            sm::MitmProcessInfo client_info;
            server->AcknowledgeMitmSession(std::addressof(fsrv), std::addressof(client_info));

            switch (port_index) {
                case PortIndex_Mitm:
                    R_RETURN(this->AcceptMitmImpl(server,
                        sf::CreateSharedObjectEmplaced<mitm::nsvm::impl::INsVmMitmInterface, mitm::nsvm::NsVmMitmService>(decltype(fsrv)(fsrv), client_info),
                        fsrv));
                AMS_UNREACHABLE_DEFAULT_CASE();
            }
        }

    }

    namespace init {

        void InitializeSystemModule() {
            /* Connect to sm. */
            R_ABORT_UNLESS(sm::Initialize());

            /* Services needed to install a mitm and to resolve program ids. */
            R_ABORT_UNLESS(pmdmntInitialize());
            R_ABORT_UNLESS(pminfoInitialize());
            ncm::Initialize();

            /* Refuse to run on a firmware we do not understand. */
            ams::CheckApiVersion();
        }

        void FinalizeSystemModule() { /* ... */ }

        void Startup() {
            init::InitializeAllocator(g_malloc_buffer, sizeof(g_malloc_buffer));
        }

    }

    void ExceptionHandler(FatalErrorContext *ctx) {
        AMS_UNUSED(ctx);
    }

    void Main() {
        /* Register our ns:vm mitm and service it forever. */
        R_ABORT_UNLESS(g_server_manager.RegisterMitmServer<mitm::nsvm::NsVmMitmService>(PortIndex_Mitm, NsVmMitmServiceName));
        g_server_manager.LoopProcess();
    }

}
