// manual.html -> PDF: node docs/manual-complementos/hacer_pdf.js (necesita Playwright con Chromium y la fuente Inter)
const { chromium } = require('playwright');
const path = require('path');

(async () => {
    const browser = await chromium.launch();
    const page = await browser.newPage();
    await page.goto('file://' + path.join(__dirname, 'manual.html'));
    const over = await page.evaluate(() => [...document.querySelectorAll('.p')].map((p, i) => {
        const f = p.querySelector('.foot');
        const limit = f ? f.getBoundingClientRect().top : p.getBoundingClientRect().bottom;
        const end = Math.max(...[...p.children].filter((c) => c !== f).map((c) => c.getBoundingClientRect().bottom));
        return [i + 1, Math.round(limit - end)];
    }).filter(([, room]) => room < 0));
    if (over.length) {
        console.log('no caben (página, píxeles):', JSON.stringify(over));
    }
    await page.pdf({ path: path.join(__dirname, 'OpenDMR-Complementos-manual.pdf'), preferCSSPageSize: true, printBackground: true, outline: true, tagged: true });
    await browser.close();
})();
