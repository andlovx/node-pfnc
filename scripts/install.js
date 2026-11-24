//
// Install step: use the prebuilt binary shipped in the package when there is
// one for this platform, compile from source otherwise. Compiling can be
// forced with npm_config_build_from_source=true.
//

const { existsSync } = require("fs");
const { spawnSync } = require("child_process");
const { root, prebuiltPath } = require("./prebuilt");

const fromSource = process.env.npm_config_build_from_source === "true";

if (!fromSource && existsSync(prebuiltPath())) {
  console.log(`pfnc: using prebuilt binary ${prebuiltPath()}`);
  process.exit(0);
}

const result = spawnSync("node-gyp", ["rebuild"], {
  cwd: root,
  stdio: "inherit",
  shell: true,
});

process.exit(result.status === null ? 1 : result.status);
