//
// Refuse to publish a package without a code signed Windows binary. A
// package without it compiles at install time, and every build host then
// produces a binary with a hash no antivirus vendor has seen before.
//

const { existsSync } = require("fs");
const { spawnSync } = require("child_process");
const { prebuiltPath } = require("./prebuilt");

const target = prebuiltPath("win32", "x64");

if (!existsSync(target)) {
  console.error(`Missing prebuilt binary: ${target} (npm run prebuild)`);
  process.exit(1);
}

if (process.platform !== "win32") {
  console.error("The signature of the prebuilt binary can only be verified on Windows.");
  process.exit(1);
}

const result = spawnSync(
  "powershell.exe",
  [
    "-NoProfile",
    "-NonInteractive",
    "-Command",
    "(Get-AuthenticodeSignature -LiteralPath $env:PFNC_PREBUILT).Status",
  ],
  { encoding: "utf8", env: { ...process.env, PFNC_PREBUILT: target } },
);

const status = (result.stdout || "").trim();

if (status !== "Valid") {
  console.error(`The prebuilt binary is not code signed (${status || "unknown"}): ${target}`);
  process.exit(1);
}

console.log(`Signature is valid: ${target}`);
