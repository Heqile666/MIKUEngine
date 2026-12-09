// Uses Khronos' official validator, installed outside source under Build/Tools.
const fs = require('node:fs/promises');
const path = require('node:path');

async function main() {
  const [packagePath, ...files] = process.argv.slice(2);
  if (!packagePath || !files.length) {
    console.error('Usage: node ValidateGltf.cjs <gltf-validator package path> <asset.gltf|asset.glb> [...]');
    process.exitCode = 2;
    return;
  }
  const validator = require(path.resolve(packagePath));
  let errors = 0;
  for (const file of files) {
    const assetPath = path.resolve(file);
    const data = await fs.readFile(assetPath);
    const report = await validator.validateBytes(new Uint8Array(data), {
      uri: path.basename(assetPath),
      maxIssues: 100,
      externalResourceFunction: async (uri) => new Uint8Array(
        await fs.readFile(path.resolve(path.dirname(assetPath), decodeURIComponent(uri))))
    });
    await fs.writeFile(assetPath + '.validation.json', JSON.stringify(report, null, 2));
    console.log(JSON.stringify({file, validator: validator.version(), errors: report.issues.numErrors,
      warnings: report.issues.numWarnings, infos: report.issues.numInfos}));
    errors += report.issues.numErrors;
  }
  process.exitCode = errors ? 1 : 0;
}

main().catch((error) => { console.error(error.message); process.exitCode = 1; });
