// Rend les icônes Lucide en PNG pour tools/assets.py (Archimède est dessiné par tools/archimede.py).
// Usage : node tools/icons.js <node_modules> <dossier_sortie>
const fs = require('fs'), path = require('path');
const [mods, out] = process.argv.slice(2);
const { Resvg } = require(path.join(mods, '@resvg/resvg-js'));
const ICONS = ['house', 'search', 'calculator', 'sigma', 'book-open', 'settings', 'gamepad-2', 'flask-conical', 'code',
  'trending-up', 'file-text', 'graduation-cap', 'folder', 'lightbulb', 'history', 'star'];
fs.mkdirSync(out, { recursive: true });
const render = (svg, size, name) => {
  svg = svg.replace(/currentColor/g, '#000').replace(/stroke-width="2"/, 'stroke-width="2.25"'); /* trait plus épais : net à 18 px */
  const png = new Resvg(svg, { fitTo: { mode: 'width', value: size }, background: 'rgba(0,0,0,0)' }).render().asPng();
  fs.writeFileSync(path.join(out, `${name}.png`), png);
};
for (const n of ICONS) render(fs.readFileSync(path.join(mods, 'lucide-static/icons', n + '.svg'), 'utf8'), 18, n);

console.log('icônes rendues');
