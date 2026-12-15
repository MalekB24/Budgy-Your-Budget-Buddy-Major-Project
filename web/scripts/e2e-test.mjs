// End-to-end test: drives the built app in Chromium at iPhone size.
// Needs Playwright (npm i -D playwright && npx playwright install chromium).
// Run: npm run build && npx vite preview --port 4173 &  then  npm run test:e2e
// Note: this uses Chromium, not Safari. It checks layout and behaviour, but
// is not a substitute for trying the app on a real iPhone.
import { createRequire } from 'node:module';
import assert from 'node:assert/strict';
import fs from 'node:fs';

const require = createRequire(import.meta.url);
const { chromium, devices } = require('playwright');
const URL = process.env.BUDGY_URL ?? 'http://localhost:4173/';
const SHOTS = process.env.BUDGY_SHOTS ?? '';
if (SHOTS) fs.mkdirSync(SHOTS, { recursive: true });

let step = 0;
const ok = (name) => console.log(`ok ${++step} - ${name}`);
const shot = async (page, name) => { if (SHOTS) await page.waitForTimeout(400); if (SHOTS) await page.screenshot({ path: `${SHOTS}/${name}.png` }); };
const noSideScroll = async (page, where) => {
  // Finds the right edge of the widest visible element (catches content that
  // overflow-x: hidden would otherwise hide).
  const [right, inner, culprit] = await page.evaluate(() => {
    let max = 0; let name = '';
    for (const el of document.querySelectorAll('body *')) {
      const box = el.getBoundingClientRect();
      if (box.width > 0 && box.height > 0 && box.right > max) { max = box.right; name = el.className || el.tagName; }
    }
    return [Math.round(max), window.innerWidth, String(name)];
  });
  assert.ok(right <= inner, `${where}: "${culprit}" reaches ${right}px in a ${inner}px screen`);
};
const balance = (page) => page.locator('.balance-amount').innerText();

const browser = await chromium.launch();
const context = await browser.newContext({ ...devices['iPhone 13'], defaultBrowserType: undefined });
const page = await context.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));

await page.goto(URL);
await page.getByRole('heading', { name: 'Welcome to Budgy' }).waitFor();
await noSideScroll(page, 'setup');
await shot(page, '01-setup');
await page.getByPlaceholder('0.00').fill('abc');
await page.getByRole('button', { name: 'Start budgeting' }).click();
await page.getByText('Enter your balance as a number').waitFor();
ok('setup rejects an invalid balance');

await page.getByPlaceholder('0.00').fill('1500');
await page.getByRole('button', { name: 'Start budgeting' }).click();
await page.locator('.balance-amount').waitFor();
assert.equal(await balance(page), '$1,500.00');
await noSideScroll(page, 'empty dashboard');
await shot(page, '02-dashboard-empty');
ok('setup saves the starting balance');

// Budget
await page.getByRole('button', { name: 'Set a budget' }).click();
await page.locator('.sheet').getByRole('button', { name: 'Food' }).click();
await page.locator('.sheet').getByPlaceholder('0.00').fill('50');
await page.getByRole('button', { name: 'Save budget' }).click();
await page.getByText('Food budget saved').waitFor();
ok('a category budget can be set');

async function addTransaction(type, amount, description, category) {
  await page.getByRole('button', { name: type === 'income' ? 'Add income' : 'Add expense' }).first().click();
  const sheet = page.locator('.sheet');
  await sheet.getByPlaceholder('0.00').fill(amount);
  await sheet.getByPlaceholder(/e\.g\./).fill(description);
  await sheet.locator('#category-input').fill(category);
  await sheet.getByRole('button', { name: type === 'income' ? 'Save income' : 'Save expense' }).click();
}

// Validation
await page.getByRole('button', { name: 'Add expense' }).first().click();
await noSideScroll(page, 'add sheet');
await shot(page, '03-add-expense');
await page.getByRole('button', { name: 'Save expense' }).click();
await page.getByText('Enter an amount.').waitFor();
await page.locator('.sheet').getByPlaceholder('0.00').fill('1.234');
await page.getByRole('button', { name: 'Save expense' }).click();
await page.getByText(/up to two decimal places/).waitFor();
await shot(page, '04-validation');
await page.getByRole('button', { name: 'Cancel' }).click();
ok('add form shows validation errors from C++');

await addTransaction('expense', '42.75', 'Groceries run', 'Food');
await page.getByText('Expense saved').waitFor();
assert.equal(await balance(page), '$1,457.25');
await addTransaction('income', '2200', 'Paycheck', 'Salary');
await page.getByText('Income saved').waitFor();
assert.equal(await balance(page), '$3,657.25');
ok('income adds and expenses subtract; balance updates immediately');

await addTransaction('expense', '10', 'Lunch', 'food');
await page.getByRole('alertdialog', { name: 'Over budget: Food' }).waitFor();
assert.match(await page.locator('.dialog-message').innerText(), /\$2\.75 over your Food budget/);
await shot(page, '05-alert');
await page.getByRole('button', { name: 'OK' }).click();
ok('over-limit expense shows an in-app alert right away');

await page.getByText('Food is at or over its limit').waitFor();
await shot(page, '06-dashboard');
await noSideScroll(page, 'dashboard');

await page.locator('.tabbar').getByRole('button', { name: /Budgets/ }).click();
await page.getByText('$2.75 over limit').waitFor();
await page.getByText('Over budget').first().waitFor();
await noSideScroll(page, 'budgets');
await shot(page, '07-budgets');
ok('budgets screen shows spent, over amount, and status label');

await page.locator('.tabbar').getByRole('button', { name: 'Activity' }).click();
assert.equal(await page.locator('.tx-row').count(), 3);
await page.getByLabel('Category').selectOption('Food');
assert.equal(await page.locator('.tx-row').count(), 2);
await page.getByRole('button', { name: 'Income', exact: true }).click();
await page.getByText('Nothing matches').waitFor();
await page.getByRole('button', { name: 'Clear filters' }).click();
assert.equal(await page.locator('.tx-row').count(), 3);
await noSideScroll(page, 'transactions');
await shot(page, '08-transactions');
ok('transaction history filters by category and type');

// Persistence
await page.reload();
await page.locator('.tx-row').first().waitFor();
await page.locator('.tabbar').getByRole('button', { name: 'Home' }).click();
assert.equal(await balance(page), '$3,647.25');
ok('data is restored after reload (IndexedDB)');

// Six-month projection (estimates from C++ SixMonthProjection)
await page.getByRole('button', { name: /Six-month projection/ }).click();
await page.getByRole('heading', { name: 'Six-month projection' }).waitFor();
await page.getByLabel('Expected monthly income').fill('abc');
await page.getByLabel('Expected monthly expenses').fill('1800.50');
await page.getByRole('button', { name: 'Show estimate' }).click();
await page.getByText(/Enter income as a positive number/).waitFor();
assert.equal(await page.locator('.projection-row').count(), 0);
await page.getByLabel('Expected monthly income').fill('2,500');
await page.getByRole('button', { name: 'Show estimate' }).click();
await page.getByText('These are estimates, not guarantees', { exact: false }).waitFor();
assert.equal(await page.locator('.projection-row').count(), 6);
assert.match(await page.locator('.projection-row').first().innerText(), /Month 1[\s\S]*\$4,346\.75[\s\S]*Estimate/);
assert.match(await page.locator('.projection-row').last().innerText(), /Month 6[\s\S]*\$7,844\.25/);
await noSideScroll(page, 'projection');
await shot(page, '08b-projection');
await page.getByLabel('Expected monthly income').fill('0');
await page.getByLabel('Expected monthly expenses').fill('1000');
await page.getByRole('button', { name: 'Show estimate' }).click();
assert.match(await page.locator('.projection-row').nth(3).innerText(), /-\$352\.75[\s\S]*below \$0/);
await page.getByRole('button', { name: 'Home' }).first().click();
assert.equal(await balance(page), '$3,647.25'); // projecting changes nothing
ok('six-month projection validates input and shows six labelled estimates');

// Offline
await page.evaluate(() => navigator.serviceWorker.ready);
await context.setOffline(true);
await page.reload();
await page.locator('.balance-amount').waitFor();
assert.equal(await balance(page), '$3,647.25');
await context.setOffline(false);
ok('app reopens offline after the first load (service worker)');

// Settings
await page.locator('.tabbar').getByRole('button', { name: 'Settings' }).click();
await page.getByLabel('New starting balance').fill('1000');
await page.getByRole('button', { name: 'Update starting balance' }).click();
await page.getByText('Starting balance updated').waitFor();
await shot(page, '09-settings');
await noSideScroll(page, 'settings');
await page.locator('.tabbar').getByRole('button', { name: 'Home' }).click();
assert.equal(await balance(page), '$3,147.25');
ok('editing the starting balance recalculates the balance');

// Delete
await page.locator('.tabbar').getByRole('button', { name: 'Activity' }).click();
await page.getByRole('button', { name: 'Delete Lunch' }).click();
await page.getByRole('button', { name: 'Delete', exact: true }).click();
await page.getByText('Transaction deleted').waitFor();
assert.equal(await page.locator('.tx-row').count(), 2);
ok('deleting a transaction asks first');

// Reset
await page.locator('.tabbar').getByRole('button', { name: 'Settings' }).click();
await page.getByRole('button', { name: 'Reset all data…' }).click();
await shot(page, '10-reset-confirm');
await page.getByRole('button', { name: 'Cancel' }).click();
await page.getByRole('button', { name: 'Reset all data…' }).click();
await page.getByRole('button', { name: 'Delete everything' }).click();
await page.getByRole('heading', { name: 'Welcome to Budgy' }).waitFor();
await page.reload();
await page.getByRole('heading', { name: 'Welcome to Budgy' }).waitFor();
ok('reset needs confirmation and clears saved data');

// Damaged saved data is not loaded and not lost
await page.evaluate(() => new Promise((resolve, reject) => {
  const open = indexedDB.open('budgy', 1);
  open.onsuccess = () => {
    const tx = open.result.transaction('files', 'readwrite');
    tx.objectStore('files').put('BUDGY 1\n100\n0\n1\n1 500 "x" "Food" "2026-13-01"\n', 'budgy_data.txt');
    tx.oncomplete = () => { open.result.close(); resolve(); };
    tx.onerror = () => reject(tx.error);
  };
}));
await page.reload();
await page.getByText(/could not be loaded/).waitFor();
const keys = await page.evaluate(() => new Promise((resolve) => {
  const open = indexedDB.open('budgy', 1);
  open.onsuccess = () => {
    const req = open.result.transaction('files').objectStore('files').getAllKeys();
    req.onsuccess = () => { open.result.close(); resolve(req.result); };
  };
}));
assert.ok(keys.some((k) => String(k).startsWith('damaged-')));
await shot(page, '11-damaged');
ok('damaged saved data shows an error and a backup is kept');

// Desktop layout
const desktop = await browser.newPage({ viewport: { width: 1280, height: 800 } });
await desktop.goto(URL);
await desktop.getByRole('button', { name: 'Continue with $0.00' }).click();
await desktop.locator('.sidebar').waitFor();
assert.ok(await desktop.locator('.sidebar').isVisible());
assert.ok(!(await desktop.locator('.tabbar').isVisible()));
if (SHOTS) await desktop.screenshot({ path: `${SHOTS}/12-desktop.png` });
ok('desktop shows a sidebar instead of the bottom tab bar');

assert.deepEqual(errors, [], `page errors: ${errors.join('; ')}`);
ok('no JavaScript errors');
await browser.close();
console.log(`\nAll ${step} end-to-end checks passed.`);
