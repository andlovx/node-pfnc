// --------------------------------------------------------
// Program path using network connection port (PFNC)
// License: MIT
//
// Copyright (C) 2024 Anders Lövgren, Xertified AB.
// --------------------------------------------------------

#include <napi.h>
#include "lib/scanner.hpp"

//
// The extension is built against Node-API, so one binary works with every
// Node.js version that has the Node-API version set in binding.gyp.
//

namespace PFNC
{
    bool SetOptions(const Napi::Env &env, const Napi::Object &object, Options &options)
    {
        if (object.Has("origin"))
        {
            Napi::Value value = object.Get("origin");

            if (!value.IsString())
            {
                Napi::TypeError::New(env, "Expected string for origin").ThrowAsJavaScriptException();
                return false;
            }

            std::string origin = value.As<Napi::String>().Utf8Value();

            if (origin == "local")
            {
                options.source.origin = PortOrigin::Local;
            }
            else if (origin == "remote")
            {
                options.source.origin = PortOrigin::Remote;
            }
            else if (origin == "both")
            {
                options.source.origin = PortOrigin::Either;
            }
            else
            {
                Napi::TypeError::New(env, "Invalid argument for origin").ThrowAsJavaScriptException();
                return false;
            }
        }

        if (object.Has("port"))
        {
            Napi::Value value = object.Get("port");

            if (!value.IsNumber())
            {
                Napi::TypeError::New(env, "Expected number for port").ThrowAsJavaScriptException();
                return false;
            }

            options.source.port = static_cast<uint16_t>(value.As<Napi::Number>().Uint32Value());
        }

        if (options.runtime.debug)
        {
            std::cout << options << std::endl;
        }

        return true;
    }

    Napi::Object GetEntry(const Napi::Env &env, const Netstat::Entry &entry, const Options &options, bool local)
    {
        Napi::Object object = Napi::Object::New(env);

        if (options.output.origin)
        {
            object.Set("origin", Napi::String::New(env, local ? "client" : "server"));
        }
        if (options.output.proto)
        {
            object.Set("proto", Napi::String::New(env, entry.proto));
        }
        if (options.output.port)
        {
            object.Set("port", Napi::Number::New(env, local ? entry.local.port : entry.foreign.port));
        }
        if (options.output.pid)
        {
            object.Set("pid", Napi::Number::New(env, entry.pid));
        }
        if (options.output.path)
        {
            object.Set("path", Napi::String::New(env, entry.path));
        }

        return object;
    }

    Napi::Array GetResult(const Napi::Env &env, const Options &options)
    {
        Napi::Array array = Napi::Array::New(env);

        uint32_t index = 0;
        Scanner scanner(options);
        scanner.start([&env, &array, &options, &index](const Netstat::Entry &entry)
                      {
                        if (options.runtime.debug)
                        {
                            std::cout << entry << std::endl;
                        }

                        if (options.source.port == entry.local.port && (
                            options.source.origin == PortOrigin::Local ||
                            options.source.origin == PortOrigin::Either))
                        {
                            array.Set(index++, GetEntry(env, entry, options, false));
                        }
                        if (options.source.port == entry.foreign.port && (
                            options.source.origin == PortOrigin::Remote ||
                            options.source.origin == PortOrigin::Either))
                        {
                            array.Set(index++, GetEntry(env, entry, options, true));
                        } });

        return array;
    }

    Napi::Value Scan(const Napi::CallbackInfo &info)
    {
        Napi::Env env = info.Env();

        if (info.Length() != 1)
        {
            Napi::TypeError::New(env, "Missing options object").ThrowAsJavaScriptException();
            return env.Undefined();
        }

        if (!info[0].IsObject())
        {
            Napi::TypeError::New(env, "Expected object argument").ThrowAsJavaScriptException();
            return env.Undefined();
        }

        Options options;

        if (!SetOptions(env, info[0].As<Napi::Object>(), options))
        {
            return env.Undefined();
        }

        return GetResult(env, options);
    }

    Napi::Object Initialize(Napi::Env env, Napi::Object exports)
    {
        exports.Set("scan", Napi::Function::New(env, Scan, "scan"));
        return exports;
    }
}

static Napi::Object Initialize(Napi::Env env, Napi::Object exports)
{
    return PFNC::Initialize(env, exports);
}

NODE_API_MODULE(NODE_GYP_MODULE_NAME, Initialize)
