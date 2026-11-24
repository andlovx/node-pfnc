# Developer notes

Building this extension requires a C++ compiler with support for the C++-17 standard.

The extension is built against Node-API (through `node-addon-api`), so one binary works with every supported Node.js version. Nothing has to be rebuilt when Node.js is upgraded.

## Building

Build extension using node-gyp and installed C++ compiler:

```shell
npm install --build-from-source
```

Without `--build-from-source` the install step uses the prebuilt binary in `prebuilds/` when there is one for the platform (Windows x64) and compiles only otherwise.

## Testing

Start a netcat server and client (in different terminals).

```shell
nc -v -l localhost 4746     # server
nc -v -d localhost 4746     # client
```

Run the self-check, which opens connections over IPv4 and IPv6 loopback and looks up both ends:

```shell
npm test
```

The file `driver.js` can be used for testing from command line.

```shell
node driver.js
```

The output should something look like this:

````shell
node driver.js
LOCAL [
  { origin: 'server', port: 50563, pid: 25632, path: '/usr/bin/nc' },
  { origin: 'server', port: 0, pid: 25632, path: '/usr/bin/nc' }
]
REMOTE [ { origin: 'client', port: 50563, pid: 25638, path: '/usr/bin/nc' } ]
BOTH [
  { origin: 'server', port: 50563, pid: 25632, path: '/usr/bin/nc' },
  { origin: 'client', port: 50563, pid: 25638, path: '/usr/bin/nc' },
  { origin: 'server', port: 0, pid: 25632, path: '/usr/bin/nc' }
]```

## Debugging

Install segfault handler for generating stack traces if the native code crashes.

```shell
npm install segfault-handler
````

Register a handler in the test driver `driver.js`:

```javascript
const SegfaultHandler = require("segfault-handler");
SegfaultHandler.registerHandler("crash.log");
```

Another option is to build the extension with debugging symbols and then run node under i.e. gdb.

## Windows

The connection table is read with `GetExtendedTcpTable` / `GetExtendedUdpTable` (IP helper API) and the program path with `OpenProcess` + `QueryFullProcessImageNameW`, for the process that owns a matching connection only. Keep it that way: the extension is loaded by services running as SYSTEM, and antivirus products flag a service that starts a shell (`popen("netstat")`), searches the `PATH` or takes a snapshot of all processes. Check the imports after a change:

```shell
dumpbin /imports prebuilds\win32-x64\pfnc.node
```

### Prebuilt binary

The package ships a prebuilt, code signed binary for Windows x64 in `prebuilds/win32-x64/pfnc.node`, and `index.js` prefers it over `build/Release`. A binary that is compiled on every build host has a new hash each time, with no reputation among antivirus vendors; the prebuilt one is the same file for everyone, and stays the same for as long as it is not rebuilt.

Rebuild it only when the native code has changed (not for a change in the JavaScript or the documentation):

```shell
npm run prebuild
signtool sign /tr http://timestamp.digicert.com /td SHA256 /fd SHA256 /f <certificate> prebuilds\win32-x64\pfnc.node
signtool verify /pa prebuilds\win32-x64\pfnc.node
```

`npm run prebuild` writes the version resource (`lib/win32/version.h`) from the version in `package.json`, compiles, and copies the result to `prebuilds/`. Commit the signed binary together with `version.h`, so that the next release ships the very same file. Do not sign it a second time: a new signature is a new hash.

## Publish

Increase version number and publish new release to NPM. When the native code has changed, set the new version first (`npm version --no-git-tag-version`), make the prebuilt binary as above, then commit and tag.

```shell
npm version patch
npm publish
```

Publishing is refused (`prepublishOnly`) when the prebuilt Windows binary is missing or not code signed, so publish from a Windows host.
