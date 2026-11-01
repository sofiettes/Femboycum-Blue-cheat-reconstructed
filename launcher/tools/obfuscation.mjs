// Conservative release obfuscation. Public IPC/property/export names stay stable.
import JavaScriptObfuscator from "javascript-obfuscator";
import { createHash } from "node:crypto";
import { writeFileSync } from "node:fs";

/** @type {Parameters<typeof JavaScriptObfuscator.obfuscate>[1]} */
export const options = Object.freeze({
  compact: true,
  controlFlowFlattening: false,
  deadCodeInjection: false,
  debugProtection: false,
  disableConsoleOutput: false,
  identifierNamesGenerator: "hexadecimal",
  ignoreImports: true,
  log: false,
  numbersToExpressions: false,
  renameGlobals: false,
  renameProperties: false,
  seed: 20261019,
  selfDefending: false,
  simplify: true,
  sourceMap: false,
  splitStrings: false,
  stringArray: false,
  target: "browser-no-eval",
  transformObjectKeys: false,
  unicodeEscapeSequence: false,
});

/** @param {string} text */
const hash = (text) => createHash("sha256").update(text).digest("hex");

export function releaseObfuscation() {
  let serverBuild = false;
  /** @type {{name: string, beforeBytes: number, afterBytes: number, beforeSha256: string, afterSha256: string, changed: boolean}[]} */
  const rendered = [];
  /** @type {import("vite").Plugin} */
  const plugin = {
    name: "portable-release-identifier-obfuscation",
    apply: "build",
    enforce: "post",
    configResolved(config) {
      serverBuild = Boolean(config.build.ssr);
    },
    renderChunk: {
      order: "post",
      handler(code, chunk) {
        if (serverBuild) return null;
        const result = JavaScriptObfuscator.obfuscate(code, options).getObfuscatedCode();
        rendered.push({
          name: chunk.name,
          beforeBytes: Buffer.byteLength(code),
          afterBytes: Buffer.byteLength(result),
          beforeSha256: hash(code),
          afterSha256: hash(result),
          changed: result !== code,
        });
        return { code: result, map: null };
      },
    },
    generateBundle(_output, bundle) {
      if (serverBuild) return;
      const files = Object.values(bundle)
        .filter((entry) => entry.type === "chunk")
        .map((entry) => ({
          file: entry.fileName,
          bytes: Buffer.byteLength(entry.code),
          sha256: hash(entry.code),
          obfuscatedIdentifiers: (entry.code.match(/\b_0x[0-9a-f]+\b/g) || []).length,
        }));
      writeFileSync(new URL("./obfuscation-report.json", import.meta.url),
        JSON.stringify({ options, rendered, files }, null, 2) + "\n");
    },
  };
  return plugin;
}
