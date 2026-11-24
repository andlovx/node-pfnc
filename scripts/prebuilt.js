//
// Location of the prebuilt binary for a platform inside the package.
//

const path = require("path");

const root = path.join(__dirname, "..");

function prebuiltPath(platform = process.platform, arch = process.arch) {
  return path.join(root, "prebuilds", `${platform}-${arch}`, "pfnc.node");
}

module.exports = { root, prebuiltPath };
