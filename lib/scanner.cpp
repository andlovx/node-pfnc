// --------------------------------------------------------
// Program path using network connection port (PFNC)
// License: MIT
//
// Copyright (C) 2024 Anders Lövgren, Xertified AB.
// --------------------------------------------------------

#include <iostream>

#include "scanner.hpp"
#include "netstat.hpp"
#include "process.hpp"

namespace
{
    //
    // Resolve the program path of a matching entry, unless the platform's
    // connection listing has done it already. Only the processes that own a
    // matching connection are opened.
    //
    Netstat::Entry resolved(const Netstat::Entry &entry)
    {
        if (!entry.path.empty() || !entry.pid)
        {
            return entry;
        }

        Netstat::Entry result(entry);
        Process process(entry.pid);
        result.path = process.get_filepath();
        return result;
    }
}

Scanner::Scanner(const Options &options)
    : _options(options)
{
}

void Scanner::start(const std::function<void(const Entry &)> callback) const
{
    Netstat netstat;

    netstat.discover([this, &callback](const Netstat::Entry &entry)
                     {
                          if (_options.runtime.debug)
                          {
                             std::cout << entry << std::endl;
                          }

                          if (_options.source.port == entry.local.port && (
                              _options.source.origin == PortOrigin::Local ||
                              _options.source.origin == PortOrigin::Either))
                          {
                              callback(resolved(entry));
                          }
                          if (_options.source.port == entry.foreign.port && (
                              _options.source.origin == PortOrigin::Remote ||
                              _options.source.origin == PortOrigin::Either))
                          {
                              callback(resolved(entry));
                          } });
}
