//
// Build the binary that ships in the package: writes the version resource
// header, compiles from source and copies the result to prebuilds/. The
// binary must be code signed before it is committed and published, see
// DEVELOP.md.
//

const { copyFileSync, mkdirSync, readFileSync, writeFileSync } = require("fs");
const { createHash } = require("crypto");
const { spawnSync } = require("child_process");
const path = require("path");
const { root, prebuiltPath } = require("./prebuilt");

const { version } = require("../package.json");
const numbers = version.split("-")[0].split(".").concat("0").join(",");

writeFileSync(
  path.join(root, "lib", "win32", "version.h"),
  [
    "// Written by scripts/prebuild.js from the version in package.json.",
    `#define PFNC_VERSION_NUMBER ${numbers}`,
    `#define PFNC_VERSION_STRING "${version}"`,
    "",
  ].join("\n"),
);

const result = spawnSync("node-gyp", ["rebuild"], {
  cwd: root,
  stdio: "inherit",
  shell: true,
});

if (result.status !== 0) {
  process.exit(result.status === null ? 1 : result.status);
}

const target = prebuiltPath();

mkdirSync(path.dirname(target), { recursive: true });
copyFileSync(path.join(root, "build", "Release", "pfnc.node"), target);

const hash = createHash("sha256").update(readFileSync(target)).digest("hex");

console.log(`Prebuilt binary: ${target}`);
console.log(`SHA256 (unsigned): ${hash}`);
console.log("Sign the binary before it is committed or published.");
