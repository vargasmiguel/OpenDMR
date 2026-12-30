// manual.html y manual.en.html -> PDF: node docs/manual-complementos/hacer_pdf.js (necesita Playwright con Chromium y la
// fuente Inter). Builds the manual's PDF in Spanish and in English.
const { chromium } = require('playwright');
const path = require('path');

const FILES = [
    ['manual.html', 'OpenDMR-Complementos-manual.pdf'],
    ['manual.en.html', 'OpenDMR-Complementos-manual.en.pdf'],
];

(async () => {
    const browser = await chromium.launch();
    for (const [source, pdf] of FILES) {
        const page = await browser.newPage();
        await page.goto('file://' + path.join(__dirname, source));
        const over = await page.evaluate(() => [...document.querySelectorAll('.p')].map((p, i) => {
            const f = p.querySelector('.foot');
            const limit = f ? f.getBoundingClientRect().top : p.getBoundingClientRect().bottom;
            const end = Math.max(...[...p.children].filter((c) => c !== f).map((c) => c.getBoundingClientRect().bottom));
            return [i + 1, Math.round(limit - end)];
        }).filter(([, room]) => room < 0));
        if (over.length) {
            console.log(source, 'no caben (página, píxeles):', JSON.stringify(over));
        }
        await page.pdf({ path: path.join(__dirname, pdf), preferCSSPageSize: true, printBackground: true, outline: true, tagged: true });
        await page.close();
    }
    await browser.close();
})();
