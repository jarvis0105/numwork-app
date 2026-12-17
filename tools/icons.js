// Rend les icônes Lucide en PNG pour tools/assets.py (Archimède est dessiné par tools/archimede.py).
// Usage : node tools/icons.js <node_modules> <dossier_sortie>
const fs = require('fs'), path = require('path');
const [mods, out] = process.argv.slice(2);
const { Resvg } = require(path.join(mods, '@resvg/resvg-js'));
const ICONS = ['house', 'search', 'calculator', 'sigma', 'book-open', 'settings', 'gamepad-2', 'code',
  'trending-up', 'file-text', 'graduation-cap', 'folder', 'lightbulb', 'history', 'star',
  'clock', 'hard-drive', 'info', 'rotate-ccw', 'moon'];
fs.mkdirSync(out, { recursive: true });
const render = (svg, size, name) => {
  svg = svg.replace(/currentColor/g, '#000'); /* 16 px, trait 2 d'origine : fin et net */
  const png = new Resvg(svg, { fitTo: { mode: 'width', value: size }, background: 'rgba(0,0,0,0)' }).render().asPng();
  fs.writeFileSync(path.join(out, `${name}.png`), png);
};
for (const n of ICONS) render(fs.readFileSync(path.join(mods, 'lucide-static/icons', n + '.svg'), 'utf8'), 16, n);

console.log('icônes rendues');
