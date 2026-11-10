// Comprueba solo la sintaxis de ficheros TypeScript (transpileModule): uso node sintaxis.js <fichero.ts>...
const ts = require('../instalacion/node_modules/typescript');
const fs = require('fs');
let errores = 0;
for (const f of process.argv.slice(2)) {
  const r = ts.transpileModule(fs.readFileSync(f, 'utf8'), { reportDiagnostics: true, fileName: f,
    compilerOptions: { target: ts.ScriptTarget.ES2018, experimentalDecorators: true } });
  for (const d of r.diagnostics) { errores++; const { line } = d.file.getLineAndCharacterOfPosition(d.start); console.log(`${f}:${line + 1} ${ts.flattenDiagnosticMessageText(d.messageText, '\n')}`); }
}
console.log(errores ? `${errores} errores` : 'sintaxis correcta');
process.exit(errores ? 1 : 0);
