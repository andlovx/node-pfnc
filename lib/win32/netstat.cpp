// --------------------------------------------------------
// Program path using network connection port (PFNC)
// License: MIT
//
// Copyright (C) 2024 Anders Lövgren, Xertified AB.
// --------------------------------------------------------

#include <winsock2.h>
#include <ws2ipdef.h>
#include <windows.h>
#include <iphlpapi.h>

#include <cstdio>
#include <string>
#include <vector>

#include "netstat.hpp"

//
// The connection tables are read from the IP helper API. No child process is
// started and nothing is looked up on the PATH. The path of the program that
// owns a connection is resolved by the scanner, for the matching entries only.
//

namespace
{
    using Callback = std::function<void(const Netstat::Entry &)>;
    using TableReader = DWORD (*)(PVOID, PDWORD, ULONG);

    //
    // The tables grow between the call that asks for the size and the call that
    // reads them, so the read is repeated a few times with the new size.
    //
    const int MAX_ATTEMPTS = 8;

    DWORD read_tcp_table(PVOID buffer, PDWORD size, ULONG family)
    {
        return GetExtendedTcpTable(buffer, size, FALSE, family, TCP_TABLE_OWNER_PID_ALL, 0);
    }

    DWORD read_udp_table(PVOID buffer, PDWORD size, ULONG family)
    {
        return GetExtendedUdpTable(buffer, size, FALSE, family, UDP_TABLE_OWNER_PID, 0);
    }

    bool read_table(TableReader reader, ULONG family, std::vector<unsigned char> &buffer)
    {
        DWORD size = 0;
        DWORD result = reader(nullptr, &size, family);

        for (int i = 0; i < MAX_ATTEMPTS && result == ERROR_INSUFFICIENT_BUFFER; ++i)
        {
            buffer.resize(size);
            result = reader(buffer.data(), &size, family);
        }

        return result == NO_ERROR && buffer.size() >= sizeof(DWORD);
    }

    //
    // The port numbers are stored in network byte order in the lower 16 bits.
    //
    uint16_t to_port(DWORD value)
    {
        return static_cast<uint16_t>(((value & 0xff) << 8) | ((value >> 8) & 0xff));
    }

    //
    // The address is in network byte order (first octet in the lowest byte).
    //
    std::string to_addr(DWORD addr)
    {
        char buffer[16];

        snprintf(buffer, sizeof(buffer), "%lu.%lu.%lu.%lu",
                 addr & 0xff, (addr >> 8) & 0xff, (addr >> 16) & 0xff, (addr >> 24) & 0xff);
        return buffer;
    }

    std::string to_addr(const UCHAR addr[16])
    {
        char buffer[48];
        int length = 0;

        for (int i = 0; i < 16; i += 2)
        {
            length += snprintf(buffer + length, sizeof(buffer) - length, i ? ":%x" : "%x",
                               (addr[i] << 8) | addr[i + 1]);
        }
        return std::string("[") + buffer + "]";
    }

    void discover_tcp4(const Callback &callback)
    {
        std::vector<unsigned char> buffer;

        if (!read_table(read_tcp_table, AF_INET, buffer))
        {
            return;
        }

        const MIB_TCPTABLE_OWNER_PID *table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID *>(buffer.data());

        for (DWORD i = 0; i < table->dwNumEntries; ++i)
        {
            const MIB_TCPROW_OWNER_PID &row = table->table[i];
            Netstat::Entry entry;

            entry.proto = "TCP";
            entry.local.addr = to_addr(row.dwLocalAddr);
            entry.local.port = to_port(row.dwLocalPort);
            entry.foreign.addr = to_addr(row.dwRemoteAddr);
            entry.foreign.port = row.dwState == MIB_TCP_STATE_LISTEN ? 0 : to_port(row.dwRemotePort);
            entry.pid = static_cast<int>(row.dwOwningPid);

            callback(entry);
        }
    }

    void discover_tcp6(const Callback &callback)
    {
        std::vector<unsigned char> buffer;

        if (!read_table(read_tcp_table, AF_INET6, buffer))
        {
            return;
        }

        const MIB_TCP6TABLE_OWNER_PID *table = reinterpret_cast<const MIB_TCP6TABLE_OWNER_PID *>(buffer.data());

        for (DWORD i = 0; i < table->dwNumEntries; ++i)
        {
            const MIB_TCP6ROW_OWNER_PID &row = table->table[i];
            Netstat::Entry entry;

            entry.proto = "TCP";
            entry.local.addr = to_addr(row.ucLocalAddr);
            entry.local.port = to_port(row.dwLocalPort);
            entry.foreign.addr = to_addr(row.ucRemoteAddr);
            entry.foreign.port = row.dwState == MIB_TCP_STATE_LISTEN ? 0 : to_port(row.dwRemotePort);
            entry.pid = static_cast<int>(row.dwOwningPid);

            callback(entry);
        }
    }

    void discover_udp4(const Callback &callback)
    {
        std::vector<unsigned char> buffer;

        if (!read_table(read_udp_table, AF_INET, buffer))
        {
            return;
        }

        const MIB_UDPTABLE_OWNER_PID *table = reinterpret_cast<const MIB_UDPTABLE_OWNER_PID *>(buffer.data());

        for (DWORD i = 0; i < table->dwNumEntries; ++i)
        {
            const MIB_UDPROW_OWNER_PID &row = table->table[i];
            Netstat::Entry entry;

            entry.proto = "UDP";
            entry.local.addr = to_addr(row.dwLocalAddr);
            entry.local.port = to_port(row.dwLocalPort);
            entry.foreign.addr = "*";
            entry.foreign.port = 0;
            entry.pid = static_cast<int>(row.dwOwningPid);

            callback(entry);
        }
    }

    void discover_udp6(const Callback &callback)
    {
        std::vector<unsigned char> buffer;

        if (!read_table(read_udp_table, AF_INET6, buffer))
        {
            return;
        }

        const MIB_UDP6TABLE_OWNER_PID *table = reinterpret_cast<const MIB_UDP6TABLE_OWNER_PID *>(buffer.data());

        for (DWORD i = 0; i < table->dwNumEntries; ++i)
        {
            const MIB_UDP6ROW_OWNER_PID &row = table->table[i];
            Netstat::Entry entry;

            entry.proto = "UDP";
            entry.local.addr = to_addr(row.ucLocalAddr);
            entry.local.port = to_port(row.dwLocalPort);
            entry.foreign.addr = "*";
            entry.foreign.port = 0;
            entry.pid = static_cast<int>(row.dwOwningPid);

            callback(entry);
        }
    }
}

void Netstat::discover(const std::function<void(const Entry &)> callback) const
{
    discover_tcp4(callback);
    discover_tcp6(callback);
    discover_udp4(callback);
    discover_udp6(callback);
}
