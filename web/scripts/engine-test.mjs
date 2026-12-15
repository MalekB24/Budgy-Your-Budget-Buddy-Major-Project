// Tests the C++ engine compiled to WebAssembly, exactly as the web app uses it.
// Run: npm run test:engine   (after npm run build:wasm)
import assert from 'node:assert/strict';
import createBudgyModule from '../src/wasm/budgy_core.js';

const M = await createBudgyModule();
const engine = new M.BudgyWebEngine();
const add = (...args) => JSON.parse(engine.addTransaction(...args));
const summary = (month) => JSON.parse(engine.summaryJson(month));
let passed = 0;
const test = (name, fn) => { fn(); passed++; console.log(`ok - ${name}`); };

test('setup accepts a starting balance, empty means $0', () => {
  assert.equal(engine.startFresh(''), '');
  assert.equal(summary('2026-12').balance.cents, 0);
  assert.notEqual(engine.startFresh('abc'), '');
  assert.equal(engine.startFresh('1,500'), '');
  assert.equal(summary('2026-12').balance.text, '$1,500.00');
});

test('invalid transactions are rejected with a field', () => {
  assert.equal(add(false, '', 'x', 'Food', '2026-12-02').field, 'amount');
  assert.equal(add(false, '0', 'x', 'Food', '2026-12-02').field, 'amount');
  assert.equal(add(false, '-5', 'x', 'Food', '2026-12-02').field, 'amount');
  assert.equal(add(false, '1.234', 'x', 'Food', '2026-12-02').field, 'amount');
  assert.equal(add(false, '5', ' ', 'Food', '2026-12-02').field, 'description');
  assert.equal(add(false, '5', 'x', '', '2026-12-02').field, 'category');
  assert.equal(add(false, '5', 'x', 'Food', '2026-02-30').field, 'date');
  assert.equal(summary('2026-12').transactionCount, 0);
});

test('income adds and expenses subtract exactly once (integer cents)', () => {
  assert.equal(add(true, '0.10', 'a', 'Salary', '2026-12-01').error, '');
  assert.equal(add(true, '0.20', 'b', 'Salary', '2026-12-01').error, '');
  assert.equal(add(false, '0.30', 'c', 'Food', '2026-12-01').error, '');
  assert.equal(summary('2026-12').balance.cents, 150000); // 0.1 + 0.2 - 0.3 is exactly 0
});

test('budgets: one per category, update instead of duplicate', () => {
  assert.equal(engine.setBudget('Food', '50'), '');
  assert.equal(engine.setBudget('food', '60'), '');
  const s = summary('2026-12');
  assert.equal(s.budgets.length, 1);
  assert.equal(s.budgets[0].limit.cents, 6000);
  assert.notEqual(engine.setBudget('Fun', '0'), '');
});

test('spending uses only expenses in that category and month', () => {
  add(false, '20', 'Lunch', 'Food', '2026-12-05');
  add(false, '99', 'Old', 'Food', '2026-11-30');   // other month
  add(true, '500', 'Refund', 'Food', '2026-12-06'); // income never counts as spending
  const food = summary('2026-12').budgets[0];
  assert.equal(food.spent.cents, 2030);
  assert.equal(food.status, 'ontrack');
});

test('alert when an expense reaches or exceeds the limit', () => {
  const reached = add(false, '39.70', 'Dinner', 'Food', '2026-12-07'); // total 60.00
  assert.equal(reached.alert.status, 'reached');
  const exceeded = add(false, '1', 'Snack', 'food', '2026-12-08');
  assert.equal(exceeded.alert.status, 'exceeded');
  assert.match(exceeded.alert.message, /\$1\.00 over/);
  assert.equal(summary('2026-12').alertCount, 1);
  assert.equal(add(false, '1', 'Bus', 'Transportation', '2026-12-08').alert, null);
});

test('save text round-trips through FileStorage; damaged text is rejected', () => {
  const text = engine.savedText();
  assert.match(text, /^BUDGY 1\n/);
  assert.equal(engine.checkSavedText(text), '');
  const copy = new M.BudgyWebEngine();
  assert.equal(copy.loadSavedText(text), '');
  assert.equal(JSON.parse(copy.summaryJson('2026-12')).balance.cents, summary('2026-12').balance.cents);
  assert.notEqual(copy.checkSavedText(text.slice(0, 40)), '');
  assert.notEqual(copy.loadSavedText('BUDGY 1\n100\n0\n1\n1 500 "x" "Food" "2026-13-01"\n'), '');
  // A failed load leaves the previous data in place.
  assert.equal(JSON.parse(copy.summaryJson('2026-12')).balance.cents, summary('2026-12').balance.cents);
});

test('transaction filters and deletion', () => {
  const all = JSON.parse(engine.transactionsJson('', '', 'all')).items;
  const food = JSON.parse(engine.transactionsJson('2026-12', 'FOOD', 'expense')).items;
  assert.ok(food.every((t) => t.category === 'Food' && t.type === 'expense' && t.date.startsWith('2026-12')));
  assert.deepEqual(JSON.parse(engine.monthsJson()), ['2026-12', '2026-11']);
  const before = summary('2026-12').balance.cents;
  const old = all.find((t) => t.description === 'Old');
  assert.ok(engine.removeTransaction(old.index));
  assert.equal(summary('2026-12').balance.cents, before + 9900);
});

test('six-month projection starts from the current balance (estimates, integer cents)', () => {
  const fresh = new M.BudgyWebEngine();
  const project = (income, expenses) => JSON.parse(fresh.getSixMonthProjection(income, expenses));
  assert.equal(fresh.startFresh('1000'), '');
  assert.equal(JSON.parse(fresh.addTransaction(true, '200', 'Pay', 'Salary', '2026-12-01')).error, '');
  assert.equal(JSON.parse(fresh.addTransaction(false, '50.25', 'Food', 'Food', '2026-12-02')).error, '');
  const p = project('2,500', '1800.50');
  assert.equal(p.error, '');
  assert.equal(p.isEstimate, true);
  assert.equal(p.currentBalance.cents, 114975);        // 1000 + 200 - 50.25
  assert.equal(p.monthlyChange.cents, 69950);          // 2500 - 1800.50
  assert.equal(p.balances.length, 6);
  assert.equal(p.balances[0].cents, 114975 + 69950);
  assert.equal(p.balances[5].cents, 114975 + 6 * 69950);
  assert.equal(p.balances[5].text, '$5,346.75');
  // Expenses above income: the estimate goes negative and is formatted that way.
  const down = project('0', '300');
  assert.equal(down.balances[3].cents, -5025);
  assert.equal(down.balances[3].text, '-$50.25');
  assert.equal(project('0.1', '0').balances[5].cents, 114975 + 60); // exact cents
});

test('six-month projection validates the entered amounts', () => {
  const p = (income, expenses) => JSON.parse(engine.getSixMonthProjection(income, expenses));
  assert.equal(p('', '100').field, 'income');
  assert.equal(p('abc', '100').field, 'income');
  assert.equal(p('-5', '100').field, 'income');
  assert.equal(p('10.999', '100').field, 'income');
  assert.equal(p('100', '').field, 'expenses');
  assert.equal(p('100', '-1').field, 'expenses');
  assert.equal(p('100', '1.2.3').field, 'expenses');
  assert.equal(p('100', '12abc').balances.length, 0);
  const before = engine.savedText();
  assert.equal(p('100', '50').error, '');
  assert.equal(engine.savedText(), before); // projecting never changes saved data
});

console.log(`\nAll ${passed} engine tests passed.`);
