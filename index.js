//
// Load the native extension. A prebuilt (and code signed) binary shipped in
// the package is preferred over one compiled at install time. The require()
// calls have literal paths so that bundlers can find the binary.
//

function prebuilt() {
  try {
    if (process.platform === "win32" && process.arch === "x64") {
      return require("./prebuilds/win32-x64/pfnc.node");
    }
  } catch (error) {
    if (error.code !== "MODULE_NOT_FOUND") {
      throw error;
    }
  }
}

module.exports = prebuilt() || require("./build/Release/pfnc.node");
