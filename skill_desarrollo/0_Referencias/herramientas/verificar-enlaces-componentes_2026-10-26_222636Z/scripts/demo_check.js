// Comprueba con Chrome real que la demo de cada componente renderiza su control interactivo (selector ARIA por tipo).
// Uso: node demo_check.js <catalogo.json> <salida.json> [carpeta-capturas]
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright-core');

const SEL = {
  'Combobox y autocompletar': '[role="combobox"], input[aria-autocomplete], [cmdk-input]',
  'Select (lista desplegable)': '[role="combobox"], select, [role="listbox"], button[aria-haspopup="listbox"]',
  'Input de texto': 'input:not([type="hidden"]):not([type="checkbox"]):not([type="radio"])',
  'Textarea': 'textarea',
  'Checkbox': '[role="checkbox"], input[type="checkbox"]',
  'Radio y choicebox': '[role="radio"], input[type="radio"]',
  'Switch y toggle': '[role="switch"], input[type="checkbox"], [aria-pressed], button',
  'Slider y rango': '[role="slider"], input[type="range"]',
  'Selector de fecha': '[role="grid"], input[type="date"], button[aria-haspopup="dialog"], input, button',
  'Subida de archivos / dropzone': 'input[type="file"]',
  'Pestañas (tabs)': '[role="tablist"]',
  'Menú desplegable / contextual': 'button[aria-haspopup], [role="menu"], [aria-haspopup="menu"]',
  'Acordeón / colapsable': '[aria-expanded], details',
  'Tabla': 'table, [role="table"], [role="grid"]',
  'Data table / data grid': 'table, [role="table"], [role="grid"]',
  'Árbol (tree view)': '[role="tree"], [role="treeitem"], ul li',
  'Paginación': 'nav, [aria-label*="agination" i], a, button',
  'Diálogo / modal': 'button, [data-modal-toggle], [data-hs-overlay]',
};

(async () => {
  const [catPath, outPath, shotsDir] = process.argv.slice(2);
  const cat = JSON.parse(fs.readFileSync(catPath, 'utf8')).categorias;
  const only = process.env.ONLY ? new Set(JSON.parse(fs.readFileSync(process.env.ONLY, 'utf8'))) : null;
  const jobs = [];
  for (const [key, items] of Object.entries(cat)) {
    const type = key.split(' · ').slice(1).join(' · ');
    if (SEL[type]) for (const it of items) if (!only || only.has(it.url)) jobs.push({ type, ...it });
  }
  const browser = await chromium.launch({ executablePath: 'C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe', headless: true });
  const results = [];
  let next = 0;
  async function worker() {
    const context = await browser.newContext({ viewport: { width: 1440, height: 1000 }, locale: 'en-US' });
    while (next < jobs.length) {
      const job = jobs[next++];
      const page = await context.newPage();
      const errors = [];
      page.on('pageerror', (e) => errors.push(String(e.message).slice(0, 120)));
      const r = { tipo: job.type, biblioteca: job.biblioteca, url: job.url };
      try {
        const resp = await page.goto(job.url, { waitUntil: 'domcontentloaded', timeout: 45000 });
        r.http = resp ? resp.status() : 0;
        await page.waitForLoadState('networkidle', { timeout: 12000 }).catch(() => undefined);
        await page.waitForTimeout(1500);
        if (process.env.DEEP) { await page.evaluate(async () => { for (let y = 0; y < document.body.scrollHeight; y += 700) { window.scrollTo(0, y); await new Promise((r) => setTimeout(r, 150)); } }); await page.waitForTimeout(2500); }
        // Mide dentro del contenido principal; si no hay <main>, en todo el documento menos cabecera y navegación.
        const counts = await Promise.all(page.frames().filter((fr) => fr !== page.mainFrame()).map((fr) => fr.evaluate((sel) => document.querySelectorAll(sel).length, SEL[job.type]).catch(() => 0)));
        r.enIframes = counts.reduce((a, b) => a + b, 0);
        r.controles = await page.evaluate((sel) => {
          const root = document.querySelector('main') || document.body;
          return Array.from(root.querySelectorAll(sel)).filter((n) => !n.closest('header, nav[aria-label*="ain" i], aside') || n.closest('main')).length;
        }, SEL[job.type]);
        r.controles += r.enIframes;
        r.demo = r.http === 200 && r.controles > 0;
      } catch (e) { r.error = e.message.slice(0, 120); r.demo = false; }
      r.erroresJs = errors.length;
      if (!r.demo && shotsDir) {
        try { await page.screenshot({ path: path.join(shotsDir, `${results.length}_${job.biblioteca.replace(/\W+/g, '-')}_${job.url.split('/').filter(Boolean).pop()}.png`) }); } catch {}
      }
      results.push(r);
      await page.close();
      if (results.length % 25 === 0) console.log(results.length, '/', jobs.length);
    }
    await context.close();
  }
  try { await Promise.all(Array.from({ length: 6 }, worker)); }
  finally {
    await browser.close();
    fs.writeFileSync(outPath, JSON.stringify(results, null, 1));
    const bad = results.filter((r) => !r.demo);
    console.log('comprobadas', results.length, 'demo visible', results.length - bad.length);
    bad.forEach((r) => console.log('SIN DEMO', r.tipo, '|', r.biblioteca, '|', r.url, '|', r.http, r.controles, r.error || ''));
  }
})();
