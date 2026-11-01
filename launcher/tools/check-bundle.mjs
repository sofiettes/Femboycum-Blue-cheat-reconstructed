// Parse and link the emitted obfuscated module graph without executing its code.
import { build } from "esbuild";
import { readdirSync, writeFileSync } from "node:fs";
import { resolve, join } from "node:path";

/** @param {string} directory @returns {string[]} */
function scripts(directory) {
  return readdirSync(directory, { withFileTypes: true }).flatMap((entry) => {
    const path = join(directory, entry.name);
    return entry.isDirectory() ? scripts(path) : entry.name.endsWith(".js") ? [path] : [];
  });
}

const root = resolve("build");
const entries = scripts(root);
const reportPath = process.argv[2];
if (!entries.length || !reportPath) throw new Error("Built frontend and report path are required");
const result = await build({
  absWorkingDir: root,
  entryPoints: entries,
  bundle: true,
  write: false,
  format: "esm",
  platform: "browser",
  outdir: resolve(".module-check-output"),
  treeShaking: false,
  metafile: true,
  logLevel: "silent",
});
const report = {
  passed: true,
  emittedJavaScriptFiles: entries.length,
  linkedInputModules: Object.keys(result.metafile.inputs).length,
  warnings: result.warnings.map((warning) => warning.text),
  applicationCodeExecuted: false,
  outputWritten: false,
};
writeFileSync(reportPath, JSON.stringify(report, null, 2) + "\n");
console.log(JSON.stringify(report));
